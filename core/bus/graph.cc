#include "core/bus/bus.h"
#include "core/bus/graph.h"
#include "core/bus/includs.h"

namespace cfeg::bus {

  bool GraphManager::runOnce() {
    Req gr;
    if (!q.try_dequeue(gr))
      return false;
    
    gr.callback();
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