#pragma once
#include "core/config.h"
#include <string>
#include <memory>

struct aiScene;

namespace Assimp {
  class Importer;
}


namespace cfeg {

  typedef std::unique_ptr<aiScene> ModelData;
  typedef long fileLength;

  
  class FixBuffer {
  public:

    FixBuffer();
    FixBuffer(fileLength s, char* buf);
    FixBuffer(FixBuffer&);
    virtual ~FixBuffer();

    char* operator*();
    char* operator->();
    void operator=(FixBuffer&);
    std::string string();
    char* get();
    char operator[](int);
    fileLength size();
    void set(char* buf, fileLength);
    char* release();
    
  private:
    typedef std::unique_ptr<char[]> Buffer;

    Buffer pbuf;
    fileLength _size;
  };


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
    // Unsafe: User must delete <buf[]> memory.
    bool readFile(std::string filename, char **buf, fileLength &size);
    bool readFile(std::string filename, FixBuffer &sbuf);
    ModelData load3dres(std::string file);
  };

}