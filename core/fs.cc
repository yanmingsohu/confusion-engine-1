#include "core/fs.h"
#include "physfs.h"
#include "spdlog/spdlog.h"
#include <string>
#include <mutex>

namespace cfeg {

  static std::mutex fs_mutex;
  int FileSystem::count = 0;

  FileSystem::FileSystem() {
    std::lock_guard<std::mutex> guard(fs_mutex);
    if (count == 0) {
      PHYSFS_init(0);
    }
    ++count;
  }

  FileSystem::~FileSystem() {
    std::lock_guard<std::mutex> guard(fs_mutex);
    --count;
    if (count == 0) {
      PHYSFS_deinit();
    }
  }

  bool FileSystem::mount(std::string dir, bool optional) const {
    if (!PHYSFS_mount(dir.c_str(), "/", 1)) {
      if (optional) {
        spdlog::info("Skip mount {}", dir);
      } else {
        spdlog::error("Cannot mount {} {}", dir, PHYSFS_getLastError());
      }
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