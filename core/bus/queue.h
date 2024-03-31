#pragma once
#include "concurrentqueue/blockingconcurrentqueue.h"
#include "core/bus/bus.h"
#include <atomic>
#include <chrono>

namespace cfeg::bus {

  template<class T> class Queue {
  public:
    using Real = moodycamel::BlockingConcurrentQueue<T>;
    using Count = std::atomic<uint32_t>;

  private: 
    Real q;
    Count c;

    void clean() {
      T tmp;
      while (c > 0) {
        if (!tryPop(tmp)) break;
      }
    }

  public:
    void push(T&& v) {
      if (!running()) return;
      auto r = q.enqueue(std::forward<T>(v));
      assert(r && "cannot enqueue");
      if (r) ++c;
    }

    bool popTimeout(T& out) {
      bool r = q.wait_dequeue_timed(out, std::chrono::seconds(1));
      if (r) --c;
      return r;
    }

    bool tryPop(T& out) {
      bool r = q.try_dequeue(out);
      if (r) --c;
      return r;
    }

    ~Queue() {
      clean();
    }
  };

}