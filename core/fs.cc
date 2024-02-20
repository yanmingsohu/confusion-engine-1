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
      return PHYSFS_readBytes(fh, pvBuffer, pSize * pCount);  
    }

    size_t Write( const void* pvBuffer, size_t pSize, size_t pCount) { 
      spdlog::warn("readonly fs");
      return -1;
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

    bool Exists( const string& pFile) const {
      return PHYSFS_exists(pFile.c_str());
    }

    bool Exists( const char* pFile) const {
      return PHYSFS_exists(pFile);
    }

    // Get the path delimiter character we'd like to see
    char getOsSeparator() const {
      return '/';
    }

    Assimp::IOStream* Open( const string& pFile, const string& pMode) {
      return Open(pFile.c_str(), pMode.c_str());
    }

    Assimp::IOStream* Open(const char* pFile, const char* pMode = "rb") {
      auto file = PHYSFS_openRead(pFile);
      if (!file) {
        return 0;
      }
      return new FSIOStream(pFile, file);
    }

    void Close(Assimp::IOStream* pFile) { 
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
    spdlog::info("Filesystem exit");
  }


  bool FileSystem::mount(string dir, bool optional) const {
    if (!PHYSFS_mount(dir.c_str(), "/", 1)) {
      if (optional) {
        spdlog::warn("Skip mount {}", dir);
      } else {
        spdlog::error("Cannot mount {} {}", dir, PHYSFS_getLastError());
      }
      return false;
    } else {
      spdlog::info("fs mount {}", dir);
    }
    return true;
  }


  bool FileSystem::readFile(string filename, char **buf, fileLength &size) {
    auto file = PHYSFS_openRead(filename.c_str());
    if (!file) {
      spdlog::error("cannot open file {} {}", filename, PHYSFS_getLastError());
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


  ModelData FileSystem::load3dres(string file) {
    resImp->SetIOHandler(new FSIOSystem(this));

    const aiScene* scene = resImp->ReadFile(file,
        aiProcess_CalcTangentSpace       |
        aiProcess_Triangulate            |
        aiProcess_JoinIdenticalVertices  |
        aiProcess_SortByPType);

    if (scene == 0) {
      spdlog::error("Load 3D RES {}: {}", file, resImp->GetErrorString());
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