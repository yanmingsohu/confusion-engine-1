#pragma once
#include <memory>
#include "core/extdecl.h"


namespace cfeg {

  class Gui {
  private:
    bool success;
  public:
    Gui();
    void init(filament::View*, SDL_Window*);
    virtual ~Gui();
    bool oneFrame(SDL_Event* event);
    void renderDrawData(ImDrawData*);
    void demo();
  };
  
} // namespace cfeg
