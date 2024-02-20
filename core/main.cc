#include "core/game.h"
#include "core/config.h"
#include "core/welcome.h"
#include "core/singleton.h"
#include "spdlog/spdlog.h"
#include <exception> 
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include "windows.h"
#endif


static void printcolor(int hex, char* text) {
#ifdef _WIN32
  auto h = GetStdHandle(STD_OUTPUT_HANDLE);
  SetConsoleTextAttribute(h, hex);
  printf("%s\n", text);
  SetConsoleTextAttribute(h, 0x0F);
#else
  static const char *color[] = {
    "\u001b[31m  ",
    "\u001b[31m  ",
    "\x1B[32m    ",
    "\x1B[33m    ",
    "\x1B[34m    ",
    "\x1B[35m    ",
    "\x1B[36m    ",
    "\x1B[37m    ",
  };
  printf("%s\r %s \033[0m\n", color[hex % 7], text);
#endif
}


static void printWelcome() {
  char wel[] = WELCOME_C;
  char* st = wel;
  char* ed;

  for (int i=0; ;++i) {
    ed = strchr(st, '\n');
    if (!ed) break;
    *ed = 0;
    
    if ((i > 1) && (i < 9)) {
      printcolor(i, st);
    } else if (i == 10) {
      printf("%s v%d.%d\n", st, 
          CONFUSION_ENGINE_VER_MAJ, CONFUSION_ENGINE_VER_MIN);
    } else {
      printf("%s\n", st);
    }
    st = ed+1;
  }
}


int main() {
  printWelcome();

#ifdef _WIN32
  SetConsoleOutputCP(CP_UTF8);
#endif
#ifndef NDEBUG
  spdlog::set_level(spdlog::level::debug);
#endif
  cfeg::singleton::initialization();

  try {
    cfeg::Game game;
    game.run();
  } catch(std::exception &e) {
    printf("Error: %s \n", e.what());
  }

  cfeg::singleton::destruction();
  printf("\n\tbye.\n");
  return 0;
}