#pragma once
#include <stdint.h>
#include <utils/Entity.h>
#include <string>
#include <map>
#include <memory>
#include "core/fs.h"
#include "core/types.h"
#include "core/singleton.h"
#include "filament/Engine.h"

class SDL_Window;
union SDL_Event;

namespace filament {
  class Engine;
  class Renderer;
  class SwapChain;
  class Camera;
  class View;
  class Scene;
  class MaterialInstance;
  class Skybox;
  class Texture;
}


namespace cfeg {

  static const char APP_NAME[] = "Confusion Game Engine";

  class FileSystem;
  class Mat;
  class Screen;
  class Skybox;


  // 保持一个 Filament 对象, 不能复制, 不能释放所有权.
  template<class T>
  class FilamentHandle : NoCopy {
  protected:
    T* obj;
  public:
    FilamentHandle() : obj(0) {}
    virtual ~FilamentHandle() {
      release();
    }
    inline T* get() {
      return obj;
    }
    T* operator*() {
      return obj;
    }
    inline void release() {
      if (obj) {
        singleton::getEngine().destroy(obj);
        obj = 0;
      }
    }
    inline void reset(T* p) {
      release();
      obj = p;
    }
    explicit operator bool() {
      return 0 != obj;
    }
  };


  class Texture : public FilamentHandle<filament::Texture> {
  public:
    struct Inf {
      uint32_t width = 0;
      uint32_t height = 0;
      uint32_t depth;
      uint8_t levels;
      uint8_t samplerType;    // backend::PixelDataType
      uint16_t format;         // backend::TextureFormat
      uint8_t usage;          // backend::TextureUsage
      uint8_t sr, sg, sb, sa; // backend::TextureSwizzle
      std::string file;
    };

    bool build(Inf&);
  };


  // 总是持有一个唯一
  class Skybox : public FilamentHandle<filament::Skybox> {
  private:
    Texture tex;
  public:
    struct Inf {
      Vec4f color = {0};
      float intensity = 30000.0f; // FIndirectLight::DEFAULT_INTENSITY;
      bool sun = false;
      Texture::Inf tex;
    };

    bool build(Inf&);
  };


  struct CameraInf {
    double fov = 60;
    double aspect = 800/600;
    double near = 0.1;
    double far = 50;
    bool useVertical = true; // Camera::Fov
  };


  class Screen : NoCopy {
  private:
    SDL_Window *sdl_win = 0;
    SDL_Event *event = 0;
    filament::Renderer* renderer = 0;
    filament::SwapChain* swapChain = 0;
    filament::Camera* camera = 0;
    utils::Entity cameraEnt;
    filament::View* view = 0;
    filament::Scene* scene = 0;

    int width, height;
    std::string title;
    Skybox skybox;

  public:
    bool run;

    Screen();
    virtual ~Screen();

    bool init();
    void oneFrame();
    void addEntity(utils::Entity);
    void setCamera(CameraInf &inf);
    void updateCamera(Vec3f& eye, Vec3f& center, Vec3f& up);
    void setTitle(std::string);
    filament::Scene* getScene();
    void setSkybox(Skybox::Inf&);
    
  private:  
    void releaseMaterial();
    void releaseSDL();
  };


  class MaterialFactory : NoCopy {
  private:
    std::map<std::string, Mat*> materials;
    Mat* defaultMat;

    void releaseMaterial();

  public:
    MaterialFactory() = default;
    virtual ~MaterialFactory();
    int size();

    // return NULL cannot found.
    filament::MaterialInstance* getMat(std::string resName, 
      bool independent=false, bool defaultIns=true);
    
    void loadMaterial(std::string filename, 
      std::string resName, bool setDefault=false);
    void loadMaterial(std::string resName, FixBuffer buf, bool setDefault=false);
  };


  class Frame {
  private:
    uint64_t b = 0;
    uint64_t e = 0;
    uint64_t fc = 0;
    const uint64_t fps;
    const float fpsms;
    uint64_t pff = 0;
    float pffms;
  public:
    Frame(uint64_t fps=60);
    void begin();
    void end();
    void wait();
    void print();
    float usedTime();
    float waitTime();
    float frameTime();
    double now();
  };
}