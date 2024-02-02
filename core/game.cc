#include "core/config.h"
#include "spdlog/spdlog.h"
#include "yaml-cpp/yaml.h"
#include "core/game.h"
#include "core/fs.h"
#include "core/screen.h"
#include "core/guio.h"

namespace cfeg {

  #define DATA_DIR      "./confusion-engine-data"
  #define ZIP_PREFIX    "./game."
  #define ZIP_COUNT     3
  #define CONFIG_FILE   "confusion-engine.yaml"

  namespace log = spdlog;
  using string = std::string;


  Game::Game() {
    log::info("Game start");
  }


  Game::~Game() {
    log::info("Game quit");
  }


  static void mount_game_data_dir(cfeg::FileSystem &fs) {
    bool mc = fs.mount(DATA_DIR);

    string dir(ZIP_PREFIX);
    for (int i=1; i<=ZIP_COUNT; ++i) {
      mc |= fs.mount(dir + std::to_string(i), mc);
    }

    if (!mc) {
      log::error("No game data files are available to start the engine");
      std::abort();
    }
  }


  void Game::run() {
    cfeg::FileSystem fs;
    mount_game_data_dir(fs);
    loadConfig(fs);

    cfeg::Screen s(&fs);
    s.setTitle(name);
    s.init();
    s.triangle(); //demo
    s.setCamera();
    s.updateCamera();

    cfeg::Frame f;

    while (s.run) {
      f.begin();
      s.oneFrame();
      f.end();
      f.print(); //demo
      f.wait();
    }
  }


  void Game::loadConfig(cfeg::FileSystem &fs) {
    string conf;
    fs.readFile(CONFIG_FILE, conf);
    auto node = YAML::Load(conf);

    name = node["name"].as<string>();
    initScript = node["initScript"].as<string>();
    log::info("... {} {}", name, initScript);
  }
}