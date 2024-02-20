namespace filament {
  class Engine;
}

namespace cfeg {
  class FileSystem;

namespace singleton {

  void initialization();
  void destruction();

  filament::Engine& getEngine();
  cfeg::FileSystem& getFilesystem();

}
}