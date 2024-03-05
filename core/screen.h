#pragma once
#include <stdint.h>
#include <utils/Entity.h>
#include <string>
#include <map>
#include <memory>
#include "core/fs.h"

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
}


namespace cfeg {

  static const char APP_NAME[] = "Confusion Game Engine";

  class FileSystem;
  class Mat;


  class Screen {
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

  public:
    bool run;

    Screen();
    virtual ~Screen();

    bool init();
    void oneFrame();
    void addEntity(utils::Entity e);
    void setCamera();
    void updateCamera();
    void triangle(); //DEMO only
    void setTitle(std::string t);
    filament::Scene* getScene();
    

  private:  
    void releaseMaterial();
    void releaseSDL();
  };


  class MaterialFactory {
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