#include "core/screen.h";
#include "spdlog/spdlog.h"
#include "core/fs.h"


static void basic() {
  cfeg::FileSystem fs;
  fs.mount("filament/samples/generated/");

  cfeg::Screen s(&fs);
  s.init();
  s.triangle();
  s.setCamera();
  s.updateCamera();

  cfeg::Frame f;

  while (s.run) {
    f.begin();
    s.oneFrame();
    f.end();
    f.print();
    f.wait();
  }
}

int main() {
  spdlog::info("start.");
  basic();
  spdlog::info("\n\n  bye.\n");
  return 0;
}