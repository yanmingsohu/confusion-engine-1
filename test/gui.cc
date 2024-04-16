#include "core/gui/guio.h"
#include "SDL3/SDL.h"
#include "core/singleton.h"
#include "imgui.h"
#include <memory>
#include "core/frame.h"
#include "core/backend.h"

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


void* getNativeWindow(SDL_Window* sdlWindow);



class Demo : public cfeg::IGuiRender {
public:
  Demo() {}

  void render(Num now) override {
    ImGui::Begin("Hello, world!");
    {
      float f = 666;
      char buf[255] = "ok";
      ImGui::Text("Hello, world %d", 123);
      if (ImGui::Button("Insert")) {
        printf("save button click\n");
      }
      ImGui::InputText("string", buf, IM_ARRAYSIZE(buf));
      ImGui::SliderFloat("float", &f, 0.0f, 1.0f);
    }
    ImGui::End();
  }
};


int main() {
  cfeg::singleton::initialization();

  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
    return 1;
  }

  int width=800;
  int height=600;

  SDL_Window * sdl_win = SDL_CreateWindow(
      "test", width, height, SDL_DRIVER_N);

  auto native_win = getNativeWindow(sdl_win);
  filament::Viewport vsize(0, 0, width*2, height*2);

  auto& engine = cfeg::singleton::getEngine();
  auto renderer = engine.createRenderer();
  auto swapChain = engine.createSwapChain(native_win, 
        filament::SwapChain::CONFIG_HAS_STENCIL_BUFFER);
  
  cfeg::Gui g;
  g.init(sdl_win);
  g.push(std::make_shared<Demo>());

  SDL_Event event;
  uint32_t frame = 0;
  cfeg::Frame f;

  for (;;) {
    if (SDL_PollEvent(&event)) {
      switch (event.type) {
      case SDL_EVENT_QUIT:
        return 0;
      }
    }

    if (renderer->beginFrame(swapChain)) {
      g.oneFrame(&event, f);
      renderer->render(g.guiView());
      renderer->endFrame();
      printf("  %d frame \r", frame++);
    }

    SDL_Delay(10);
  }

  return 0;
}