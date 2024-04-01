#include "core/bus/bus.h"
#include "core/bus/file_loader.h"
#include "core/bus/includs.h"
#include <cctype>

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
      if (q.popTimeout(fr)) {
        FixBuffer buf;
        if (fs.readFile(fr.filename, buf)) {
          fr.callback(fr.filename, buf);
        }
      }
    }
  }


  void FileLoaderManager::push(Req &&f) {
    q.push(std::forward<Req>(f));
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


  std::string FileLoaderManager::Req::trim(std::string& s) {
    int st = 0;
    int ed = s.size()-1;

    while (std::isspace(s[st])) ++st;
    while (std::isspace(s[ed])) --ed;

    return s.substr(st, ed+1);
  }

}