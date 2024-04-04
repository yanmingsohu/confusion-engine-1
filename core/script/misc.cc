#include "core/config.h"
#include "core/script/script_import.h"
#include "core/gobj.h"
#include "core/bus/bus.h"
#include "core/log.h"
#include <random>


namespace cfeg {

  static void log(std::string a) {
    spdlog::info(a);
  }


  static void dbg(std::string a) {
    spdlog::debug(a);
  }


  static double randd() {
    static std::default_random_engine re;
    static std::uniform_real_distribution<double> unif(0, 1);
    return unif(re);
  }


  /**
   * log("hello");
   * dbg("debug");
   * //Name "default" is set to default material
   * load_material("material/bakedColor.filamat", "default");
   * load_script("script/testEveryThread.as", false);
   * double randd();
   * void loadScriptList("script/script_list.txt")
   */
  void script_misc_functions() {
    glb_func("void log(const string &in)", log);
    glb_func("void dbg(const string &in)", dbg);
    glb_func("void load_material(const string &in, const string &in, bool def=false)", 
      bus::load_material);
    glb_func("void load_script(const string &in, bool et=false)",
      bus::load_script);
    glb_func("double randd()", randd);
    glb_func("void loadScriptList(string &in)", bus::loadScriptList);
  }

}