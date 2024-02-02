#pragma once
#include "core/config.h"
#include "physfs.h"
#include <string>

struct aiScene;

namespace Assimp {
  class Importer;
}


namespace cfeg {

  typedef void (*ModuleRecvFN)(const aiScene*);


  /**
   * not thread safe
   */
  class FileSystem : public NoCopy {
  private:
    static int count;
    Assimp::Importer *resImp;

  public:
    FileSystem();
    virtual ~FileSystem();

    bool mount(std::string dir, bool optional=true) const;
    bool readFile(std::string filename, char **buf, PHYSFS_sint64 &size);
    bool readFile(std::string filename, std::string &sbuf);
    bool load3dres(std::string file, ModuleRecvFN);
  };

}