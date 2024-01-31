#include "filament/FilamentAPI.h"
#include "filament/Engine.h"
#include "filament/SwapChain.h"
#include "filament/Renderer.h"
#include "filament/RenderableManager.h"
#include "filament/View.h"
#include "filament/Scene.h"
#include "filament/VertexBuffer.h"
#include "filament/IndexBuffer.h"
#include "filament/Material.h"
#include <filament/Camera.h>
#include "utils/EntityManager.h"

#include "spdlog/spdlog.h"
#include "SDL3/SDL.h"
#include "core/fs.h"
#include <cmath>
#include <assert.h>
#include <csignal>
#include <memory.h>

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


static int filamentDemo() {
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
    SDL_GetWindowProperties(window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
  if (!native_win) {
    spdlog::error("Error window HWND");
    return 4;
  }

  Engine* engine = Engine::create(Engine::Backend::VULKAN, 0, 0);
  Renderer* renderer = engine->createRenderer();
  SwapChain* swapChain = engine->createSwapChain(native_win);

  Camera* camera = engine->createCamera(EntityManager::get().create());
  View* view = engine->createView();
  Scene* scene = engine->createScene();

  view->setCamera(camera);
  view->setScene(scene);

  math::float3 kCameraCenter = {0.0f, 0.0f, 0.0f};
  math::float3 kCameraUp = {0.0f, 1.0f, 0.0f};
  float kCameraDist = 3.0f;
  camera->setProjection(60, 800 / 600, 0.1, 50);
  camera->lookAt({0.0f, 0.0f, kCameraDist}, kCameraCenter, kCameraUp);

  cfeg::FileSystem fs;
  fs.mount("filament/filament/generated/material");
  void *mdata = 0;
  PHYSFS_sint64 msize = 0;
  if (!fs.readFile("bloomDownsample.filamat", (char**)&mdata, msize)) {
    return 5;
  }

  Material* material = Material::Builder()
          .package(mdata, msize)
          .build(*engine);
  VertexBuffer *vertexBuffer = VertexBuffer::Builder()
                .vertexCount(3)
                .bufferCount(1)
                .attribute(VertexAttribute::POSITION, 0, VertexBuffer::AttributeType::FLOAT2, 0, 12)
                .attribute(VertexAttribute::COLOR, 0, VertexBuffer::AttributeType::UBYTE4, 8, 12)
                .normalized(VertexAttribute::COLOR)
                .build(*engine);
  IndexBuffer *indexBuffer =  IndexBuffer::Builder()
                .indexCount(3)
                .bufferType(IndexBuffer::IndexType::USHORT)
                .build(*engine);

  assert(material != 0);
  assert(vertexBuffer != 0);
  assert(indexBuffer != 0);

  vertexBuffer->setBufferAt(*engine, 0,
      VertexBuffer::BufferDescriptor(TRIANGLE_VERTICES, 36, nullptr));
  indexBuffer->setBuffer(*engine,
      IndexBuffer::BufferDescriptor(TRIANGLE_INDICES, 6, nullptr));

  Entity renderable = EntityManager::get().create();
  if (renderable.isNull()) {
    spdlog::error("Null Entity");
    return 6;
  }

  // build a quad
  auto pt = RenderableManager::PrimitiveType::TRIANGLES;
  RenderableManager::Builder(1)
          .boundingBox({{ -1, -1, -1 }, { 1, 1, 1 }})
          .material(0, material->getDefaultInstance())
          .geometry(0, pt, vertexBuffer, indexBuffer, 0, 3)
          .culling(false)
          .build(*engine, renderable);
  scene->addEntity(renderable);

  SDL_Event e;
  for (;;) {
    if (SDL_WaitEvent(&e)) {
      if (e.type == SDL_EVENT_QUIT) {
        spdlog::info("Quit event");
        break;
      }
    }

    if (renderer->beginFrame(swapChain)) {
        // for each View
        renderer->render(view);
        renderer->endFrame();
    } else {
      spdlog::warn("begin frame fail");
    }
  }

  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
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
    r = filamentDemo();
  } catch(std::exception &e) {
    spdlog::error("Exception {}", e.what());
  }
  spdlog::info("\n\n  bye.\n");
  return r;
}