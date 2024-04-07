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

  
  void doing_graph_processor(Frame& frame, bool once) {
    if (once) {
      graphManager()->runOnce(0);
      return;
    }

    for (;;) {
      if (!graphManager()->runOnce(frame.idleTime())) {
        break;
      }

      if (!frame.hasFreeTime()) {
        break;
      }
    }
  }

}