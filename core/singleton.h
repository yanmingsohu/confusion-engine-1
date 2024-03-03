namespace filament {
  class Engine;
}

namespace cfeg {
  class FileSystem;
  class MaterialFactory;
}


namespace cfeg::singleton {

  void initialization();
  void destruction();

  filament::Engine& getEngine();
  cfeg::FileSystem& getFilesystem();
  cfeg::MaterialFactory& getMaterialFactory();

}