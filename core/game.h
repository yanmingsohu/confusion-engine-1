#pragma once
#include <string>
#include "core/fs.h"

namespace cfeg {

  class Game {
  public:
    Game();
    virtual ~Game();

    void run();

  private:
    std::string name;
    std::string initScript;
    bool hideConsole;

    void loadConfig(FileSystem &fs);
    void preProcessing();
  };

}