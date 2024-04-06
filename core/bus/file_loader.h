#pragma once
#include "core/bus/bus.h"
#include "core/bus/queue.h"
#include "core/fs.h"
#include <thread>

namespace cfeg::bus {

  class FileLoaderManager : NoCopy {
  public:
    struct Req {
      using Callback = std::function<void(std::string&, FixBuffer)>;

      std::string filename;
      Callback callback;

      Req() = default;
      Req(std::string& f, Callback c) : filename(trim(f)), callback(c) {}

      static std::string trim(std::string&i);
    };

    using Queue = cfeg::bus::Queue<Req>;

  private:
    std::thread t;
    Queue q;

  public:
    FileLoaderManager();
    ~FileLoaderManager();
    void run();
    void push(Req &&f);
  };
  
}