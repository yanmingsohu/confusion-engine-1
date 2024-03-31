#pragma once
#include "core/config.h"
#include "core/bus/bus.h"
#include "concurrentqueue/blockingconcurrentqueue.h"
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

    using Queue = moodycamel::BlockingConcurrentQueue<Req>;

  private:
    Queue q;
    filament::TransformManager& tm;

  public:
    GraphManager();
    inline bool runOnce();
    void push(Req&& g);
    filament::TransformManager& getTransformManager();
  };

}