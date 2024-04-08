#pragma once
#include "core/config.h"
#include "core/bus/bus.h"
#include "core/bus/queue.h"
#include <functional>

namespace filament {
  class TransformManager;
}

namespace cfeg::bus {

  class GraphManager {
  public:
    using Callback = std::function<void(GraphManager*)>;

    struct Req {
      Callback callback;
      Req() = default;
      Req(Callback&& c) : callback(c) {}
    };

    using Queue = cfeg::bus::Queue<Req>;

  private:
    Queue q;
    filament::TransformManager& tm;

  public:
    GraphManager();
    inline bool runOnce(int waittime);
    void push(Req&& g);
    // Push tasks that can be ignored
    bool notBusy();
    filament::TransformManager& getTransformManager();
  };

}