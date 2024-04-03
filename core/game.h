#pragma once
#include <string>
#include <memory>
#include "core/config.h"
#include "core/extdecl.h"

namespace cfeg {

  class SystemConf {
  private:
    std::string name;
    std::string initScript;
    std::string saveDir;
    bool hideConsole;
    int fpslimit;

  public:
    SystemConf() = default;
    void loadConfig(FileSystem &fs);
    void print();

    std::string getName() { return name; }
    std::string getInitScript() { return initScript; }
    std::string gameSaveDir();
    bool isHideConsole() { return hideConsole; }
    bool makeSaveDir();
    int fpsLimit() { return fpslimit; }
  };


  class Game : NoCopy {
  public:
    Game();
    virtual ~Game();
    void run();

  private:
    std::unique_ptr<Frame> sysframe;
    SystemConf conf;

    void preProcessing();
  };

}