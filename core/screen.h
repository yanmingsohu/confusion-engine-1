#pragma once
#include <stdint.h>
#include <utils/Entity.h>
#include <string>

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
    utils::Entity cameraEnt;
    filament::View* view;
    filament::Scene* scene;

    int width, height;
    FileSystem *fs;
    std::string title;

  public:
    bool run;

    Screen(FileSystem *f);
    virtual ~Screen();

    bool init();
    void oneFrame();
    void addEntity(utils::Entity e);
    void setCamera();
    void updateCamera();
    void triangle(); //DEMO only
    void setTitle(std::string t);
    filament::Engine* getEngine();
    filament::Scene* getScene();
  };


  class Frame {
  private:
    uint64_t b = 0;
    uint64_t e = 0;
    uint64_t fc = 0;
    uint64_t fps;
    uint64_t pff = 0;
  public:
    Frame(uint64_t fps=60);
    void begin();
    void end();
    void wait();
    void print();
    int idleTimeMs();
  };
}