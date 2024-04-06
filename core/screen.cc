#include "filament/FilamentAPI.h"
#include "filament/Engine.h"
#include "filament/SwapChain.h"
#include "filament/Renderer.h"
#include "filament/RenderableManager.h"
#include "filament/View.h"
#include "filament/Viewport.h"
#include "filament/Scene.h"
#include "filament/VertexBuffer.h"
#include "filament/IndexBuffer.h"
#include "filament/Material.h"
#include "filament/MaterialInstance.h"
#include "filament/Camera.h"
#include "filament/Skybox.h"
#include "filament/Texture.h"
#include "utils/EntityManager.h"

#include "core/config.h"
#include "core/screen.h"
#include "core/singleton.h"
#include "core/log.h"
#include "core/fs.h"
#include "core/gui/guio.h"
#include "core/fila_helper.inc"
#include "core/bus/bus.h"
#include "core/bus/game_object.h"
#include "core/game.h"
#include "core/backend.h"
#include "core/input.h"

#include "SDL3/SDL.h"
#include "imgui.h"
#include <assert.h>


namespace cfeg {

  using string = std::string;
  

  class FrameSkip : public IGuiRender {
  private:
    int tskip = 0;
    int sskip = 0;
  public:
    FrameSkip() {}
    void render(Num now) override {
      ImGui::Begin("Skip frame");
      ImGui::Text("Total: %d", tskip);
      ImGui::Text("Continuous: %d", sskip);
      ImGui::End();
    }
    inline void add() {
      ++tskip;
      ++sskip;
    }
    inline void reset() {
      sskip = 0;
    }
  };


  bool Texture::build(Texture::Inf& inf) {
    if ((inf.width == 0) || (inf.height == 0)) return false;

    auto b = filament::Texture::Builder();
    b.width(inf.width)
      .height(inf.height)
      .depth(inf.depth)
      .levels(inf.levels)
      .sampler(static_cast<filament::Texture::Sampler>(inf.samplerType))
      .format(static_cast<filament::Texture::InternalFormat>(inf.format))
      .usage(static_cast<filament::Texture::Usage>(inf.usage));
    b.swizzle(
      static_cast<filament::Texture::Swizzle>(inf.sr), 
      static_cast<filament::Texture::Swizzle>(inf.sg), 
      static_cast<filament::Texture::Swizzle>(inf.sb), 
      static_cast<filament::Texture::Swizzle>(inf.sa));
    auto t = b.build(singleton::getEngine());
    // t->setImage()
    reset(t);
    return false;
  }


  bool Skybox::build(Skybox::Inf& inf) {
    auto b = filament::Skybox::Builder();
    b.color(from(inf.color));
    b.intensity(inf.intensity);
    if (tex.build(inf.tex)) {
      b.environment(tex.get());
    }
    reset( b.build(singleton::getEngine()) );
    return true;
  }


  static void sdl_version() {
    SDL_version ver;
    SDL_GetVersion(&ver);
    const char* videod = SDL_GetCurrentVideoDriver();
    if (!videod) {
      videod = "Unknow Video Driver";
    }
    Info("SDL v{}.{}.{}, {}", 
        ver.major, ver.minor, ver.patch, videod);
  }


  Screen::Screen() 
  : run(false)
  , title(APP_NAME)
  , event(std::make_unique<SDL_Event>())
  , gui(std::make_unique<Gui>()) 
  {
  }


  bool Screen::init(SystemConf& conf) {
    title = conf.getName() +" - "+ APP_NAME;

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
      Error("Error SDL2 Initialization: {}", SDL_GetError());
      return false;
    }

    sdl_win = SDL_CreateWindow(
      title.c_str(), width, height, SDL_DRIVER_N);

    if (sdl_win == NULL) {
      Error("Error window creation");
      return false;
    }

    sdl_version();

    auto native_win = SDL_GetProperty(
          SDL_GetWindowProperties(sdl_win), 
          SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
    if (!native_win) {
      Error("Error window HWND");
      return false;
    }

    auto& engine = singleton::getEngine();
    renderer = engine.createRenderer();
    swapChain = engine.createSwapChain(native_win, 
        filament::SwapChain::CONFIG_HAS_STENCIL_BUFFER);

    cameraEnt = utils::EntityManager::get().create();
    camera = engine.createCamera(cameraEnt);
    view = engine.createView();
    scene = engine.createScene();

    view->setCamera(camera);
    view->setScene(scene);
    view->setViewport({ 0, 0, uint32_t(width), uint32_t(height) });
    
    skipCounter = std::make_shared<FrameSkip>();
    gui->push(skipCounter);
    gui->init(sdl_win, conf.gameSaveDir());
    ginput = &(singleton::getInput());
    run = true;
    return true;
  }
  

  #undef near
  #undef far
  void Screen::setCamera(CameraInf &inf) {
    using Fov = filament::Camera::Fov;
    camera->setProjection(inf.fov, inf.aspect, inf.near, inf.far,
      (inf.useVertical ? Fov::VERTICAL : Fov::HORIZONTAL));
  }


  void Screen::updateCamera(Vec3f& eye, Vec3f& center, Vec3f& up) {
    camera->lookAt(from(eye), from(center), from(up));
  }


  Screen::~Screen() {
    scene->setSkybox(0);
    auto& engine = singleton::getEngine();
    engine.destroy(swapChain);
    engine.destroy(renderer);
    engine.destroy(view);
    engine.destroy(scene);
    engine.destroyCameraComponent(cameraEnt);
    utils::EntityManager::get().destroy(cameraEnt);
    singleton::getEngine().flushAndWait();

    releaseSDL();
  }


  void Screen::releaseSDL() {
    if (sdl_win) {
      SDL_DestroyWindow(sdl_win);
    }
    SDL_Quit();
  }


  SDL_Event* Screen::getEvent() {
    return event.get();
  }


  static inline void process_game_event(SDL_Event* e, GameInput* g) {
    switch (e->type) {
    case SDL_EVENT_KEY_DOWN:
      g->setKey(e->key.keysym.sym);
      break;

    case SDL_EVENT_KEY_UP:
      g->unsetKey(e->key.keysym.sym);
      break;
    }
  }


  void Screen::oneFrame(Frame& frame) {
    static int skip = 0;
    static int sskip = 0;

    if (SDL_PollEvent(event.get())) {
      switch (event->type) {
      case SDL_EVENT_QUIT:
        Info("Quit event");
        run = false;
        return;

      case SDL_EVENT_MOUSE_BUTTON_DOWN:
        SDL_SetWindowMouseGrab(sdl_win, SDL_TRUE);
        break;

      case SDL_EVENT_MOUSE_BUTTON_UP:
        SDL_SetWindowMouseGrab(sdl_win, SDL_FALSE);
        break;

      default:
        process_game_event(event.get(), ginput);
        break;
      }
    }

    // if (renderer->beginFrame(swapChain)) {
    //   bus::goManager()->updateAll(bus::graphManager(), frame);
    //   renderer->render(view);
    //   gui->oneFrame(event.get(), frame);
    //   renderer->render(gui->guiView());
    //   bus::doing_graph_processor(frame);
    //   renderer->endFrame();
    //   static_cast<FrameSkip*>(skipCounter.get())->reset();
    // } else {
    //   // When the gpu is busy, perform cpu tasks first
    //   bus::doing_graph_processor(frame);
    //   static_cast<FrameSkip*>(skipCounter.get())->add();
    // }

    while (!renderer->beginFrame(swapChain)) {
      static_cast<FrameSkip*>(skipCounter.get())->add();
      SDL_Delay(1);
    }

    bus::goManager()->updateAll(bus::graphManager(), frame);
    renderer->render(view);
    gui->oneFrame(event.get(), frame);
    renderer->render(gui->guiView());
    bus::doing_graph_processor(frame);
    renderer->endFrame();
    static_cast<FrameSkip*>(skipCounter.get())->reset();
  }


  void Screen::addEntity(utils::Entity e) {
    scene->addEntity(e);
  }


  filament::Scene* Screen::getScene() {
    return scene;
  }


  void Screen::setSkybox(Skybox::Inf &skyi) {
    if (skybox.build(skyi)) {
      scene->setSkybox(skybox.get());
    } else {
      Error("Cannot set sky box");
    }
  }


  class Mat {
  private:
    FixBuffer buf;
    filament::Material *mat;
    std::vector<filament::MaterialInstance*> instances;

  public:
    Mat(FixBuffer &b, filament::Material *m) : buf(b), mat(m) {}

    void destroy(filament::Engine *engine) {
      for (auto v : instances) {
        engine->destroy(v);
      }
      engine->destroy(mat);
    }

    // 无需删除返回的对象
    filament::MaterialInstance* create(bool independent=false) {
      auto p = mat->createInstance();
      if (!independent) {
        instances.push_back(p);
      }
      return p;
    }

    filament::MaterialInstance* defaultIns() {
      return mat->getDefaultInstance();
    }
  };


  MaterialFactory::~MaterialFactory() {
    releaseMaterial();
    Info("Material Factory exit");
  }


  void MaterialFactory::loadMaterial(string filename, string resourceName) {
    auto& fs = singleton::getFilesystem();
    FixBuffer buf;
    fs.readFile(filename, buf);
    loadMaterial(resourceName, buf);
  }


  void MaterialFactory::loadMaterial(string resourceName, FixBuffer buf) {
    auto& engine = singleton::getEngine();
    auto mat = filament::Material::Builder()
              .package(buf.get(), buf.size())
              .build(engine);

    Mat* handle = new Mat(buf, mat);
    materials.insert( std::pair(resourceName, handle) );
  }


  void MaterialFactory::releaseMaterial() {
    auto& engine = singleton::getEngine();
    for (auto& [k, v] : materials) {
      v->destroy(&engine);
      delete v;
    }
    materials.clear();
  }


  filament::MaterialInstance* MaterialFactory::getMat(string name, bool independent) {
    auto i = materials.find(name);
    if (i == materials.end()) {
      return 0;
    }
    Mat* handle = i->second;
    return handle->create(independent);
  }


  int MaterialFactory::size() {
    return materials.size();
  }
  
}