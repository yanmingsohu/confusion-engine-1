#pragma once
#include "core/config.h"
#include <stdint.h>
#include <atomic>

namespace cfeg {

  class Frame {
  private:
    uint64_t b = 0;
    uint64_t e = 0;
    uint64_t fc = 0;
    const uint64_t fps;
    const float fpsms;
    uint64_t pff = 0;
    float pffms;
  public:
    Frame(uint64_t fps=60);
    void begin();
    void end();
    void wait();
    void print();
    float usedTime();
    float waitTime();
    float frameTime();
    double now();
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