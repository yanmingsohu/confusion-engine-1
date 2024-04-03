#pragma once
#include "concurrentqueue/blockingconcurrentqueue.h"
#include "core/bus/bus.h"
#include "core/log.h"
#include <atomic>
#include <chrono>

namespace cfeg::bus {

  // 带有计数器的队列, 在退出时阻止对象进入队列. 
  // 防止释放时阻塞线程.
  template<class T> class Queue {
  public:
    using Real = moodycamel::BlockingConcurrentQueue<T>;
    using Count = std::atomic<uint32_t>;

  private: 
    Real q;
    Count c;

    void clean() {
      T tmp;
      if (c > 0) {
        cfeg::Debug("Clean queue {}", c);
      }
      while (c > 0 && tryPop(tmp)) {
      }
    }

  public:
    void push(T&& v) {
      if (!running()) return;
      auto r = q.enqueue(std::forward<T>(v));
      assert(r && "cannot enqueue");
      if (r) ++c;
    }

    bool popTimeout(T& out, int ms = 1000) {
      bool r = q.wait_dequeue_timed(out, std::chrono::milliseconds(ms < 0 ? 0 : ms));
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

    uint32_t count() {
      return c;
    }
  };

}