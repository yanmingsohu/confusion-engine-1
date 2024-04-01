#pragma once

class ImGuiIO;
struct ImDrawData;
struct SDL_Window;
union SDL_Event;


namespace cfeg {

  class Gui {
  private:
    bool success;
  public:
    Gui();
    void init(SDL_Window*, void* nativeWin);
    virtual ~Gui();
    bool oneFrame(SDL_Event* event);
    void renderDrawData(ImDrawData*);
    void demo();
  };
  
} // namespace cfeg
