#include "filament/Engine.h"
#include "angelscript.h"
#include <assert.h>

#include "core/singleton.h"
#include "core/fs.h"
#include "core/screen.h"
#include "core/log.h"
#include "core/frame.h"
#include "core/backend.h"
#include "core/input.h"

namespace cfeg::singleton {

  struct EngineRef {
    filament::Engine *engine;

    EngineRef() {
      engine = filament::Engine::create(FILAMENT_DRIVER_N);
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
    GameInput gi;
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


  cfeg::GameInput& getInput() {
    return var->gi;
  }

}