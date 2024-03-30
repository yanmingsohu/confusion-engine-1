#include "guio.h"
#include "imgui.h"

namespace cfeg {
  
  Gui::Gui() {
    ImGui::CreateContext();
    io = &ImGui::GetIO();

    io->ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io->ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;  
    io->DisplaySize = ImVec2(1920, 1080);
    io->DeltaTime = 1.0f / 60.0f;
  }

  Gui::~Gui() {
    io = 0;
    ImGui::DestroyContext();
  }

  bool Gui::oneFrame() {
    ImGui::NewFrame();
    // ImGui::ShowDemoWindow(nullptr);
    ImGui::Render();
    ImDrawData* dd = ImGui::GetDrawData();

    // Ogre::Renderable;
    return true;
  }


} // namespace cfeg 
