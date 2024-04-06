#include "core/input.h"
#include "magic_enum/magic_enum.hpp"
#include "SDL3/SDL.h"

namespace cfeg {

  GameInput::GameInput() {
    constexpr std::size_t c = magic_enum::enum_count<SDL_KeyCode>();
    constexpr auto vs = magic_enum::enum_values<SDL_KeyCode>();
    for (int i=0; i<c; ++i) {
      map.emplace(vs[i], false);
    }
  }


  void GameInput::setKey(GameInput::KeyCode k) {
    // map[k] = true;
    map.find(k)->second = true;
  }


  void GameInput::unsetKey(GameInput::KeyCode k) {
    // map[k] = false;
    map.find(k)->second = false;
  }


  bool GameInput::isPressKey(GameInput::KeyCode k) {
    return map.find(k)->second;
  }


  bool GameInput::isReleaseKey(GameInput::KeyCode k) {
    return !map.find(k)->second;
  }

}