#include "filament/Engine.h"
#include "angelscript.h"
#include <assert.h>

#include "core/singleton.h"
#include "core/fs.h"
#include "core/screen.h"
#include "core/log.h"
#include "core/frame.h"
#include "core/backend.h"

namespace cfeg::singleton {

  struct EngineRef {
    filament::Engine *engine;

    EngineRef() {
      // engine = filament::Engine::create(FILAMENT_DRIVER_N);
      filament::Engine::Config engineConfig = {};
      engine = filament::Engine::Builder()
                .backend(FILAMENT_DRIVER_N)
                .featureLevel(filament::backend::FeatureLevel::FEATURE_LEVEL_3)
                .config(&engineConfig)
                .build();
    }
    ~EngineRef() {
      filament::Engine::destroy(&engine);
      Info("Render Engine exit");
    }
  };


  struct ScriptEngineRef {
    asIScriptEngine *engine;

    ScriptEngineRef() {
      engine = asCreateScriptEngine();
    }
    ~ScriptEngineRef() {
      engine->ShutDownAndRelease();
      engine = 0;
      Info("Script Engine exit");
    }
  };


  struct Var {
    EngineRef er;
    cfeg::FileSystem fs;
    cfeg::MaterialFactory mf;
    ScriptEngineRef se;
    cfeg::Screen sc;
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


  asIScriptEngine& getScriptEngine() {
    assert(var && "Not initialization");
    return *var->se.engine;
  }


  cfeg::Screen& getScreen() {
    assert(var && "Not initialization");
    return var->sc;
  }


  cfeg::FrameSync& globalSync() {
    static FrameSync s;
    return s;
  }

}