namespace filament {
  class Engine;
}

namespace cfeg {
  class FileSystem;
  class MaterialFactory;
}

class asIScriptEngine;


namespace cfeg::singleton {

  void initialization();
  void destruction();

  filament::Engine& getEngine();
  cfeg::FileSystem& getFilesystem();
  cfeg::MaterialFactory& getMaterialFactory();
  asIScriptEngine& getScriptEngine();

}