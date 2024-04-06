#include "SDL3/SDL.h"
#include "core/singleton.h"
#include "core/script/script_import.h"
#include "core/script/enum_helper.h"
#include "core/screen.h"
#include "core/input.h"

namespace cfeg {


  static void regEnum() {
    Enum::regType<SDL_Scancode>("ScanCode", Enum::removePrefix("SDL_SCAN"));
    Enum::regType<input::MouseKey>("MouseKey");
    Enum::regType<input::Type>("Type");
  }


  static void classKey() {
    using T = input::Key;
    ClassInfo<T> c("Key");
    c.objValue();
    c.prop("uint32", "v", asOFFSET(T, v));
    c.prop("Type", "t", asOFFSET(T, t));
    c.prop("int", "device", asOFFSET(T, device));
  }


  static void classCoord() {
    using T = input::Coord;
    ClassInfo<T> c("Coord");
    c.objValue();
    c.prop("float", "x", asOFFSET(T, x));
    c.prop("float", "y", asOFFSET(T, y));
    c.prop("Type", "t", asOFFSET(T, t));
    c.prop("int", "device", asOFFSET(T, device));
    c.prop("int", "Xaxis", asOFFSET(T, Xaxis));
    c.prop("int", "Yaxis", asOFFSET(T, Yaxis));
  }


  static void functions() {
    glb_func("bool isPress(Key &in)", input::isPress);
    glb_func("bool isRelease(Key &in)", input::isRelease);
    //TODO: Maybe not work on Joystick
    glb_func("bool getCoord(Coord &out)", input::getCoord); 
    glb_func("int JoystickCount()", input::JoystickCount);
    glb_func("int JoystickNumAxes(int)", input::JoystickNumAxes);
    glb_func("int openAllJoystick()", input::openAllJoystick);
  }


  void script_input() {
    Namespace input_ns("input");
    regEnum();
    classKey();
    classCoord();
    functions();
  }

}