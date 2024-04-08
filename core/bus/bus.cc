#include "core/bus/includs.h"
#include "core/bus/file_loader.h"
#include "core/bus/game_object.h"
#include "core/bus/graph.h"
#include "core/bus/script_work.h"

namespace cfeg::bus {

  struct Var;
  static bool _running = false;
  static Var* var;


  struct Var {
    FileLoaderManager _fileLoader;
    ScriptWorkManager _scriptWorks;
    GraphManager _graphManager;
    GameObjectManager _goManager;
  };


  void initialization() {
    assert((_running == false) && "bad state");
    _running = true;
    var = new Var();
  }


  void destruction() {
    assert(_running && "bad state");
    _running = false;
    delete var;
    var = 0;
  }


  bool running() {
    return _running;
  }


  FileLoaderManager* fileLoader() {
    return &(var->_fileLoader);
  }


  ScriptWorkManager* scriptWorks() {
    return &(var->_scriptWorks);
  }


  GraphManager* graphManager() {
    return &(var->_graphManager);
  }


  GameObjectManager* goManager() {
    return &(var->_goManager);
  }

}