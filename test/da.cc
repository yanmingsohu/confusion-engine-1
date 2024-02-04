// #undef NDEBUG

#include <string>
#include <assert.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <mutex>
#include "daScript/daScript.h"
#include "spdlog/spdlog.h"
#include "physfs.h"
#include "core/fs.h"

using namespace das;
using namespace cfeg;


class ScriptOut : public TextWriter {
private:
  mutex pmut;
  int pos = 0;

public:
  virtual void output() override {
    lock_guard<mutex> guard(pmut);
    int newPos = tellp();
    if (newPos != pos) {
        string st(data.data() + pos, newPos - pos);
        spdlog::info(st);
        pos = newPos;
    }
  }
};


static int all() {
  FileSystem fs;

  if (!fs.mount("../test")) {
    return 1;
  }

  const char scriptfn[] = "t1.das";
  fileLength fsize = 0;
  char *buf = 0;
  if (!fs.readFile(scriptfn, &buf, fsize)) {
    return 2;
  }

  // NEED_ALL_DEFAULT_MODULES;
  NEED_MODULE(Module_BuiltIn);
  NEED_MODULE(Module_Strings);
  NEED_MODULE(Module_DASBIND);

  Module::Initialize();

  auto fAccess = make_smart<FsFileAccess>();
  auto fileInfo = make_unique<TextFileInfo>(buf, uint32_t(fsize), false);
  fAccess->setFileInfo(scriptfn, das::move(fileInfo));

  ScriptOut tout;
  ModuleGroup dummyLibGroup; 
  auto program = compileDaScript(scriptfn, fAccess, tout, dummyLibGroup);
  if ( program->failed() ) {
    spdlog::error("compile program failed");
    for ( auto & err : program->errors ) {
        tout << reportError(err.at, err.what, err.extra, err.fixme, err.cerr );
    }
    return -1;
  }

  tout << scriptfn << buf;

  // create context
  Context ctx(program->getContextStackSize());
  if ( !program->simulate(ctx, tout) ) {
    spdlog::error("create context failed");
    return -2;
  }

  // find function. its up to application to check, if function is not null
  auto function = ctx.findFunction("test");
  if ( !function ) {
    spdlog::error("find function failed");
    return -3;
  }

  // for (int i=0; i<10000; ++i) {
    // call context function
    ctx.evalWithCatch(function, nullptr);
  // }
  
  Module::Shutdown();
  spdlog::info("\n\n .bye\n");
}


static void __error() {
  NEED_MODULE(Module_BuiltIn);
  NEED_MODULE(Module_Strings);
  NEED_MODULE(Module_DASBIND);

  Module::Initialize();
}


int main() {
  // __error();
  all();
  return 0;
}