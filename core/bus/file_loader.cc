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


  void load_material(std::string& filename, std::string& mName, bool def) {
    auto fcb = [mName, def](std::string& fn, FixBuffer buf) {
      cfeg::MaterialFactory &mf = cfeg::singleton::getMaterialFactory();
      mf.loadMaterial(mName, buf, def);
      Debug("Load{}meterial [{}]=`{}`", def?" DEFAULT ":" ", mName, fn);
    };

    fileLoader()->push(FileLoaderManager::Req(filename, fcb));
  }


  std::string FileLoaderManager::Req::trim(std::string& s) {
    int st = 0;
    int ed = s.size()-1;

    while ((st < s.size()) && std::isspace(s[st])) ++st;
    while ((ed > 0) && std::isspace(s[ed])) --ed;

    return s.substr(st, ed+1);
  }

}