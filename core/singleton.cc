#include "core/singleton.h"
#include "core/fs.h"
#include "core/screen.h"
#include "spdlog/spdlog.h"
#include "filament/Engine.h"
#include <assert.h>

namespace cfeg {
namespace singleton {

  struct EngineRef {
    filament::Engine *engine;

    EngineRef() {
      engine = filament::Engine::create(filament::Engine::Backend::VULKAN);
    }
    ~EngineRef() {
      filament::Engine::destroy(&engine);
      spdlog::info("Engine exit");
    }
  };


  struct Var {
    EngineRef er;
    cfeg::FileSystem fs;
    cfeg::MaterialFactory mf;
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
    return *var->er.engine;
  }


  cfeg::FileSystem& getFilesystem() {
    assert(var && "Not initialization");
    return var->fs;
  }


  cfeg::MaterialFactory& getMaterialFactory() {
    assert(var && "Not initialization");
    return var->mf;
  }

}
}