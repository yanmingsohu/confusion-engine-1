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

#include "SDL3/SDL.h"
#include <assert.h>


namespace cfeg {

  using string = std::string;


  inline filament::math::float4 from(Vec4f v) {
    return { v.r, v.g, v.b, v.a };
  }
  inline filament::math::float3 from(Vec3f v) {
    return { v.r, v.g, v.b };
  }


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


  Screen::Screen() : run(false), title(APP_NAME) {
    event = new SDL_Event;
  }


  void Screen::setTitle(string t) {
    title = t +" - "+ APP_NAME;
  }


  bool Screen::init() {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
      Error("Error SDL2 Initialization: {}", SDL_GetError());
      return false;
    }

    sdl_win = SDL_CreateWindow(
      title.c_str(), 800, 600, SDL_WINDOW_VULKAN);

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
    view->setViewport({ 0, 0, 800, 600 });
    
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

    releaseSDL();
  }


  void Screen::releaseSDL() {
    delete event;
    if (sdl_win) {
      SDL_DestroyWindow(sdl_win);
    }
    SDL_Quit();
  }


  void Screen::oneFrame() {
    if (SDL_PollEvent(event)) {
      if (event->type == SDL_EVENT_QUIT) {
        Info("Quit event");
        run = false;
      }
    }

    if (renderer->beginFrame(swapChain)) {
      renderer->render(view);
      renderer->endFrame();
    }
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


  void MaterialFactory::loadMaterial(string filename, string resourceName, bool setDefault) {
    auto& fs = singleton::getFilesystem();
    FixBuffer buf;
    fs.readFile(filename, buf);
    loadMaterial(resourceName, buf, setDefault);
  }


  void MaterialFactory::loadMaterial(string resourceName, FixBuffer buf, bool setDefault) {
    auto& engine = singleton::getEngine();
    auto mat = filament::Material::Builder()
              .package(buf.get(), buf.size())
              .build(engine);

    Mat* handle = new Mat(buf, mat);
    materials.insert( std::pair(resourceName, handle) );

    if (setDefault) {
      defaultMat = handle;
    }
  }


  void MaterialFactory::releaseMaterial() {
    auto& engine = singleton::getEngine();
    for (auto& [k, v] : materials) {
      v->destroy(&engine);
      delete v;
    }
    materials.clear();
    defaultMat = 0;
  }


  filament::MaterialInstance* MaterialFactory::getMat(string name, 
      bool independent, bool def) {
    auto i = materials.find(name);
    Mat* handle = NULL;

    if (i == materials.end()) {
      if (defaultMat == NULL) {
        return NULL;
      }
      handle = defaultMat;
    } else {
      handle = i->second;
    }

    if (def) {
      return handle->defaultIns();
    } else {
      return handle->create(independent);
    }
  }


  int MaterialFactory::size() {
    return materials.size();
  }


  void Frame::begin() {
    b = SDL_GetPerformanceCounter();
  }


  void Frame::end() {
    e = SDL_GetPerformanceCounter();
  }


  float Frame::usedTime() {
    return ((e - b) * pffms);
  }


  double Frame::now() {
    return SDL_GetPerformanceCounter() / double(pff);
  }


  void Frame::wait() {
    auto w = waitTime();
    if (w >= 0) {
      SDL_Delay(w);
    }
  }


  float Frame::waitTime() {
    return fpsms - usedTime();
  }


  float Frame::frameTime() {
    return fpsms;
  }


  Frame::Frame(uint64_t _f) : fps(_f), fpsms(1000.0 / _f) {
    pff = SDL_GetPerformanceFrequency();
    pffms = 1/ (pff / 1000.0);
  }


  void Frame::print() {
    printf(" [ %5lld %5.2fms %5.2fms ] \r", fc++, usedTime(), waitTime());
  }
}