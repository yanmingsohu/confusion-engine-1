#include "core/bus/bus.h"
#include "core/bus/graph.h"
#include "core/bus/includs.h"
#include "core/singleton.h"
#include "core/frame.h"
#include "filament/TransformManager.h"

namespace cfeg::bus {

  constexpr int BUSY_COUNT = 30;


  GraphManager::GraphManager()
  : tm(singleton::getEngine().getTransformManager()) {
  }


  filament::TransformManager& GraphManager::getTransformManager() {
    return tm;
  }


  bool GraphManager::runOnce(int waittime) {
    Req gr;
    if (!q.popTimeout(gr, waittime))
      return false;
      
    gr.callback(this);
    return true;
  }


  void GraphManager::push(Req&& g) {
    q.push(std::forward<Req>(g));
  }


  bool GraphManager::notBusy() {
    return q.count() < BUSY_COUNT;
  }

  
  void doing_graph_processor(Frame& frame) {
    frame.end();
    const int maxMS = frame.frameTime() - frame.usedTime();
    const Uint64 max = maxMS / 1000.0f * SDL_GetPerformanceFrequency();
    const Uint64 end = SDL_GetPerformanceCounter() + max;

    for (;;) {
      frame.end();
      graphManager()->runOnce(frame.frameTime() - frame.usedTime());

      auto now = SDL_GetPerformanceCounter();
      if (now >= end) {
        break;
      }
    }
  }

}