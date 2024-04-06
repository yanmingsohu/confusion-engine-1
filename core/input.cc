#include "core/input.h"
#include "core/log.h"
#include "magic_enum/magic_enum.hpp"
#include "SDL3/SDL.h"
#include "vector"

namespace cfeg::input {

  static std::vector<SDL_Joystick*> joys;
  static int joy_count = 0;
  static bool joy_opend = false;


  static SDL_Joystick* getJoy(uint32_t i) {
    return  i < joys.size() ? joys[i] : 0;
  }


  bool isRelease(Key& k) {
    return !isPress(k);
  }


  bool isPress(Key& k) {
    switch (k.t) {
      case Type::Keyboard: {
        int Length;
        const Uint8* KeyboardState = SDL_GetKeyboardState(&Length);
        if (k.v < Length) {
          return KeyboardState[SDL_Scancode(k.v)];
        }
      }

      case Type::Mouse: 
        return SDL_GetMouseState(0,0) & SDL_BUTTON(k.v);

      case Type::Joystick: {
        SDL_Joystick* j = getJoy(k.device);
        if (j) return SDL_GetJoystickButton(j, k.v);
      }
    }
    return false;
  }


  bool getCoord(Coord& c) {
    switch (c.t) {
      case Type::Mouse: 
        SDL_GetMouseState(&c.x, &c.y);
        return true;

      case Type::Joystick:
        SDL_Joystick* j = getJoy(c.device);
        if (j) {
          c.x = SDL_GetJoystickAxis(j, c.Xaxis);
          c.y = SDL_GetJoystickAxis(j, c.Yaxis);
          return true;
        }
    }
    return false;
  }


  int JoystickCount() {
    return joy_count;
  }


  int JoystickNumAxes(int device) {
    SDL_Joystick* j = getJoy(device);
    if (j) SDL_GetNumJoystickAxes(j);
    return -1;
  }


  int openAllJoystick() {
    if (joy_opend) {
      return joy_count;
    }

    SDL_JoystickID* jid = SDL_GetJoysticks(&joy_count);
    for (int i=0; i<joy_count; ++i) {
      SDL_Joystick* j = SDL_OpenJoystick(jid[i]);
      joys.push_back(j);
      if (!j) {
        Error("Open joystick fail, {}", SDL_GetError());
      }
    }
    SDL_free(jid);
    joy_opend = true;
    return joy_count;
  }

}