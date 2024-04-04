#include "core/frame.h"
#include "SDL3/SDL.h"
#include <stdio.h>

namespace cfeg {
  
  void Frame::begin() {
    b = SDL_GetPerformanceCounter();
  }


  void Frame::end() {
    e = SDL_GetPerformanceCounter();
  }


  Frame::Num Frame::usedTime() {
    return ((e - b) * pffms);
  }


  Frame::Num Frame::now() {
    return SDL_GetPerformanceCounter() / Frame::Num(pff);
  }


  void Frame::wait() {
    auto w = waitTime();
    if (w > 0) {
      SDL_Delay(w);
    }
  }


  Frame::Num Frame::waitTime() {
    return frameTime() - usedTime();
  }


  Frame::Num Frame::frameTime() {
    return fpsms;
  }


  bool Frame::hasFreeTime() {
    end();
    return usedTime() < frameTime();
  }


  Frame::Num Frame::idleTime() {
    end();
    return frameTime() - usedTime();
  }


  Frame::Frame(uint64_t _f) : fps(_f), fpsms(1000.0 / _f) {
    pff = SDL_GetPerformanceFrequency();
    pffms = 1/ (pff / 1000.0);
  }


  void Frame::print() {
    int fps = 1000/usedTime();
    printf(" [ %5lld %5.2fms %5.2fms %5dfps] \r", 
      fc++, usedTime(), waitTime(), fps > 9999 ? 9999 : fps);
  }


  FrameSync::FrameSync() : i(0) {
  }


  FrameSync::Flag FrameSync::wait(FrameSync::Flag w) {
    if (i) i.wait(w);
    return i;
  }


  void FrameSync::nextFrame() {
    i++;
    i.notify_all();
  }


  void FrameSync::quit() {
    i = 0;
    i.notify_all();
  }

}