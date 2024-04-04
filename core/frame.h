#pragma once
#include "core/config.h"
#include <stdint.h>
#include <atomic>

namespace cfeg {

  class Frame {
  public:
    using Num = double;
    using Int = uint64_t;
  private:
    Int b = 0;
    Int e = 0;
    Int fc = 0;
    const Int fps;
    const Num fpsms;
    Int pff = 0;
    Num pffms;
  public:
    Frame(Int fps=60);
    void begin();
    void end();
    void wait();
    void print();

    // How much time has elapsed since end() was called (milliseconds)
    Num usedTime();
    // Calculate how much free time is left after calling end() (milliseconds)
    Num waitTime();
    // Time required to draw 1 frame (milliseconds)
    Num frameTime();
    // Current timer time (seconds)
    Num now();
    // There is idle time between frames (auto end())
    bool hasFreeTime();
    // Idle time between frames (milliseconds, auto end())
    Num idleTime();
  };


  class FrameSync : NoCopy {
  public:
    using Flag = uint32_t;
  private:
    std::atomic::atomic<Flag> i;
  public:
    FrameSync();
    void nextFrame();
    Flag wait(Flag);
    void quit();
  };


  class IFrame {
  public:
    virtual ~IFrame() {}
    virtual void onFrame(double) = 0;
  };

}