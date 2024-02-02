#pragma once
#include <string>
#include "physfs.h"

namespace cfeg {

  class FileSystem {
  private:
    static int count;

  public:
    FileSystem();
    virtual ~FileSystem();

    bool mount(std::string dir, bool optional=true) const;
    bool readFile(std::string filename, char **buf, PHYSFS_sint64 &size);
    bool readFile(std::string filename, std::string &sbuf);
  };

}