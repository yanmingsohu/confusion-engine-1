#include "core/bus/bus.h"
#include "core/scriptscript/.h"
#include "core/singleton.h"
#include "core/log.h"

namespace cfeg::bus {

  void test_bus_action_ref_mem();
  
  // 这段代码在测试时复制到 bus.cc 中
  void test_bus_action_ref_mem() {
    class Flat : public ScriptWorkThread::Action {
    public:
      Flat() {
        Info("New Flat {}", (void*)this);
      } 
      Flat(Flat* f) : ScriptWorkThread::Action(f) {
        Info("New Flat {}", (void*)this);
      }
      virtual bool init() {
        return sfn.$init();
      }
      virtual bool loop(double sec) {
        return sfn.$loop(sec);
      }
      virtual Action* copy() {
        return new Flat(this);
      }
      ~Flat() {
        Info("delete Flat {}", (void*)this);
      }
    };

    auto &fs = singleton::getFilesystem();
    fs.mount("./Game1/confusion-engine-data");

    FixBuffer buf;
    std::string fn("script/testEveryThread.as");
    fs.readFile(fn, buf);
    
    asIScriptContext* ctx = singleton::getScriptEngine().CreateContext();
    ScriptWorkThread::Req r1(fn, buf, true, new Flat());
    Info("compile {}", r1.compile());

    Info("------ check r1");
    r1.check();

    ScriptWorkThread::Req r2 = r1.copy();
    Info("------ check r2");
    r2.check();

    Info("------ cehck r1");
    r1.check();

    // ScriptWorkThread::WorkPtr w = r1.moveWork();
    // w->bind(ctx);
    // Info("init {}", w->init());

    // for (int i=0; i<10; ++i) {
    //   auto b = w->loop(i);
    //   if (!b) {
    //     Info("loop {}", b);
    //   }
    // }
  }

}

int main() {
  try {
    cfeg::singleton::initialization();
    cfeg::initScriptEngine();
    cfeg::bus::initialization();
    cfeg::bus::test_bus_action_ref_mem();

    cfeg::Info("\n\n\tSuccess.\n");
  } catch(...) {
    cfeg::Error("unknow");
  }
  return 0;
}