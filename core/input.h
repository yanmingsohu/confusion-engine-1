#pragma once
#include <unordered_map>
#include <stdint.h>
#include "core/config.h"

namespace cfeg {

  class GameInput : NoCopy {
  private:
    using KeyCode = uint32_t;
    std::unordered_map<uint32_t, bool> map;

  public:
    GameInput();
    void setKey(KeyCode k);
    void unsetKey(KeyCode k);
    bool isPressKey(KeyCode);
    bool isReleaseKey(KeyCode);
  };

}