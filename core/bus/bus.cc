#include "core/bus/includs.h"
#include "core/bus/file_loader.h"
#include "core/bus/game_object.h"
#include "core/bus/graph.h"
#include "core/bus/script_work.h"

namespace cfeg::bus {


  static bool _running = false;
  static FileLoaderManager* _fileLoader;
  static ScriptWorkManager* _scriptWorks;
  static GraphManager* _graphManager;
  static GameObjectManager* _goManager;


  void initialization() {
    assert((_running == false) && "bad state");
    _running = true;

    _fileLoader = new FileLoaderManager();
    _scriptWorks = new ScriptWorkManager();
    _graphManager = new GraphManager();
    _goManager = new GameObjectManager();
  }


  void destruction() {
    assert(_running && "bad state");
    _running = false;

    delete _goManager;
    delete _graphManager;
    delete _scriptWorks;
    delete _fileLoader;
  }


  bool running() {
    return _running;
  }


  FileLoaderManager* fileLoader() {
    return _fileLoader;
  }


  ScriptWorkManager* scriptWorks() {
    return _scriptWorks;
  }


  GraphManager* graphManager() {
    return _graphManager;
  }


  GameObjectManager* goManager() {
    return _goManager;
  }

}