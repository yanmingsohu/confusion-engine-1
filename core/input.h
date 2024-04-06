#pragma once
#include <stdint.h>

union SDL_Event;


namespace cfeg::input {

  enum class Type : uint8_t {
    Unknow,
    Keyboard,
    Mouse,
    Joystick,
  };


  enum class MouseKey : uint32_t {
    L = 1, M, R,
    X1, X2,
  };


  struct Key {
    uint32_t v = 0;
    Type t = Type::Unknow;
    int device = -1;
  };


  struct Coord {
    float x;
    float y;
    Type t = Type::Unknow;
    int device = -1;
    int Xaxis = -1;
    int Yaxis = -1;
  };


  bool isPress(Key& k);
  bool isRelease(Key& k);
  bool getCoord(Coord& c);

  int JoystickCount();
  int JoystickNumAxes(int);
  int openAllJoystick();

  // for key mapping
  Key whatKeyNow(SDL_Event*);
  Coord whatCoordNow(SDL_Event*);

}