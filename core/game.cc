#include "core/config.h"
#include "core/game.h"
#include "core/fs.h"
#include "core/screen.h"
#include "core/guio.h"
#include "core/script.h"
#include "core/bus.h"
#include "core/resource.h"
#include "core/singleton.h"
#include "core/helper.h"
#include "core/primitive.h"
#include "core/log.h"

#include "yaml-cpp/yaml.h"
#include "SDL3/SDL.h"
#include "assimp/scene.h"
#include "filament/Scene.h"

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
  }


  Game::~Game() {
    Info("Game quit");
  }


  static void _hideConsole() {
  #ifdef _WIN32
    HWND hwnd = GetConsoleWindow();
    ShowWindow(hwnd, 0);
  #endif
  }


  static void mount_game_data_dir(cfeg::FileSystem &fs) {
    bool mc = fs.mount(DATA_DIR);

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
    cfeg::FileSystem& fs = cfeg::singleton::getFilesystem();
    mount_game_data_dir(fs);
    loadConfig(fs);
    preProcessing();

    cfeg::Screen& screen = cfeg::singleton::getScreen();
    screen.setTitle(name);
    screen.init();
    // screen.triangle(); //demo
    screen.setCamera();
    screen.updateCamera();

    // cfeg::MaterialFactory &mf = cfeg::singleton::getMaterialFactory();
    cfeg::Frame frame;

    cfeg::initScriptEngine();
    cfeg::bus::initialization();
    cfeg::bus::load_script(initScript);

    //DEMO
    // mf.loadMaterial("material/bakedColor.filamat", "DefaultMaterial", true);
    // std::string modelpath = "object/camera.obj";
    // auto as = fs.load3dres(modelpath);
    // if (!as) {
    //   Error("load 3d res fail");
    //   return;
    // }
    // auto model1 = build_3d_model(as, modelpath);
    // auto r = model1->buildRenderable();
    // screen.getScene()->addEntity(r);

    while (screen.run) {
      frame.begin();
      screen.oneFrame();
      frame.end();
      frame.print(); //demo
      
      bus::doing_graph_processor(frame.frameTime() - frame.usedTime());
      frame.end();
      frame.wait();
    }

    cfeg::bus::destruction();
  }


  void Game::loadConfig(cfeg::FileSystem &fs) {
    FixBuffer conf;
    fs.readFile(CONFIG_FILE, conf);
    Info("{}", conf.string());
    auto node = YAML::Load(conf.string());

    name = node["name"].as<string>();
    initScript = node["initScript"].as<string>();
    hideConsole = node["hideConsole"].as<bool>();
    set_log_level(node["logLevel"].as<spdlog::level::level_enum>());
  }


  void Game::preProcessing() {
    Info("Game: {}, Boot: {}, Hide: {}", name, initScript, hideConsole);
    if (hideConsole) {
      _hideConsole();
    }
  }
}