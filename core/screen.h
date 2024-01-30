#pragma once


namespace cfeg {

  class Screen {
  private:

  public:
    Screen();
    virtual ~Screen();

    bool init();
    bool oneFrame();
  };

}