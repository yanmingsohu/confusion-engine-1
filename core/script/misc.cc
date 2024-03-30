#include "core/config.h"
#include "core/script/script_import.h"
#include "core/gobj.h"
#include "core/bus/bus.h"
#include "core/log.h"

namespace cfeg {

  static void log(std::string a) {
    spdlog::info(a);
  }


  static void dbg(std::string a) {
    spdlog::debug(a);
  }


  /**
   * log("hello");
   * dbg("debug");
   * load_material("material/bakedColor.filamat", "DefaultMaterial");
   * load_script("script/testEveryThread.as", false);
   */
  void script_misc_functions() {
    glb_func("void log(const string &in)", log);
    glb_func("void dbg(const string &in)", dbg);
    glb_func("void load_material(const string &in, const string &in)", 
      bus::load_material);
    glb_func("void load_script(const string &in, bool et=false)",
      bus::load_script);
  }

}