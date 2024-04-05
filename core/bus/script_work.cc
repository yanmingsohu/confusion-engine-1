#include "core/bus/script_work.h"
#include "core/bus/includs.h"
#include "core/bus/file_loader.h"
#include "core/frame.h"
#include <sstream>

namespace cfeg::bus {

  static const uint64_t script_fps = 60;


  ScriptWorkThread::ScriptWorkThread(int _id) 
      : id(_id), frame(script_fps)
      , t(&ScriptWorkThread::run, this) 
      {}


  ScriptWorkThread::~ScriptWorkThread() {
    t.join();
  }


  void ScriptWorkThread::push(Req&& s) {
    q.push(std::forward<Req>(s));
  }


  float ScriptWorkThread::utime() {
    return lastUsedTime;
  } 


  bool ScriptWorkThread::isTimeout() {
    frame.end();
    lastUsedTime = frame.usedTime();
    return lastUsedTime >= frame.frameTime();
  }


  bool ScriptWorkThread::makeWorks() {
    ScriptWorkThread::Req sr;
    bool workChanged = false;
    
    while (q.tryPop(sr)) {
      WorkPtr work = sr.moveWork();
      work->bind(ctx);
      // 每个脚本都有 init() 
      if (work->init()) {
        // 如果有 loop() 则脚本注册到循环列表中, 每帧执行一次.
        if (work->hasLoop()) {
          works.push_back(std::move(work));
          workChanged = true;
        }
      }

      if (isTimeout()) {
        break;
      }
    }
    return workChanged;
  }


  void ScriptWorkThread::run() {
    asIScriptEngine& engine = singleton::getScriptEngine();
    // 此时 ctx 引用计数为 1
    ctx = engine.CreateContext();
    
    Works::iterator nowWork = works.end();
    FrameSync& sync = cfeg::singleton::globalSync();
    FrameSync::Flag syncFlag = 0;
    
    while (running()) {
      frame.begin();

      if (makeWorks()) {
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
          // Warn("Uninstall work."); 
        }

        if (isTimeout()) {
          break;
        }
      } 

      frame.end();
      frame.wait();
      syncFlag = sync.wait(syncFlag);
    }

    asThreadCleanup();
  }


  ScriptWorkThread::Req::Req(std::string& fn, 
                             std::string& md, 
                             FixBuffer& b, 
                             bool et, 
                             Action* act) 
  : file(fn), mod(md), buf(b), everyThread(et), work(act) 
  {
  }


  ScriptWorkThread::Req::Req(Action* act)
  : work(act), everyThread(false)
  {
  }


  void ScriptWorkThread::Req::check() {
    buf ? Debug("buf not null") : Error("buf is null");
    work ? Debug("work not null") : Error("work is null");
    Debug("work ptr is {}", (void*)work.get());
  }

  ScriptWorkThread::Req ScriptWorkThread::Req::copy() {
    return Req(file, mod, buf, everyThread, work->copy());
  }


  ScriptWorkManager::ScriptWorkManager() 
        : sc(script_work_count())
        , ct(&ScriptWorkManager::runCompile, this) 
  {
    __debug("Script work thread count {}", sc);
    scriptWorks = new ScriptWorkThread*[sc];
    for (int i=0; i<sc; ++i) {
      scriptWorks[i] = new ScriptWorkThread(i);
    }
  }


  ScriptWorkManager::~ScriptWorkManager() {
    ct.join();
    for (int i=0; i<sc; ++i) {
      delete scriptWorks[i];
    }
    delete [] scriptWorks;
    scriptWorks = 0;
  }


  int ScriptWorkManager::script_work_count() {
    int cpu = SDL_GetCPUCount();
    int work = cpu - cpu / 10 - (cpu % 10 > 0 ? 1: 0);
    return work; 
  }


  void ScriptWorkManager::push(Req &&s) {
    cq.push(std::forward<Req>(s));
  }


  void ScriptWorkManager::runCompile() {
    while (running()) {
      Req sr;
      
      while (cq.popTimeout(sr)) {
        if (sr.compile()) {
          if (sr.isEveryThread()) {
            sendEvery(sr);
          } else {
            sendOne(sr);
          }
        }
      }
    }
  }


  void ScriptWorkManager::sendEvery(Req& r) {
    for (int i=0; i<sc; ++i) {
      scriptWorks[i]->push(r.copy());
    }
  }


  void ScriptWorkManager::sendOne(Req& r) {
    // findIdleThread randomThread
    ScriptWorkThread *w = findIdleThread();
    w->push(std::move(r));
  }


  ScriptWorkThread* ScriptWorkManager::findIdleThread() {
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


  ScriptWorkThread* ScriptWorkManager::randomThread() {
    static int t = 0;
    if (t >= sc) {
      t = 0;
    }
    return scriptWorks[t++];
  }


  static void buildModuleVar(ScriptWorkThread::Req& req, ModuleConfig::Ptr& mc) {
    mc->addVar(mc->def("__file__", req.filename()));
    mc->addVar(mc->def("__mod__", req.modName()));
  }

    
  void load_script(std::string& filename, bool everyThread) {
    class Flat : public ScriptWorkThread::Action {
    private:
      cfeg::Functions sfn;
    public:
      Flat() = default;
      Flat(Flat* f) {
        sfn = f->sfn;
      }
      virtual bool init() override {
        return sfn.$init();
      }
      virtual bool loop(double sec) override {
        return sfn.$loop(sec);
      }
      virtual Action* copy() override {
        return new Flat(this);
      }
      virtual void bind(SoRef<asIScriptContext> c) override {
        sfn.bind(c);
      }
      virtual bool hasLoop() override {
        return sfn.hasLoop();
      }
      virtual bool compile(ScriptWorkThread::Req& req) override {
        if (!req.buffer()) {
          Error("Cannot complie to NULL source");
          return false;
        }
        ModuleConfig::Ptr mc = std::make_unique<ModuleConfig>();
        buildModuleVar(req, mc);
        auto r = compileScript(&req, sfn, mc);
        if (r) {
          Debug("Compile success `{}`", req.filename());
        } else {
          Error("Cannot compile script `{}`", req.filename());
        }
        return r;
      }
    };

    auto fcb = [=](std::string& fn, FixBuffer buf) {
      scriptWorks()->push(
        ScriptWorkManager::Req(fn, fn, buf, everyThread, new Flat()));
    };

    fileLoader()->push(FileLoaderManager::Req(filename, fcb));
  }


  static bool getFilename(std::string& s, std::string& fn) {
    if (s.size() <= 0) return false;
    if (s[0] == '#') return false;
    
    int i = 0;
    while (i < s.size()) {
      if (!std::isspace(s[i])) break;
      ++i;
    }
    if (i < s.size()) {
      int j = i;
      while (j < s.size() && s[j] != '#') ++j;
      fn = s.substr(i, j);
      return fn.size() > 0;
    }
    return false;
  }
  

  void loadScriptList(std::string path) {
    auto fcb = [](std::string& fn, FixBuffer buf) {
      Info("Load scripts list from `{}`", fn);
      std::istringstream ibuf(buf.string());
      std::string line;

      while (std::getline(ibuf, line)) {
        std::string filename;
        if (getFilename(line, filename)) {
          load_script(filename, false);
        }
      }
    };
    
    fileLoader()->push(FileLoaderManager::Req(path, fcb));
  }
}