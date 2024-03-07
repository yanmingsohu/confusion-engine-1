#include "core/config.h"
#include "core/bus/bus.h"
#include "core/screen.h"
#include "core/fs.h"
#include "core/singleton.h"
#include "spdlog/spdlog.h"
#include "SDL3/SDL.h"

class Foo {
public:
  int a = 0;
  Foo() {}
  // 因为缺少这两个实现所以 std::forward 编译错误
  Foo(Foo& f) : a(f.a) {} 
  Foo(Foo&& f) : a(f.a) {}
};

void fail() {
  Foo a;
  Foo d(a);
  Foo x = std::forward<Foo>(a);
  Foo c(std::move(a));
  Foo y(std::forward<Foo>(a));
}

void t1(int count) {
  std::string f1 = "script/game.da";
  std::string f2 = "script/check.da";
  for (int i=0; i<count; ++i) {
    cfeg::bus::load_script(f1);
    cfeg::bus::load_script(f2);
  }
}

int main() {
  spdlog::set_level(spdlog::level::debug);
  SPDLOG_DEBUG("start");

  cfeg::singleton::initialization();
  auto& fs = cfeg::singleton::getFilesystem();
  fs.mount("../Game1/confusion-engine-data");
  {
    // cfeg::Screen screen;
    cfeg::bus::initialization();
    t1(1);
    SPDLOG_DEBUG("wait...");
    SDL_Delay(1e3);
    cfeg::bus::destruction();
  }
  cfeg::singleton::destruction();

  SPDLOG_DEBUG("exit.");
  return 0;
}