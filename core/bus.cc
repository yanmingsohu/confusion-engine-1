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

#include <assert.h>
#include <functional>
#include <thread>
#include <memory>
#include <string>
#include <chrono>

namespace cfeg {
namespace bus {

class SharedBuffer {
public:
  SharedBuffer() = default;
  SharedBuffer(FixBuffer& fb) : _size(fb.size()), buf(fb.release()) {}
  char* get() { return buf.get(); }
  fileLength size() { return _size; }
private:
  fileLength _size;
  std::shared_ptr<char[]> buf;
};

struct Filereq {
  typedef void Callback(std::string&, FixBuffer);
  std::string filename;
  Callback *callback;
};

class Scriptreq : public cfeg::SourceCode {
public:
  std::string file;
  uint32_t _size;
  char* buf;

  Scriptreq() : buf(0), _size(0) {};
  Scriptreq(std::string& fn, FixBuffer& b) 
  : file(fn), buf(b.release()), _size(b.size()) {}

  uint32_t size() { return _size; }
  std::string filename() { return file; }
  char* buffer() {
    __debug("swep buffer {}", (void*) buf);
    char* r = buf;
    buf = 0;
    return r;
  }
  ~Scriptreq() {
    if (buf) {
      __debug("need free buffer {}", (void*) buf);
    }
  }
};

struct Graphreq {
  typedef void Callback();
  Callback *callback;
};

static const uint64_t script_fps = 5;
static bool running = false;
static moodycamel::BlockingConcurrentQueue<Filereq> file_queue(22);
static moodycamel::BlockingConcurrentQueue<Scriptreq> script_queue(22);
static moodycamel::BlockingConcurrentQueue<Graphreq> graph_queue(22);
static std::thread fileLoader;
static std::thread** scriptWorks;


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


static void script_work_thread() {
  cfeg::Script script;
  cfeg::Frame frame(script_fps);
  
  while (running) {
    frame.begin();

    Scriptreq sr;
    if (script_queue.try_dequeue(sr)) {
      cfeg::Functions functions;
      if (script.compile(&sr, functions)) {
        functions.call("init");
      }
    }

    frame.end();
    frame.wait();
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
  scriptWorks = new std::thread*[sc];
  for (int i=0; i<sc; ++i) {
    scriptWorks[i] = new std::thread(script_work_thread);
  }
}


void destruction() {
  assert(running && "bad state");
  running = false;
  fileLoader.join();

  const int sc = script_work_count();
  for (int i=0; i<sc; ++i) {
    scriptWorks[i]->join();
    delete scriptWorks[i];
  }
  delete [] scriptWorks;
  scriptWorks = 0;
}


void load_script(std::string& filename) {
  auto fcb = [](std::string& fn, FixBuffer buf) {
    Scriptreq sr(fn, buf);
    auto r = script_queue.enqueue(sr);
    assert(r && "cannot enqueue");
  };
  Filereq freq = { filename, fcb };

  auto r = file_queue.enqueue(freq);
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

}}