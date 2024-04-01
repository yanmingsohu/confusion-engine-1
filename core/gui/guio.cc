#include "guio.h"
#include "backends/imgui_impl_sdl3.h"
// #include "backends/imgui_impl_win32.h"
// #include "filagui/ImGuiHelper.h"
#include "imgui.h"
#include "core/log.h"

namespace cfeg {
  
  Gui::Gui() {
  }

  void Gui::init(SDL_Window* window, void* nativeWin) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    // ImFont* font = io.Fonts->AddFontDefault();
    io.Fonts->Build();
    // io.Fonts->GetTexDataAsRGBA32();
    // ImGui::PushFont(font);
    ImGui::StyleColorsDark();

    // ImGui_ImplWin32_Init(nativeWin);
    success = ImGui_ImplSDL3_InitForVulkan(window);
    if (!success) {
      Error("Init ImGui fail");
    }
  }

  Gui::~Gui() {
    if (success) {
      ImGui_ImplSDL3_Shutdown();
      // ImGui_ImplWin32_Shutdown();
      ImGui::DestroyContext();
      success = false;
    }
  }

  bool Gui::oneFrame(SDL_Event* event) {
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
