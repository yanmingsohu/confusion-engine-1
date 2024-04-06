namespace filament {
  class Engine;
}

namespace cfeg {
  class FileSystem;
  class MaterialFactory;
  class Screen;
  class FrameSync;
  class GameInput;
}

class asIScriptEngine;


namespace cfeg::singleton {

  void initialization();
  void destruction();

  filament::Engine& getEngine();
  cfeg::FileSystem& getFilesystem();
  cfeg::MaterialFactory& getMaterialFactory();
  asIScriptEngine& getScriptEngine();
  cfeg::Screen& getScreen();
  cfeg::FrameSync& globalSync();
  cfeg::GameInput& getInput();

}