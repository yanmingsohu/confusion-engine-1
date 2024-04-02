#include "core/bus/bus.h"
#include "core/bus/graph.h"
#include "core/bus/includs.h"
#include "core/singleton.h"
#include "core/frame.h"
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
    if (!q.tryPop(gr))
      return false;
    
    gr.callback(this);
    return true;
  }


  void GraphManager::push(Req&& g) {
    q.push(std::forward<Req>(g));
  }

  
  void doing_graph_processor(Frame& frame) {
    const int maxMS = frame.frameTime() - frame.usedTime();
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