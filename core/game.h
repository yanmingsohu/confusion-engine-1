#pragma once
#include <string>
#include "core/config.h"
#include "core/fs.h"

namespace cfeg {

  class Frame;

  class Game : NoCopy {
  public:
    Game();
    virtual ~Game();

    void run();

  private:
    std::string name;
    std::string initScript;
    bool hideConsole;
    Frame* frame; 

    void loadConfig(FileSystem &fs);
    void preProcessing();
  };

}