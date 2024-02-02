#include "core/script.h"
#include "daScript/daScript.h"
#include "spdlog/spdlog.h"
#include <mutex>

using namespace das;

namespace cfeg {

  class ScriptOut : public TextWriter {
  private:
    std::mutex pmut;
    std::string fn;
    int pos = 0;

  public:
    ScriptOut(std::string &filename) : fn(filename) {
    }

    virtual void output() override {
      std::lock_guard<std::mutex> guard(pmut);
      int newPos = tellp();
      if (newPos != pos) {
          string st(data.data() + pos, newPos - pos);
          spdlog::info("[{}] {}", fn, st);
          pos = newPos;
      }
    }
  };


  struct ScriptInternal {
    ModuleGroup mg;

    ScriptInternal() {
      // NEED_ALL_DEFAULT_MODULES;
      NEED_MODULE(Module_BuiltIn);
      NEED_MODULE(Module_Strings);
      NEED_MODULE(Module_DASBIND);
    }
  };


  struct FunctionsInternal {
    Context ctx;
    ProgramPtr program;

    FunctionsInternal(ProgramPtr p) 
      : ctx(p->getContextStackSize()), program(p) {}
  };


  Script::Script(FileSystem *f) : fs(f) {
    si = new ScriptInternal();
  }


  Script::~Script() {
    delete si;
    fs = 0;
    si = 0;
  }


  bool Script::run(std::string filename, Functions &f) {
    PHYSFS_sint64 fsize = 0;
    char *buf = 0;
    if (!fs->readFile(filename, &buf, fsize)) {
      return false;
    }
    std::unique_ptr<char[]> _safe_del(buf);

    auto fAccess = make_smart<FsFileAccess>();
    auto fileInfo = make_unique<TextFileInfo>(buf, uint32_t(fsize), false);
    fAccess->setFileInfo(filename.c_str(), das::move(fileInfo));

    ScriptOut tout(filename);
    auto program = compileDaScript(filename.c_str(), fAccess, tout, si->mg);
    if ( program->failed() ) {
      spdlog::error("compile program failed");
      for ( auto & err : program->errors ) {
        spdlog::error(reportError(err.at, err.what, err.extra, err.fixme, err.cerr));
      }
      return false;
    }

    std::unique_ptr<FunctionsInternal> fi(new FunctionsInternal(program));
    // FunctionsInternal *fi = new FunctionsInternal(program);
    if ( !program->simulate(fi->ctx, tout) ) {
      spdlog::error("create context failed");
      return false;
    }

    f.update(fi.release());
    return true;
  }


  bool Functions::call(const char* funcName) {
    if (!fi) return false;

    auto function = fi->ctx.findFunction(funcName);
    if ( !function ) {
      spdlog::error("Not found {} function", funcName);
      return false;
    }
    
    fi->ctx.evalWithCatch(function);
    return true;
  }


  void Functions::update(FunctionsInternal *f) {
    fi.reset(f);
  }


  bool Functions::isOk() {
    return static_cast<bool>(fi);
  }


  Functions::Functions() : fi(0) {}
  Functions::~Functions() {}
}