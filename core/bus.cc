#include "core/bus.h"
#include "eventpp/eventdispatcher.h"
#include "eventpp/eventqueue.h"
#include "assimp/scene.h"
#include "SDL3/SDL.h"
#include <assert.h>
#include <functional>

namespace cfeg {
namespace bus {

  
enum TaskType {
  FILE_LOAD_ENTITY,
  FILE_LOAD_SCRIPT,
};

typedef void GraphCallback(cfeg::Screen*);
typedef void FileCallback(std::string);


static eventpp::EventQueue<int, GraphCallback> graph_queue;
static eventpp::EventQueue<int, FileCallback> file_queue;


static void create_entity(cfeg::Screen* s) {
}


void initialization(cfeg::Screen* s) {
  // file_queue.appendListener(FILE_LOAD_SCRIPT, p);
}


void destruction() {
  graph_queue.clearEvents();
  file_queue.clearEvents();
}


void load_script(std::string filename) {
  file_queue.enqueue(FILE_LOAD_SCRIPT, filename);
}


void load_entity(std::string filename) {
  // file_queue.enqueue(FILE_LOAD_ENTITY, filename);
}


void doing_graph_processor(int maxMS) {
  const Uint64 max = maxMS / 1000.0f * SDL_GetPerformanceFrequency();
  const Uint64 now = SDL_GetPerformanceCounter();
  const Uint64 end = now + max;

  for (;;) {
    if (!graph_queue.processOne())
      break;

    if (SDL_GetPerformanceCounter() >= end)
      break;
  }
}

}}