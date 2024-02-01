#pragma once
#include <stdint.h>

// namespace utils {};
class SDL_Window;
union SDL_Event;

namespace filament {
  class Engine;
  class Renderer;
  class SwapChain;
  class Camera;
  class View;
  class Scene;
}

namespace utils {
  class Entity;
}


namespace cfeg {

  static const char APP_NAME[] = "Confusion Game Engine";

  class FileSystem;

  class Screen {
  private:
    SDL_Window *sdl_win;
    SDL_Event *event;
    filament::Engine* engine;
    filament::Renderer* renderer;
    filament::SwapChain* swapChain;
    filament::Camera* camera;
    filament::View* view;
    filament::Scene* scene;

    int width, height;
    FileSystem *fs;


  public:
    bool run;

    Screen(FileSystem *f);
    virtual ~Screen();

    bool init();
    void oneFrame();
    void addEntity(utils::Entity* e);
    void setCamera();
    void updateCamera();
    void triangle();
  };


  class Frame {
  private:
    uint64_t b;
    uint64_t e;
    uint64_t fc;
    uint64_t fps;
    uint64_t pff;
  public:
    Frame(uint64_t fps=60);
    void begin();
    void end();
    void wait();
    void print();
  };
}