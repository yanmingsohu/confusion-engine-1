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

  
  /**
   * 内存缓冲区句柄, 使用 '=' 运算会转交所有权.
   */
  class FixBuffer {
  public:

    FixBuffer();
    FixBuffer(fileLength s, char* buf);
    FixBuffer(FixBuffer&);
    FixBuffer(FixBuffer&&);
    virtual ~FixBuffer();

    char* operator*();
    char* operator->();
    void operator=(FixBuffer&);
    void operator=(FixBuffer&&);
    std::string string();
    char* get();
    char operator[](int);
    fileLength size();
    void set(char* buf, fileLength);
    // 转交内存所有权, 返回的指针必须释放.
    char* release();
    explicit operator bool();
    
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