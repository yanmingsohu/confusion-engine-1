#include "filament/FilamentAPI.h"
#include "filament/Engine.h"
#include "filament/SwapChain.h"
#include "filament/Renderer.h"
#include "filament/RenderableManager.h"
#include "filament/View.h"
#include "filament/Scene.h"
#include "utils/EntityManager.h"

using namespace filament;
using namespace utils;

int main() {
  void *nativeWindow = 0;
  Engine* engine = Engine::create();
  SwapChain* swapChain = engine->createSwapChain(nativeWindow);
  Renderer* renderer = engine->createRenderer();

  Camera* camera = engine->createCamera(EntityManager::get().create());
  View* view = engine->createView();
  Scene* scene = engine->createScene();

  view->setCamera(camera);
  view->setScene(scene);

  MaterialInstance *materialInstance = 0;
  VertexBuffer *vertexBuffer = 0;
  IndexBuffer *indexBuffer = 0;
  BufferInterfaceBlock a;
  DictionaryReader b;

  Entity renderable = EntityManager::get().create();
  // build a quad
  RenderableManager::Builder(1)
          .boundingBox({{ -1, -1, -1 }, { 1, 1, 1 }})
          .material(0, materialInstance)
          .geometry(0, RenderableManager::PrimitiveType::TRIANGLES, vertexBuffer, indexBuffer, 0, 6)
          .culling(false)
          .build(*engine, renderable);
  scene->addEntity(renderable);

  for (;;) {
    if (renderer->beginFrame(swapChain)) {
        // for each View
        renderer->render(view);
        renderer->endFrame();
    }
  }
  return 0;
}