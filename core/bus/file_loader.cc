#include "core/bus/bus.h"
#include "core/bus/file_loader.h"
#include "core/bus/includs.h"

namespace cfeg::bus {

  FileLoaderManager::FileLoaderManager() : t(&FileLoaderManager::run, this) {
  }


  FileLoaderManager::~FileLoaderManager() {
    t.join();
  }


  void FileLoaderManager::run() {
    auto& fs = cfeg::singleton::getFilesystem();

    while (running()) {
      Req fr;
      if (q.wait_dequeue_timed(fr, std::chrono::seconds(1))) {
        FixBuffer buf;
        if (fs.readFile(fr.filename, buf)) {
          fr.callback(fr.filename, buf);
        }
      }
    }
  }


  void FileLoaderManager::push(Req &&f) {
    auto r = q.enqueue(f);
    assert(r && "cannot enqueue");
  }


  void load_material(std::string& filename, std::string& mName) {
    auto fcb = [&](std::string& fn, FixBuffer buf) {
      cfeg::MaterialFactory &mf = cfeg::singleton::getMaterialFactory();
      int size = mf.size();
      mf.loadMaterial(mName, buf, size == 0);
      Debug("Load meterial [{}]=`{}`", mName, filename);
    };

    fileLoader()->push(FileLoaderManager::Req(filename, fcb));
  }

}