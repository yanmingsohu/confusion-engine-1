#pragma once

class ImGuiIO;


namespace cfeg {

  class Gui {
  private:
    ImGuiIO *io;
  public:
    Gui();
    virtual ~Gui();
    bool oneFrame();
  };
  
} // namespace cfeg
