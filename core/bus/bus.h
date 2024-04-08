#pragma once
// #include "core/gobj.h"
#include <memory>
#include <string>

struct aiScene;

namespace filament  {
  class Scene;
  class Engine;
}

namespace cfeg {
  class Screen;
  class Frame;
}

namespace cfeg::bus {
  
  class ScriptWorkThread;
  class ScriptWorkManager;
  class FileLoaderManager;
  class GraphManager;
  class GameObjectManager;

  using ObjID = uint32_t;


  struct GameObjectMeta {
    std::string name;
    std::string primitive;
    std::string logic;
    std::string moduleName;
  };
    
  void initialization();
  void destruction();
  
  bool running();
  FileLoaderManager* fileLoader();
  ScriptWorkManager* scriptWorks();
  GraphManager* graphManager();
  GameObjectManager* goManager();

  // 在主线程的渲染循环中调用, 函数应该在执行了 maxMS 指定的毫秒后返回
  // 并在下一次执行时继续未完成的任务.
  void doing_graph_processor(Frame&, bool once = false);

  void load_script(std::string& filename, bool everyThread=false);
  void load_material(std::string& filename, std::string& mName);
  void put_object_meta(GameObjectMeta& m);
  ObjID make_game_object(std::string& filename);
  void remove_game_object(ObjID id);
  void loadScriptList(std::string path);

}