#include "core/config.h"
#include "core/bus.h"
#include "core/fs.h"
#include "core/singleton.h"
#include "core/script.h"
#include "core/screen.h"

#include "concurrentqueue/blockingconcurrentqueue.h"
#include "assimp/scene.h"
#include "SDL3/SDL.h"
#include "spdlog/spdlog.h"
#include "angelscript.h"

#include <assert.h>
#include <functional>
#include <thread>
#include <memory>
#include <string>
#include <chrono>
#include <vector>
#include <mutex>

namespace cfeg::bus {

using string = std::string;

class ScriptWorkThread;
class ScriptWorkManager;
class FileLoaderManager;
class GraphManager;

static const uint64_t script_fps = 5;
static bool running = false;
static FileLoaderManager* fileLoader;
static ScriptWorkManager* scriptWorks;
static GraphManager* graphManager;


struct Filereq {
  using Queue = moodycamel::BlockingConcurrentQueue<Filereq>;
  using Callback = std::function<void(string&, FixBuffer)>;

  string filename;
  Callback callback;

  Filereq() = default;
  Filereq(string& f, Callback c) : filename(f), callback(c) {}
};


class Scriptreq : public cfeg::SourceCode {
private:
  string file;
  FixBuffer buf;
  cfeg::Functions sfn;
  bool everyThread;
public:
  using Queue = moodycamel::BlockingConcurrentQueue<Scriptreq>;

  Scriptreq() = default;
  Scriptreq(string& fn, FixBuffer& b, bool et) 
    : file(fn), buf(b), everyThread(et) {}

  uint32_t size() { return buf.size(); }
  char* buffer() { return buf.release(); }
  string filename() { return file; }
  bool isEveryThread() { return everyThread; }

  bool compile() {
    return compileScript(this, sfn);
  }

  cfeg::Functions copyFunctions() {
    return sfn;
  }
};


struct Graphreq {
  using Queue = moodycamel::BlockingConcurrentQueue<Graphreq>;
  using Callback = void();
  
  Callback *callback;
};


class ScriptWorkThread : NoCopy {
private:
  using Works = std::vector<Functions>;

  Scriptreq::Queue q;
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
  bool makeWorks(Scriptreq::Queue& rq, Works& wq);

  void push(Scriptreq&& s) {
    auto r = q.enqueue(std::forward<Scriptreq>(s));
    assert(r && "cannot enqueue");
  }

  inline float utime() {
    return lastUsedTime;
  } 
};


bool ScriptWorkThread::makeWorks(Scriptreq::Queue& rq, Works& wq) {
  Scriptreq sr;
  bool workChanged = false;
  
  while (rq.try_dequeue(sr)) {
    cfeg::Functions functions = sr.copyFunctions();
    functions.bind(ctx);
    // 每个脚本都有 init() 
    if (functions.$init()) {
      // 如果有 loop() 则脚本注册到循环列表中, 每帧执行一次.
      if (functions.hasLoop()) {
        wq.push_back(functions);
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
      
      if (nowWork->$loop(frame.now())) {
        nowWork++;
      } else {
        nowWork = works.erase(nowWork);
        spdlog::error("Uninstall loop() script.");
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
}


class ScriptWorkManager : NoCopy {
private:
  const int sc;
  ScriptWorkThread** scriptWorks;
  std::thread ct;
  Scriptreq::Queue cq;

public:
  ScriptWorkManager() 
      : sc(script_work_count())
      , ct(&ScriptWorkManager::runCompile, this) {
    SPDLOG_DEBUG("Script work thread count {}", sc);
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

  void push(Scriptreq &&s) {
    auto r = cq.enqueue(std::forward<Scriptreq>(s));
    assert(r && "cannot enqueue");
  }

  void runCompile() {
    while (running) {
      Scriptreq sr;
      
      while (cq.wait_dequeue_timed(sr, std::chrono::seconds(1))) {
        if (sr.compile()) {
          if (sr.isEveryThread()) {
            sendEvery(sr);
          } else {
            sendOne(sr);
          }
        } else {
          spdlog::error("Cannot compile script `{}`", sr.filename());
        }
      }
    }
  }

  void sendEvery(Scriptreq& r) {
    for (int i=0; i<sc; ++i) {
      scriptWorks[i]->push(std::move(r));
    }
  }

  void sendOne(Scriptreq& r) {
    ScriptWorkThread *w = scriptWorks[0];
    float ut = w->utime();

    for (int i=1; i<sc; ++i) {
      if (scriptWorks[i]->utime() < ut) {
        w = scriptWorks[i];
        ut = w->utime();
      }
    }

    w->push(std::move(r));
  }
};


class FileLoaderManager : NoCopy {
private:
  std::thread t;
  Filereq::Queue q;

public:
  FileLoaderManager() : t(&FileLoaderManager::run, this) {}
  ~FileLoaderManager() {
    t.join();
  }
  void run();
  void push(Filereq &&f);
};


void FileLoaderManager::run() {
  auto& fs = cfeg::singleton::getFilesystem();

  while (running) {
    Filereq fr;
    if (q.wait_dequeue_timed(fr, std::chrono::seconds(1))) {
      FixBuffer buf;
      if (fs.readFile(fr.filename, buf)) {
        fr.callback(fr.filename, buf);
      }
    }
  }
}


void FileLoaderManager::push(Filereq &&f) {
  auto r = q.enqueue(f);
  assert(r && "cannot enqueue");
}


class GraphManager {
private:
  Graphreq::Queue q;
public:
  inline bool runOnce() {
    Graphreq gr;
    if (!q.try_dequeue(gr))
      return false;
    
    gr.callback();
    return true;
  }

  void push(Graphreq&& g) {
    auto r = q.enqueue(g);
    assert(r && "cannot enqueue");
  }
};


void initialization(cfeg::Screen* s) {
  assert((running == false) && "bad state");
  running = true;

  fileLoader = new FileLoaderManager();
  scriptWorks = new ScriptWorkManager();
  graphManager = new GraphManager();
}


void destruction() {
  assert(running && "bad state");
  running = false;

  delete fileLoader;
  delete scriptWorks;
  delete graphManager;
}


void load_script(string& filename, bool everyThread) {
  auto fcb = [=](string& fn, FixBuffer buf) {
    scriptWorks->push(Scriptreq(fn, buf, everyThread));
  };

  fileLoader->push(Filereq(filename, fcb));
}


void load_entity(string filename) {
  // file_queue.enqueue(FILE_LOAD_ENTITY, filename);
}


void load_material(string& filename, string& mName) {
  auto fcb = [&](string& fn, FixBuffer buf) {
    cfeg::MaterialFactory &mf = cfeg::singleton::getMaterialFactory();
    int size = mf.size();
    mf.loadMaterial(mName, buf, size == 0);
    spdlog::debug("Load meterial [{}]=`{}`", mName, filename);
  };

  fileLoader->push(Filereq(filename, fcb));
}


void doing_graph_processor(int maxMS) {
  const Uint64 max = maxMS / 1000.0f * SDL_GetPerformanceFrequency();
  const Uint64 now = SDL_GetPerformanceCounter();
  const Uint64 end = now + max;

  for (;;) {
    if (!graphManager->runOnce()) {
      break;
    }

    if (SDL_GetPerformanceCounter() >= end)
      break;
  }
}

}