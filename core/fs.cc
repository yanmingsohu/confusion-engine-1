#include "core/fs.h"
#include "physfs.h"
#include "spdlog/spdlog.h"
#include <string>

namespace cfeg {

  int FileSystem::count = 0;

  FileSystem::FileSystem() {
    if (count == 0) {
      PHYSFS_init(0);
    }
    ++count;
  }

  FileSystem::~FileSystem() {
    --count;
    if (count == 0) {
      PHYSFS_deinit();
    }
  }

  bool FileSystem::mount(std::string dir) const {
    if (!PHYSFS_mount(dir.c_str(), "/", 1)) {
      spdlog::error("cannot mount {} {}", dir, PHYSFS_getLastError());
      return false;
    }
    return true;
  }

  bool FileSystem::readFile(std::string filename, char **buf, PHYSFS_sint64 &size) {
    auto file = PHYSFS_openRead(filename.c_str());
    if (!file) {
      spdlog::error("cannot open file {} {}", filename, PHYSFS_getLastError());
      return false;
    }
    size = PHYSFS_fileLength(file);
    *buf = new char[size];
    PHYSFS_readBytes(file, *buf, size);
    return true;
  }

  bool FileSystem::readFile(std::string filename, std::string &sbuf) {
    PHYSFS_sint64 size = 0;
    char *buf = 0;
    bool r = readFile(filename, &buf, size);
    sbuf = std::string(buf, size);
    return r;
  }

}