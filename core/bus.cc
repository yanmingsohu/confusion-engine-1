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

class ScriptWorkThread;

static const uint64_t script_fps = 5;
static bool running = false;
static std::thread fileLoader;
static ScriptWorkThread** scriptWorks;


struct Filereq {
  using Queue = moodycamel::BlockingConcurrentQueue<Filereq>;
  typedef void Callback(std::string&, FixBuffer);
  std::string filename;
  Callback *callback;
};


class Scriptreq : public cfeg::SourceCode {
private:
  std::string file;
  FixBuffer buf;
public:
  using Queue = moodycamel::BlockingConcurrentQueue<Scriptreq>;
  Scriptreq() {};
  Scriptreq(std::string& fn, FixBuffer& b) : file(fn), buf(b) {}

  uint32_t size() { return buf.size(); }
  char* buffer() { return buf.release(); }
  std::string filename() { return file; }
};


struct Graphreq {
  using Queue = moodycamel::BlockingConcurrentQueue<Graphreq>;
  typedef void Callback();
  Callback *callback;
};


static Filereq::Queue file_queue;
static Scriptreq::Queue script_queue;
static Graphreq::Queue graph_queue;


class ScriptWorkThread {
private:
  using Works = std::vector<Functions>;

  static std::mutex compileMutex;
  std::thread t;
  int id;
  cfeg::Frame frame;
  asIScriptContext* ctx = 0;

public:
  ScriptWorkThread(int _id) 
  : id(_id), t(&ScriptWorkThread::run, this), frame(script_fps) {}

  ~ScriptWorkThread() {
    t.join();
  }

  void run();
  bool makeWorks(Scriptreq::Queue& rq, Works& wq);
};


std::mutex ScriptWorkThread::compileMutex;


bool ScriptWorkThread::makeWorks(Scriptreq::Queue& rq, Works& wq) {
  Scriptreq sr;
  bool workChanged = false;
  
  while (rq.try_dequeue(sr)) {
    std::lock_guard<std::mutex> compileLock(compileMutex);
    cfeg::Functions functions(ctx);
    
    if (compileScript(&sr, functions)) {
      // 每个脚本都有 init() 
      if (functions.$init()) {
        // 如果有 loop() 则脚本注册到循环列表中, 每帧执行一次.
        if (functions.hasLoop()) {
          wq.push_back(functions);
          workChanged = true;
        }
      }
    }

    frame.end();
    if (frame.usedTime() >= frame.frameTime()) {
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

    if (makeWorks(script_queue, works)) {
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
      if (frame.usedTime() >= frame.frameTime()) {
        break;
      }
    } 

    frame.end();
    frame.wait();
  }

  ctx->Release();
}


static void load_file_thread() {
  auto& fs = cfeg::singleton::getFilesystem();

  while (running) {
    Filereq fr;
    if (file_queue.wait_dequeue_timed(fr, std::chrono::seconds(1))) {
      FixBuffer buf;
      if (fs.readFile(fr.filename, buf)) {
        fr.callback(fr.filename, buf);
      }
    }
  }
}


static int script_work_count() {
  int cpu = SDL_GetCPUCount();
  int work = cpu - cpu / 10 - (cpu % 10 > 0 ? 1: 0);
  return work; 
}


void initialization(cfeg::Screen* s) {
  assert(running == false && "bad state");
  running = true;
  fileLoader = std::thread(load_file_thread);

  const int sc = script_work_count();
  SPDLOG_DEBUG("Script work thread count {}", sc);
  scriptWorks = new ScriptWorkThread*[sc];
  for (int i=0; i<sc; ++i) {
    scriptWorks[i] = new ScriptWorkThread(i);
  }
}


void destruction() {
  assert(running && "bad state");
  running = false;
  fileLoader.join();

  const int sc = script_work_count();
  for (int i=0; i<sc; ++i) {
    delete scriptWorks[i];
  }
  delete [] scriptWorks;
  scriptWorks = 0;
}


void load_script(std::string& filename) {
  auto fcb = [](std::string& fn, FixBuffer buf) {
    auto r = script_queue.enqueue(Scriptreq(fn, buf));
    assert(r && "cannot enqueue");
  };

  auto r = file_queue.enqueue(Filereq({ filename, fcb }));
  assert(r && "cannot enqueue");
}


void load_entity(std::string filename) {
  // file_queue.enqueue(FILE_LOAD_ENTITY, filename);
}


void doing_graph_processor(int maxMS) {
  const Uint64 max = maxMS / 1000.0f * SDL_GetPerformanceFrequency();
  const Uint64 now = SDL_GetPerformanceCounter();
  const Uint64 end = now + max;

  for (;;) {
    Graphreq gr;
    if (!graph_queue.try_dequeue(gr))
      break;
    
    gr.callback();

    if (SDL_GetPerformanceCounter() >= end)
      break;
  }
}

}