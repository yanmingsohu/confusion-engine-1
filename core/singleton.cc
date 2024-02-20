#include "core/singleton.h"
#include "core/fs.h"
#include "filament/Engine.h"
#include <assert.h>

namespace cfeg {
namespace singleton {

  struct Var {
    filament::Engine *engine;
    cfeg::FileSystem fs;

    Var() {
      engine = filament::Engine::create(filament::Engine::Backend::VULKAN);
    }

    ~Var() {
      filament::Engine::destroy(&engine);
    }
  };

  static Var *var = 0;


  void initialization() {
    var = new Var();
  }


  void destruction() {
    delete var;
    var = 0;
  }


  filament::Engine& getEngine() {
    assert(var && "Not initialization");
    return *var->engine;
  }


  cfeg::FileSystem& getFilesystem() {
    assert(var && "Not initialization");
    return var->fs;
  }

}
}