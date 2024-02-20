#include "core/config.h"
#include "core/bus.h"
#include "core/screen.h"
#include "core/fs.h"
#include "core/singleton.h"
#include "spdlog/spdlog.h"
#include "SDL3/SDL.h"

void t1() {
  std::string f = "script/game.da";
  cfeg::bus::load_script(f);
}

int main() {
  spdlog::set_level(spdlog::level::debug);
  SPDLOG_DEBUG("start");

  cfeg::singleton::initialization();
  auto& fs = cfeg::singleton::getFilesystem();
  fs.mount("../Game1/confusion-engine-data");
  {
    // cfeg::Screen screen;
    cfeg::bus::initialization(0);
    t1();
    SDL_Delay(3000);
    cfeg::bus::destruction();
  }
  cfeg::singleton::destruction();

  SPDLOG_DEBUG("exit.");
  return 0;
}