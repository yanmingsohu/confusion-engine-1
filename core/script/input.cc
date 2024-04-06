#include "SDL3/SDL.h"
#include "core/singleton.h"
#include "core/script/script_import.h"
#include "core/script/enum_helper.h"
#include "core/screen.h"
#include "core/input.h"

namespace cfeg {

  static void regEnum() {
    Enum::regType<SDL_KeyCode>("KeyCode", Enum::removePrefix("SDL"));
  }


  static bool isPress(SDL_KeyCode k) {
    return singleton::getInput().isPressKey(k);
  }


  static bool isRelease(SDL_KeyCode k) {
    return singleton::getInput().isReleaseKey(k);
  }


  static void functions() {
    glb_func("bool isPress(KeyCode)", isPress);
    glb_func("bool isRelease(KeyCode)", isRelease);
  }


  void script_input() {
    Namespace input_ns("input");
    regEnum();
    functions();
  }

}