#pragma once
#include "core/config.h"
#include "core/bus/bus.h"
#include "concurrentqueue/blockingconcurrentqueue.h"

namespace cfeg::bus {

  class GraphManager {
  public:
    struct Req {
      using Callback = void();
      Callback *callback;
    };

    using Queue = moodycamel::BlockingConcurrentQueue<Req>;

  private:
    Queue q;

  public:
    inline bool runOnce();
    void push(Req&& g);
  };

}