#include "core/log.h"
#include "core/fs.h"
#include "physfs.h"
#include "spdlog/spdlog.h"
#include "assimp/Importer.hpp"
#include "assimp/scene.h"
#include "assimp/postprocess.h"
#include "assimp/IOStream.hpp"
#include "assimp/IOSystem.hpp"
#include <string>
#include <mutex>
#include <memory>

namespace cfeg {

  using string = std::string;
  static std::mutex fs_mutex;
  int FileSystem::count = 0;

  
  class FSIOStream : public Assimp::IOStream {
  protected:
    const string file;
    PHYSFS_File *fh;

    FSIOStream(const string &f, PHYSFS_File *h) : file(f), fh(h) {
    }

  public:
    virtual ~FSIOStream() {
      PHYSFS_close(fh);
    }

    size_t Read( void* pvBuffer, size_t pSize, size_t pCount) {
      return PHYSFS_readBytes(fh, pvBuffer, pSize * pCount) / pSize;
    }

    size_t Write( const void* pvBuffer, size_t pSize, size_t pCount) { 
      // return PHYSFS_writeBytes(fh, pvBuffer, pSize * pCount) / pSize;
      Warn("readonly fs");
      return 0;
    }

    aiReturn Seek(size_t pOffset, aiOrigin pOrigin) { 
      PHYSFS_uint64 ppos = -1;

      switch (pOrigin) {
        case aiOrigin_SET:
          ppos = pOffset;
          break;
        case aiOrigin_CUR: {
          auto pos = PHYSFS_tell(fh);
          if (pos < 0) {
            return aiReturn_FAILURE; 
          } 
          ppos = pos + pOffset;
          break;
        }
        case aiOrigin_END: {
          auto size = PHYSFS_fileLength(fh);
          if (size < 0) {
            return aiReturn_FAILURE; 
          }
          ppos = size + pOffset;
          break;
        }
        default:
          return aiReturn_FAILURE; 
      }

      return PHYSFS_seek(fh, ppos) ?aiReturn_SUCCESS :aiReturn_FAILURE;
    }

    size_t Tell() const { 
      return PHYSFS_tell(fh);
    }

    size_t FileSize() const { 
      return PHYSFS_fileLength(fh);
    }

    void Flush() { 
      PHYSFS_flush(fh);
    }
    
    friend class FSIOSystem;
  };


  class FSIOSystem : public Assimp::IOSystem {
  public:
    FSIOSystem(FileSystem *fs) {}
    ~FSIOSystem() {}

    bool Exists( const char* pFile) const override {
      return PHYSFS_exists(pFile);
    }

    // Get the path delimiter character we'd like to see
    char getOsSeparator() const {
      return '/';
    }

    Assimp::IOStream* Open(const char* pFile, const char* pMode = "rb") override {
      auto file = PHYSFS_openRead(pFile);
      if (!file) {
        return 0;
      }
      return new FSIOStream(pFile, file);
    }

    void Close(Assimp::IOStream* pFile) override { 
      delete pFile; 
    }
  };


  FileSystem::FileSystem() {
    std::lock_guard<std::mutex> guard(fs_mutex);
    if (count == 0) {
      PHYSFS_init(0);
    }
    ++count;

    resImp = new Assimp::Importer();
    resImp->SetIOHandler(new FSIOSystem(this)); // safe
  }


  FileSystem::~FileSystem() {
    std::lock_guard<std::mutex> guard(fs_mutex);
    --count;
    if (count == 0) {
      PHYSFS_deinit();
    }
    delete resImp;
    Info("Filesystem exit");
  }


  bool FileSystem::mount(string dir, bool optional) const {
    if (!PHYSFS_mount(dir.c_str(), "/", 1)) {
      if (optional) {
        Warn("Skip mount {}", dir);
      } else {
        Error("Cannot mount {} {}", dir, PHYSFS_getLastError());
      }
      return false;
    } else {
      Info("fs mount {}", dir);
    }
    return true;
  }


  bool FileSystem::readFile(string filename, char **buf, fileLength &size) {
    auto file = PHYSFS_openRead(filename.c_str());
    if (!file) {
      Error("Cannot open file `{}`, {}", filename, PHYSFS_getLastError());
      return false;
    }
    size = PHYSFS_fileLength(file);
    *buf = new char[size];
    PHYSFS_readBytes(file, *buf, PHYSFS_sint64(size));
    PHYSFS_close(file);
    return true;
  }


  bool FileSystem::readFile(string filename, FixBuffer &sbuf) {
    fileLength size = 0;
    char *buf = 0;
    bool r = readFile(filename, &buf, size);
    sbuf.set(buf, size);
    return r;
  }


  fileLength FileSystem::writeFile(string filename, const char *buf, fileLength size) {
    auto file = PHYSFS_openWrite(filename.c_str());
    if (!file) {
      Error("Cannot open file `{}`, {}", filename, PHYSFS_getLastError());
      return 0;
    }
    return PHYSFS_writeBytes(file, buf, size);
  }


  bool FileSystem::setWriteDir(std::string dir) {
    if (PHYSFS_setWriteDir(dir.c_str())) {
      readonly = false;
      return true;
    }
    return false;
  }


  fileLength FileSystem::writeFile(string filename, string buf) {
    return writeFile(filename, buf.c_str(), fileLength(buf.size()));
  }


  ModelData FileSystem::load3dres(string file) {
    resImp->SetIOHandler(new FSIOSystem(this));

    const aiScene* scene = resImp->ReadFile(file,
        aiProcess_CalcTangentSpace       |
        aiProcess_Triangulate            |
        aiProcess_JoinIdenticalVertices  |
        aiProcess_SortByPType);

    if (scene == 0) {
      Error("Load 3D RES {}: {}", file, resImp->GetErrorString());
      return 0;
    }

    std::unique_ptr<aiScene> p(resImp->GetOrphanedScene());
    return std::move(p);
  }


  FixBuffer::FixBuffer(fileLength l, char* b) : pbuf(b), _size(l) {
  }


  FixBuffer::FixBuffer() : pbuf(0), _size(0) {
  }


  FixBuffer::FixBuffer(FixBuffer &other) 
  : pbuf(std::move(other.pbuf)), _size(other._size) {
    other._size = 0;
  }


  FixBuffer::FixBuffer(FixBuffer &&other) 
  : pbuf(std::move(other.pbuf)), _size(other._size) {
    other._size = 0;
  }


  void FixBuffer::operator=(FixBuffer &ot) {
    this->pbuf = std::move(ot.pbuf);
    this->_size = ot._size;
    ot._size = 0;
  }


  void FixBuffer::operator=(FixBuffer &&ot) {
    this->pbuf = std::move(ot.pbuf);
    this->_size = ot._size;
    ot._size = 0;
  }


  FixBuffer::~FixBuffer() {
    _size = 0;
  }


  char* FixBuffer::operator*() {
    return pbuf.get();
  }
  char* FixBuffer::operator->() {
    return pbuf.get();
  }
  std::string FixBuffer::string() {
    return std::string(pbuf.get(), _size);
  }
  char* FixBuffer::get() {
    return pbuf.get();
  }


  char FixBuffer::operator[](int i) {
    return pbuf[i];
  }


  fileLength FixBuffer::size() {
    return _size;
  }


  void FixBuffer::set(char* buf, fileLength s) {
    pbuf.reset(buf);
    _size = s;
  }


  char* FixBuffer::release() {
    return pbuf.release();
  }


  FixBuffer::operator bool() {
    return static_cast<bool>(pbuf);
  }
}