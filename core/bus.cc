#include "core/config.h"
#include "core/bus.h"
#include "core/fs.h"
#include "core/singleton.h"
#include "core/script.h"
#include "core/screen.h"
#include "core/log.h"
#include "core/gobj.h"
#include "core/resource.h"

#include "concurrentqueue/blockingconcurrentqueue.h"
#include "assimp/scene.h"
#include "SDL3/SDL.h"
#include "angelscript.h"

#include <assert.h>
#include <functional>
#include <thread>
#include <memory>
#include <string>
#include <chrono>
#include <vector>
#include <mutex>
#include <atomic>

namespace cfeg::bus {

using string = std::string;

class ScriptWorkThread;
class ScriptWorkManager;
class FileLoaderManager;
class GraphManager;
class GameObjectManager;

static const uint64_t script_fps = 5;
static bool running = false;
static FileLoaderManager* fileLoader;
static ScriptWorkManager* scriptWorks;
static GraphManager* graphManager;
static GameObjectManager* goManager;


class ScriptWorkThread : NoCopy {
public:
  class Req;
  // Action 会被频繁拷贝, 每个线程上都有一个实例
  // 如果希望多个线程访问同一个对象(比如队列), 则使用 std::shared_ptr
  class Action {
    friend class Req;
  protected:
    cfeg::Functions sfn;
  public:
    Action() = default;
    // 用这个函数复制内部状态
    Action(Action* other) {
      sfn = other->sfn;
    }
    virtual ~Action() = default;
    void bind(asIScriptContext* c) {
      sfn.bind(c);
    }
    bool hasLoop() {
      return sfn.hasLoop();
    }
    virtual bool init() = 0;
    virtual bool loop(double sec) = 0;
    // 构造并复制一个新对象, 别忘了 sfn
    virtual Action* copy() = 0;
  };

  using WorkPtr = std::unique_ptr<Action>;

  class Req : public cfeg::SourceCode {
  private:
    string file;
    string mod;
    FixBuffer buf;
    WorkPtr work;
    bool everyThread;

  public:
    Req() = default;
    Req(string& fn, string& md, FixBuffer& b, bool et, Action* act) 
      : file(fn), mod(md), buf(b), everyThread(et), work(act) {}

    uint32_t size() { return buf.size(); }
    char* buffer() { return buf.get(); }
    string filename() { return file; }
    bool isEveryThread() { return everyThread; }
    WorkPtr&& moveWork() { return std::move(work); }
    string modName() { return mod; }
    cfeg::Functions& funcRef() { return work->sfn; }

    // 这里不能返回引用, 否则会生成一个临时 Req 并导致 work 指针被释放
    // 而返回的 work 仍然指向这个被释放的指针.
    Req copy() {
      return Req(file, mod, buf, everyThread, work->copy());
    }

    void check() {
      buf ? Debug("buf not null") : Error("buf is null");
      work ? Debug("work not null") : Error("work is null");
      Debug("work ptr is {}", (void*)work.get());
    }
  };

  using Queue = moodycamel::BlockingConcurrentQueue<Req>;
  using Works = std::vector<WorkPtr>;

private:
  Queue q;
  std::thread t;
  int id;
  cfeg::Frame frame;
  asIScriptContext* ctx = 0;
  float lastUsedTime = 0;

public:
  ScriptWorkThread(int _id) 
    : id(_id), frame(script_fps)
    , t(&ScriptWorkThread::run, this) {}

  ~ScriptWorkThread() {
    t.join();
  }

  void run();
  bool makeWorks(Queue& rq, Works& wq);

  void push(Req&& s) {
    auto r = q.enqueue(std::forward<Req>(s));
    assert(r && "cannot enqueue");
  }

  inline float utime() {
    return lastUsedTime;
  } 
};


bool ScriptWorkThread::makeWorks(ScriptWorkThread::Queue& rq, Works& wq) {
  ScriptWorkThread::Req sr;
  bool workChanged = false;
  
  while (rq.try_dequeue(sr)) {
    WorkPtr work = sr.moveWork();
    work->bind(ctx);
    // 每个脚本都有 init() 
    if (work->init()) {
      // 如果有 loop() 则脚本注册到循环列表中, 每帧执行一次.
      if (work->hasLoop()) {
        wq.push_back(std::move(work));
        workChanged = true;
      }
    }

    frame.end();
    lastUsedTime = frame.usedTime();
    if (lastUsedTime >= frame.frameTime()) {
      break;
    }
  }
  return workChanged;
}


void ScriptWorkThread::run() {
  asIScriptEngine& engine = singleton::getScriptEngine();
  // 此时 ctx 引用计数为 1
  ctx = engine.CreateContext();
  Works works;
  Works::iterator nowWork = works.end();
  
  while (running) {
    frame.begin();

    if (makeWorks(q, works)) {
      nowWork = works.begin();
    }

    for (;;) {
      if (nowWork >= works.end()) {
        nowWork = works.begin();
        break;
      }
      
      if (nowWork->get()->loop(frame.now())) {
        nowWork++;
      } else {
        nowWork = works.erase(nowWork);
        Error("Uninstall loop() script.");
      }

      frame.end();
      lastUsedTime = frame.usedTime();
      if (lastUsedTime >= frame.frameTime()) {
        break;
      }
    } 

    frame.end();
    frame.wait();
  }

  ctx->Release();
  asThreadCleanup();
}


class ScriptWorkManager : NoCopy {
public:
  using Req = ScriptWorkThread::Req;
  using Queue = ScriptWorkThread::Queue;

private:
  const int sc;
  ScriptWorkThread** scriptWorks;
  std::thread ct;
  Queue cq;

  void buildModuleVar(Req& req, ModuleConfig::Ptr& mc) {
    mc->addVar(mc->def("__file__", req.filename()));
    mc->addVar(mc->def("__mod__", req.modName()));
  }

  bool compile(Req& req) {
    if (!req.buffer()) {
      Error("Cannot complie to NULL source");
      return false;
    }
    ModuleConfig::Ptr mc = std::make_unique<ModuleConfig>();
    buildModuleVar(req, mc);
    auto r = compileScript(&req, req.funcRef(), mc);
    if (r) {
      Debug("Compile success `{}`", req.filename());
    } else {
      Error("Cannot compile script `{}`", req.filename());
    }
    return r;
  }

public:
  ScriptWorkManager() 
      : sc(script_work_count())
      , ct(&ScriptWorkManager::runCompile, this) {
    __debug("Script work thread count {}", sc);
    scriptWorks = new ScriptWorkThread*[sc];
    for (int i=0; i<sc; ++i) {
      scriptWorks[i] = new ScriptWorkThread(i);
    }
  }

  ~ScriptWorkManager() {
    ct.join();
    for (int i=0; i<sc; ++i) {
      delete scriptWorks[i];
    }
    delete [] scriptWorks;
    scriptWorks = 0;
  }

  int script_work_count() {
    int cpu = SDL_GetCPUCount();
    int work = cpu - cpu / 10 - (cpu % 10 > 0 ? 1: 0);
    return work; 
  }

  void push(Req &&s) {
    auto r = cq.enqueue(std::forward<Req>(s));
    assert(r && "cannot enqueue");
  }

  void runCompile() {
    while (running) {
      Req sr;
      
      while (cq.wait_dequeue_timed(sr, std::chrono::seconds(1))) {
        if (compile(sr)) {
          if (sr.isEveryThread()) {
            sendEvery(sr);
          } else {
            sendOne(sr);
          }
        }
      }
    }
  }

  void sendEvery(Req& r) {
    for (int i=0; i<sc; ++i) {
      scriptWorks[i]->push(r.copy());
    }
  }

  void sendOne(Req& r) {
    ScriptWorkThread *w = findIdleThreads();
    w->push(std::move(r));
  }

  ScriptWorkThread* findIdleThreads() {
    ScriptWorkThread *w = scriptWorks[0];
    float ut = w->utime();

    for (int i=1; i<sc; ++i) {
      if (scriptWorks[i]->utime() < ut) {
        w = scriptWorks[i];
        ut = w->utime();
      }
    }
    return w;
  }
};


class FileLoaderManager : NoCopy {
public:
  struct Req {
    using Callback = std::function<void(string&, FixBuffer)>;

    string filename;
    Callback callback;

    Req() = default;
    Req(string& f, Callback c) : filename(f), callback(c) {}
  };

  using Queue = moodycamel::BlockingConcurrentQueue<Req>;

private:
  std::thread t;
  Queue q;

public:
  FileLoaderManager() : t(&FileLoaderManager::run, this) {}
  ~FileLoaderManager() {
    t.join();
  }
  void run();
  void push(Req &&f);
};


void FileLoaderManager::run() {
  auto& fs = cfeg::singleton::getFilesystem();

  while (running) {
    Req fr;
    if (q.wait_dequeue_timed(fr, std::chrono::seconds(1))) {
      FixBuffer buf;
      if (fs.readFile(fr.filename, buf)) {
        fr.callback(fr.filename, buf);
      }
    }
  }
}


void FileLoaderManager::push(Req &&f) {
  auto r = q.enqueue(f);
  assert(r && "cannot enqueue");
}


class GraphManager {
public:
  struct Req {
    using Callback = void();
    Callback *callback;
  };

  using Queue = moodycamel::BlockingConcurrentQueue<Req>;

private:
  Queue q;

public:
  inline bool runOnce() {
    Req gr;
    if (!q.try_dequeue(gr))
      return false;
    
    gr.callback();
    return true;
  }

  void push(Req&& g) {
    auto r = q.enqueue(g);
    assert(r && "cannot enqueue");
  }
};


class GameObjectManager {
public:
  struct Req {
    string name;
    uint32_t id;

    Req() = default;
    Req(string &n, uint32_t i) : name(n), id(i) {}
  };

  using GOH     = cfeg::HGameObject;
  using Meta    = GameObjectMeta;
  using Queue   = moodycamel::BlockingConcurrentQueue<Req>;
  using Types   = std::map<string, Meta>;
  using Guard   = std::lock_guard<std::mutex>;
  using GArray  = std::vector<GOH>;
  using PrimitiveCache = cfeg::Primitive::Cache;

  //TODO: bind game object.
  class Work : public ScriptWorkThread::Action { 
  private:
    GOH gameObj;
  public:
    Work() {}
    Work(Work* w) : ScriptWorkThread::Action(w) {}
  };

private:
  Types types;
  PrimitiveCache priCache;
  GArray gameObjects;
  std::mutex forTypes;
  Queue q;
  std::thread t;

  void run() {
    while (running) {
      Req gr;
      if (q.wait_dequeue_timed(gr, std::chrono::seconds(1))) {
        Guard guard(forTypes);
        auto itr = types.find(gr.name);

        if (itr != types.end()) {
          makeInstance(itr->second, gr);
        } else {
          Warn("Cannot find game object type name `{}`", gr.name);
        }
      }
    }
  }

  PrimitiveCache::Handle getPrimitive(GameObjectMeta &meta) {
    if (priCache.has(meta.primitive)) {
      return priCache.get(meta.primitive);
    } else {
      auto &fs = cfeg::singleton::getFilesystem();
      auto model = fs.load3dres(meta.primitive);
      auto ph = cfeg::build_3d_model(model, meta.primitive);
      return priCache.save(ph.release());
    }
  }

  void makeInstance(GameObjectMeta &meta, Req &req) {
    PrimitiveCache::Handle ph = getPrimitive(meta);
    GOH gh = createGameObject(ph, req.id);
    gh->show();
    gameObjects.push_back(gh);
    //TODO: bing script 
  }

public:
  GameObjectManager() : t(&GameObjectManager::run, this) {}

  ~GameObjectManager() {
    t.join();
  }

  void set(Meta &&m) {
    Guard guard(forTypes);
    types.insert(Types::value_type(m.name, m));
    Debug("Game Object Meta `{}`", m.name);
  }

  void push(Req &&g) {
    auto r = q.enqueue(g);
    assert(r && "cannot enqueue");
  }
};


void initialization() {
  assert((running == false) && "bad state");
  running = true;

  fileLoader = new FileLoaderManager();
  scriptWorks = new ScriptWorkManager();
  graphManager = new GraphManager();
  goManager = new GameObjectManager();
}


void destruction() {
  assert(running && "bad state");
  running = false;

  delete fileLoader;
  delete scriptWorks;
  delete graphManager;
  delete goManager;
}


void load_script(string& filename, bool everyThread) {
  class Flat : public ScriptWorkThread::Action {
  public:
    Flat() = default;
    Flat(Flat* f) : ScriptWorkThread::Action(f) {}
    virtual bool init() {
      return sfn.$init();
    }
    virtual bool loop(double sec) {
      return sfn.$loop(sec);
    }
    virtual Action* copy() {
      return new Flat(this);
    }
  };

  auto fcb = [=](string& fn, FixBuffer buf) {
    scriptWorks->push(ScriptWorkManager::Req(fn, fn, buf, everyThread, new Flat()));
  };

  fileLoader->push(FileLoaderManager::Req(filename, fcb));
}


ObjID make_game_object(string &filename) {
  static std::atomic_uint32_t id = 1;
  ObjID rid = id++;
  goManager->push(GameObjectManager::Req(filename, rid));
  return rid;
}


void put_object_meta(GameObjectMeta& m) {
  goManager->set(std::move(m));
}


void load_material(string& filename, string& mName) {
  auto fcb = [&](string& fn, FixBuffer buf) {
    cfeg::MaterialFactory &mf = cfeg::singleton::getMaterialFactory();
    int size = mf.size();
    mf.loadMaterial(mName, buf, size == 0);
    Debug("Load meterial [{}]=`{}`", mName, filename);
  };

  fileLoader->push(FileLoaderManager::Req(filename, fcb));
}


void doing_graph_processor(int maxMS) {
  const Uint64 max = maxMS / 1000.0f * SDL_GetPerformanceFrequency();
  const Uint64 now = SDL_GetPerformanceCounter();
  const Uint64 end = now + max;

  for (;;) {
    if (!graphManager->runOnce()) {
      break;
    }

    if (SDL_GetPerformanceCounter() >= end) {
      break;
    }
  }
}

}