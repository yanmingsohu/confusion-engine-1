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
#include "filamentapp/Cube.h"
#include <filament/Skybox.h>
#include <filament/Camera.h>
#include "utils/EntityManager.h"
#include "filament/LightManager.h"
#include "filament/IndirectLight.h"
#include <filament-iblprefilter/IBLPrefilterContext.h>

#include "spdlog/spdlog.h"
#include "SDL3/SDL.h"
#include "core/fs.h"
#include <cmath>
#include <assert.h>
#include <csignal>
#include <memory.h>

#include "_build/filament/samples/generated/resources/resources.h"
#include "_build/filament/libs/filamentapp/generated/resources/filamentapp.h"

using namespace filament;
using namespace utils;

#define M_PI     3.14159265358979323846

struct Vertex {
    filament::math::float2 position;
    uint32_t color;
};

static const Vertex TRIANGLE_VERTICES[3] = {
    {{1, 0}, 0xffff0000u},
    {{std::cos(M_PI * 2 / 3), std::sin(M_PI * 2 / 3)}, 0xff00ff00u},
    {{std::cos(M_PI * 4 / 3), std::sin(M_PI * 4 / 3)}, 0xff0000ffu},
};

static constexpr uint16_t TRIANGLE_INDICES[3] = { 0, 1, 2 };

struct App {
    // Config config;
    VertexBuffer* vb;
    IndexBuffer* ib;
    Material* mat;
    Camera* cam;
    Entity camera;
    Skybox* skybox;
    Entity renderable;
};


static void sdl_version() {
  SDL_version ver;
  SDL_GetVersion(&ver);
  const char* videod = SDL_GetCurrentVideoDriver();
  if (!videod) {
    videod = "Unknow Video Driver";
  }
  spdlog::info("SDL v{}.{}.{}, {}", 
    ver.major, ver.minor, ver.patch, videod);
}


static int filamentDemo(void *native_win) {
  App app;
  // app.config.title = "hellotriangle";
  // app.config.featureLevel = backend::FeatureLevel::FEATURE_LEVEL_0;

  Engine* engine = Engine::create(Engine::Backend::VULKAN, 0, 0);
  SwapChain* swapChain = engine->createSwapChain(native_win,
      filament::SwapChain::CONFIG_HAS_STENCIL_BUFFER);
  Renderer* renderer = engine->createRenderer();

  // Camera* camera = engine->createCamera(EntityManager::get().create());
  View* view = engine->createView();
  Scene* scene = engine->createScene();
  // app.cam = camera;

  // view->setCamera(camera);
  view->setScene(scene);
  view->setViewport({ 0, 0, uint32_t(800), uint32_t(600) });

  {
    app.skybox = Skybox::Builder().color({0.1, 0.125, 0.25, 1.0}).build(*engine);
    scene->setSkybox(app.skybox);
    // view->setPostProcessingEnabled(false);
    static_assert(sizeof(Vertex) == 12, "Strange vertex size.");
    app.vb = VertexBuffer::Builder()
            .vertexCount(3)
            .bufferCount(1)
            .attribute(VertexAttribute::POSITION, 0, VertexBuffer::AttributeType::FLOAT2, 0, 12)
            .attribute(VertexAttribute::COLOR, 0, VertexBuffer::AttributeType::UBYTE4, 8, 12)
            .normalized(VertexAttribute::COLOR)
            .build(*engine);
    app.vb->setBufferAt(*engine, 0,
            VertexBuffer::BufferDescriptor(TRIANGLE_VERTICES, 36, nullptr));
    app.ib = IndexBuffer::Builder()
            .indexCount(3)
            .bufferType(IndexBuffer::IndexType::USHORT)
            .build(*engine);
    app.ib->setBuffer(*engine,
            IndexBuffer::BufferDescriptor(TRIANGLE_INDICES, 6, nullptr));
    app.mat = Material::Builder()
            .package(RESOURCES_BAKEDCOLOR_DATA, RESOURCES_BAKEDCOLOR_SIZE)
            .build(*engine);
    app.renderable = EntityManager::get().create();
    RenderableManager::Builder(1)
            .boundingBox({{ -1, -1, -1 }, { 1, 1, 1 }})
            .material(0, app.mat->getDefaultInstance())
            .geometry(0, RenderableManager::PrimitiveType::TRIANGLES, app.vb, app.ib, 0, 3)
            .culling(false)
            .receiveShadows(false)
            .castShadows(false)
            .build(*engine, app.renderable);
    scene->addEntity(app.renderable);
    app.camera = utils::EntityManager::get().create();
    app.cam = engine->createCamera(app.camera);
    view->setCamera(app.cam);
  }
  
  app.cam->setExposure(16.0f, 1 / 125.0f, 100.0f);

  // {
  //   auto mTransparentMaterial = Material::Builder()
  //             .package(FILAMENTAPP_TRANSPARENTCOLOR_DATA, FILAMENTAPP_TRANSPARENTCOLOR_SIZE)
  //             .build(*engine);
  //   std::unique_ptr<Cube> cameraCube(new Cube(*engine, mTransparentMaterial, {1,0,0}));
  //   // we can't cull the light-frustum because it's not applied a rigid transform
  //   // and currently, filament assumes that for culling
  //   std::unique_ptr<Cube> lightmapCube(new Cube(*engine, mTransparentMaterial, {0,1,0}, false));
  //   view->setVisibleLayers(0x4, 0x4);
  //   cameraCube->mapFrustum(*engine, app.cam);
  //   const Camera* lightmapCamera = view->getDirectionalLightCamera();
  //   lightmapCube->mapFrustum(*engine, lightmapCamera);

  //   utils::Entity lightEntity = utils::EntityManager::get().create();
  //   auto lightResult = LightManager::Builder(LightManager::Type::SUN)
  //       .color(Color::toLinear<ColorConversion::ACCURATE>(sRGBColor(0.98f, 0.92f, 0.89f)))
  //       .intensity(110000)
  //       .direction({ 0.7, -1, -0.8 })
  //       .sunAngularRadius(1.9f)
  //       .castShadows(true)
  //       .build(*engine, lightEntity);
  //   if (lightResult == filament::LightManager::Builder::Result::Error) {
  //       spdlog::error("sun light build fail");
  //   }
  //   scene->addEntity(lightEntity);

  //   auto defl = scene->getIndirectLight();
  //   if (!defl) {
  //     spdlog::info("NULL IndirectLight");
  //   }

  //   auto mIndirectLight = IndirectLight::Builder()
  //           .intensity(30000.0f)
  //           .build(*engine);
  //   scene->setIndirectLight(mIndirectLight);
  // }

  SDL_Event e;
  unsigned int frame = 0;
  const Uint64 pff = SDL_GetPerformanceFrequency();
  const double FPS = 60;
  bool rd;

  for (;;) {
    Uint64 now1 = (double) SDL_GetPerformanceCounter();

    if (SDL_PollEvent(&e)) {
      if (e.type == SDL_EVENT_QUIT) {
        spdlog::info("Quit event");
        break;
      }
    }

    if (rd = renderer->beginFrame(swapChain)) {
        // for each View
        renderer->render(view);
        renderer->endFrame();
    } else {
      // spdlog::warn("begin frame fail");
    }

    Uint64 now2 = (double) SDL_GetPerformanceCounter();
    SDL_Delay(1000 / FPS - ((now2 - now1) / pff / 1000));
    printf("\r[ %d %d %d ] ", frame++, now2-now1, rd);
  }
  return 0;
}


static int sdl() {
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
    spdlog::error("Error SDL2 Initialization: {}", SDL_GetError());
    return 1;
  }

  SDL_Window* window = SDL_CreateWindow(
    "First program", 800, 600, SDL_WINDOW_VULKAN);

  if (window == NULL) {
    spdlog::error("Error window creation");
    return 3;
  }

  sdl_version();

  auto native_win = SDL_GetProperty(
      SDL_GetWindowProperties(window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, 0);
  if (!native_win) {
    spdlog::error("Error window HWND");
    return 4;
  }

  int r = filamentDemo(native_win);

  SDL_DestroyWindow(window);
  SDL_Quit();
  return r;
}


void signal_handler(int signal) 
{
  if (signal == SIGABRT)
    spdlog::error("SIGABRT received");
  else
    spdlog::error("Unexpected signal {} received", signal);
    
  std::_Exit(EXIT_FAILURE);
}


// https://github.com/google/filament/issues/6301
int main() {
  int r = 0;
  // auto previous_handler = std::signal(SIGABRT, signal_handler);
  try {
    r = sdl();
  } catch(std::exception &e) {
    spdlog::error("Exception {}", e.what());
  }
  spdlog::info("\n\n  bye.\n");
  return r;
}