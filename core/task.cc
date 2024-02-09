#include "core/task.h"
#include "eventpp/eventdispatcher.h"
#include "eventpp/eventqueue.h"
#include "assimp/scene.h"
#include "SDL3/SDL.h"
#include <assert.h>

namespace cfeg {
namespace task {


static eventpp::EventQueue<int, create_game_entity> entity_queue;
static cfeg::Screen* screen = 0;


void set(create_game_entity* p) {
  assert(p && "create_entity_callback is null");
  entity_queue.appendListener(CREATE_NEW_ENTITY, p);
}


void set(cfeg::Screen* s) {
  assert(s && "Screen is null");
  screen = s;
}


void releaseAll() {
  screen = 0;
}


void add_new_entity(std::unique_ptr<aiScene> &as) {
  assert(screen && "Screen is null");
  entity_queue.enqueue(CREATE_NEW_ENTITY, screen, std::move(as));
}


void doing_graph_processor(int maxMS) {
  const Uint64 max = maxMS / 1000.0f * SDL_GetPerformanceFrequency();
  const Uint64 now = SDL_GetPerformanceCounter();
  const Uint64 end = now + max;

  for (;;) {
    if (!entity_queue.processOne())
      break;

    if (SDL_GetPerformanceCounter() >= end)
      break;
  }
}

}}