#include "core/config.h"
#include "core/game.h"
#include "core/fs.h"
#include "core/screen.h"
#include "core/gui/guio.h"
#include "core/script/script.h"
#include "core/bus/bus.h"
#include "core/resource.h"
#include "core/singleton.h"
#include "core/helper.h"
#include "core/primitive/primitive.h"
#include "core/log.h"
#include "core/frame.h"

#include "yaml-cpp/yaml.h"
#include "SDL3/SDL.h"
#include "assimp/scene.h"
#include "filament/Scene.h"
#include "physfs.h"
#include "btBulletCollisionCommon.h" 
#include <filesystem>

#ifdef _WIN32
#include "windows.h"
#endif

namespace cfeg {

  #define DATA_DIR      "./confusion-engine-data"
  #define ZIP_PREFIX    "./game."
  #define ZIP_COUNT     3
  #define CONFIG_FILE   "confusion-engine.yaml"
  #define INIT_FUNC     "init"

  using string = std::string;


  Game::Game() {
    Info("Game start");
    sysframe = std::make_unique<Frame>();
    sysframe->begin();
    cfeg::singleton::initialization();
    cfeg::bus::initialization();
    Debug("Initialization used {}ms", sysframe->usedTime());
  }


  Game::~Game() {
    Info("Game closing...");
    cfeg::bus::destruction();
    cfeg::singleton::destruction();
    sysframe->end();
    Debug("Destruction used {}ms", sysframe->usedTime());
  }


  static void _hideConsole() {
    #ifdef _WIN32
      HWND hwnd = GetConsoleWindow();
      ShowWindow(hwnd, 0);
    #endif
  }


  struct GameState {
    bool realDirIsMounted = false;
  };


  static void mount_game_data_dir(cfeg::FileSystem &fs, GameState& s) {
    bool mc = fs.mount(DATA_DIR);
    if (mc) {
      s.realDirIsMounted = true;
    }

    string dir(ZIP_PREFIX);
    for (int i=1; i<=ZIP_COUNT; ++i) {
      mc |= fs.mount(dir + std::to_string(i), mc);
    }

    if (!mc) {
      Error("Abort: No game data files are available to run the engine");
      std::abort();
    }
  }
  

  void Game::run() {
    GameState gs;
    cfeg::FileSystem& fs = cfeg::singleton::getFilesystem();
    mount_game_data_dir(fs, gs);
    conf.loadConfig(fs);
    preProcessing(gs);

    cfeg::Screen& screen = cfeg::singleton::getScreen();
    screen.init(conf);

    std::string initscript = conf.getInitScript();
    cfeg::initScriptEngine();
    cfeg::bus::load_script(initscript);

    sysframe->end();
    Info("Initialization used {}ms", sysframe->usedTime());

    Frame fps(conf.fpsLimit());
    FrameSync& sync = cfeg::singleton::globalSync();
    while (screen.run) {
      fps.begin();
      screen.oneFrame(fps);
      fps.end();
      fps.wait();
      sync.nextFrame();
    }

    singleton::getEngine().flushAndWait();
    sysframe->begin();
    sync.quit();
  }


  void Game::preProcessing(GameState& gs) {
    conf.print();
    if (!conf.makeSaveDir()) {
      Warn("Cannot create game save `{}`", conf.gameSaveDir());
    }
    if (conf.isWritablefs() && gs.realDirIsMounted) {
      cfeg::FileSystem& fs = cfeg::singleton::getFilesystem();
      if (!fs.setWriteDir(DATA_DIR)) {
        Warn("Cannot set Writable dir");
      }
    }
    if (conf.isHideConsole()) {
      _hideConsole();
    }
  }


  void SystemConf::loadConfig(cfeg::FileSystem &fs) {
    FixBuffer conf;
    fs.readFile(CONFIG_FILE, conf);
    Info("{}", conf.string());
    auto node = YAML::Load(conf.string());

    name = node["name"].as<string>("Unknow");
    initScript = node["initScript"].as<string>("script/game.as");
    hideConsole = node["hideConsole"].as<bool>(false);
    fpslimit = node["fpslimit"].as<int>(60);
    writablefs = node["writablefs"].as<bool>(false);
    set_log_level(node["logLevel"].as<spdlog::level::level_enum>());
  }


  void SystemConf::print() {
    Info("Game: {}", name);
    Info("Boot: {}", initScript);
    Info("Hide console: {}", hideConsole);
    Info("Save dir: {}", gameSaveDir());
  }


  std::string SystemConf::gameSaveDir() {
    if (saveDir.empty()) {
      const char* sep = PHYSFS_getDirSeparator();
      std::string path(PHYSFS_getUserDir());
      if (path.back() != *sep) {
        path += sep;
      }
      path += "confusion-engine-game";
      path += sep;
      path += name;
      path += sep;
      saveDir = path;
    }
    return saveDir;
  }


  bool SystemConf::makeSaveDir() {
    if (std::filesystem::exists(gameSaveDir())) return true;
    return std::filesystem::create_directories(gameSaveDir());
  }
}