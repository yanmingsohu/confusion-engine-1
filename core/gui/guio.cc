#include "backends/imgui_impl_sdl3.h"
#include "imgui.h"
#include "SDL3/SDL.h"
#include "core/log.h"
#include "core/gui/guio.h"
#include "core/singleton.h"

namespace cfeg {
  
  // see: filament/libs/filagui/src/ImGuiHelper.cpp
  Gui::Gui() {
  }

  void Gui::init(filament::View* view, SDL_Window* window) {
    IMGUI_CHECKVERSION();
    ImGuiContext* ctx = ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    // ImFont* font = io.Fonts->AddFontDefault();
    io.Fonts->Build();

    // ImGui::PushFont(font);
    ImGui::StyleColorsDark();

    success = ImGui_ImplSDL3_InitForSDLRenderer(window, nullptr);
    if (!success) {
      Error("Init ImGui ImGui_ImplSDL3_InitForSDLRenderer fail");
      abort();
    }
  }

  Gui::~Gui() {
    if (success) {
      ImGui_ImplSDL3_Shutdown();
      ImGui::DestroyContext();
      success = false;
    }
  }

  bool Gui::oneFrame(SDL_Event* event) {
    return false;
    ImGui_ImplSDL3_ProcessEvent(event);
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    demo();
    ImGui::Render();
    renderDrawData(ImGui::GetDrawData());
    return true;
  }


  void Gui::demo() {
    ImGui::Begin("Hello, world!");
      float f = 666;
      char buf[255] = "ok";
      ImGui::Text("Hello, world %d", 123);
      if (ImGui::Button("Save")) Info("save button click");
      ImGui::InputText("string", buf, IM_ARRAYSIZE(buf));
      ImGui::SliderFloat("float", &f, 0.0f, 1.0f);
    ImGui::End();
  }


  void Gui::renderDrawData(ImDrawData* commands) {
    // Info("ImGui CmdListsCount {}", commands->CmdListsCount);
  }


} // namespace cfeg 
