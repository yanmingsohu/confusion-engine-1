#include "core/bus/bus.h"
#include "core/bus/graph.h"
#include "core/bus/includs.h"
#include "core/singleton.h"
#include "filament/TransformManager.h"

namespace cfeg::bus {

  GraphManager::GraphManager()
  : tm(singleton::getEngine().getTransformManager()) {
  }


  filament::TransformManager& GraphManager::getTransformManager() {
    return tm;
  }


  bool GraphManager::runOnce() {
    Req gr;
    if (!q.try_dequeue(gr))
      return false;
    
    gr.callback(this);
    return true;
  }


  void GraphManager::push(Req&& g) {
    auto r = q.enqueue(g);
    assert(r && "cannot enqueue");
  }

  
  void doing_graph_processor(int maxMS) {
    const Uint64 max = maxMS / 1000.0f * SDL_GetPerformanceFrequency();
    const Uint64 now = SDL_GetPerformanceCounter();
    const Uint64 end = now + max;

    for (;;) {
      if (!graphManager()->runOnce()) {
        break;
      }

      if (SDL_GetPerformanceCounter() >= end) {
        break;
      }
    }
  }

}