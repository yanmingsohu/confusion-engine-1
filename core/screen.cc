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


  filament::math::float4 from(Vec4f v) {
    return { v.r, v.g, v.b, v.a };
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


  //TODO: add arguments
  void Screen::setCamera() {
    camera->setProjection(60, 800 / 600, 0.1, 50);
  }


  //TODO: add arguments
  void Screen::updateCamera() {
    filament::math::float3 kCameraCenter = {0.0f, 0.0f, 0.0f};
    filament::math::float3 kCameraUp = {0.0f, 1.0f, 0.0f};
    float kCameraDist = 3.0f;
    camera->lookAt({0.0f, 0.0f, kCameraDist}, kCameraCenter, kCameraUp);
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


  //TODO: remove
  void Screen::triangle() {
    const double M_PI = 3.14159265358979323846;
    struct Vertex {
        filament::math::float2 position;
        uint32_t color;
    };
    auto& engine = singleton::getEngine();

    using VA = filament::VertexAttribute;
    using VAT = filament::VertexBuffer::AttributeType;
    auto vb = filament::VertexBuffer::Builder()
            .vertexCount(3)
            .bufferCount(1)
            .attribute(VA::POSITION, 0, VAT::FLOAT2, 0, 12)
            .attribute(VA::COLOR, 0, VAT::UBYTE4, 8, 12)
            .normalized(VA::COLOR)
            .build(engine);      
    static const Vertex TRIANGLE_VERTICES[3] = {
        {{1, 0.5}, 0xffff0000u},
        {{std::cos(M_PI * 2 / 3), std::sin(M_PI * 2 / 3)}, 0xff00ff00u},
        {{std::cos(M_PI * 4 / 3), std::sin(M_PI * 4 / 3)}, 0xff0000ffu},
    };
    vb->setBufferAt(engine, 0,
        filament::VertexBuffer::BufferDescriptor(TRIANGLE_VERTICES, 36, nullptr));

    auto ib = filament::IndexBuffer::Builder()
            .indexCount(3)
            .bufferType(filament::IndexBuffer::IndexType::USHORT)
            .build(engine);
    static constexpr uint16_t TRIANGLE_INDICES[3] = { 0, 1, 2 };
    ib->setBuffer(engine,
        filament::IndexBuffer::BufferDescriptor(TRIANGLE_INDICES, 6, nullptr));

    auto& fs = singleton::getFilesystem();
    FixBuffer buf;
    fs.readFile("material/bakedColor.filamat", buf);
    auto mat = filament::Material::Builder()
            .package(buf.get(), buf.size())
            .build(engine);

    auto renderable = utils::EntityManager::get().create();
    filament::RenderableManager::Builder(1)
            .boundingBox({{ -1, -1, -1 }, { 1, 1, 1 }})
            .material(0, mat->getDefaultInstance())
            .geometry(0, filament::RenderableManager::PrimitiveType::TRIANGLES, vb, ib, 0, 3)
            .culling(false)
            .receiveShadows(false)
            .castShadows(false)
            .build(engine, renderable);
    scene->addEntity(renderable);

    auto skybox = filament::Skybox::Builder().color({0.1, 0.125, 0.25, 1.0}).build(engine);
    scene->setSkybox(skybox);
    // view->setPostProcessingEnabled(false);
    // camera->setExposure(16.0f, 1 / 125.0f, 100.0f);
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