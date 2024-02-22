#include "core/script.h"
#include "daScript/daScript.h"
#include "spdlog/spdlog.h"
#include <mutex>

using namespace das;

namespace cfeg {

  class ScriptOut : public TextWriter {
  private:
    std::mutex pmut;
    const std::string fn;
    int pos = 0;

  public:
    ScriptOut(const std::string &filename) : fn(filename) {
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
    std::unique_ptr<ModuleGroup> pmg;

    ScriptInternal() {
      load_all_script_libs();
      Module::Initialize();
      pmg.reset(new ModuleGroup());
    }

    ~ScriptInternal() {
      pmg.reset();
      Module::Shutdown();
    }
  };


  struct FunctionsInternal {
    Context ctx;
    ProgramPtr program;

    FunctionsInternal(ProgramPtr p) 
      : ctx(p->getContextStackSize()), program(p) {}
  };


  Script::Script() {
    si = new ScriptInternal();
  }


  Script::~Script() {
    delete si;
    si = 0;
  }


  bool Script::compile(SourceCode* code, Functions &f) {
    const std::string file = code->filename();
    const uint32_t fsize = code->size();

    auto fAccess = make_smart<FsFileAccess>();
    auto fileInfo = make_unique<TextFileInfo>(code->buffer(), fsize, false);
    fAccess->setFileInfo(file, das::move(fileInfo));

    ScriptOut tout(file);
    auto program = compileDaScript(file, fAccess, tout, *(si->pmg));
    if ( program->failed() ) {
      for ( auto & err : program->errors ) {
        spdlog::error("Compile {}", 
          reportError(err.at, err.what, err.extra, err.fixme, err.cerr));
      }
      return false;
    }

    std::unique_ptr<FunctionsInternal> fi(new FunctionsInternal(program));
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
      spdlog::error("Not found `{}` function", funcName);
      return false;
    }
    
    fi->ctx.evalWithCatch(function);
    return true;
  }


  bool Functions::has(const char* funcName) {
    if (!fi) return false;
    return fi->ctx.findFunction(funcName) != 0;
  }


  void Functions::update(FunctionsInternal *f) {
    fi.reset(f);
  }


  bool Functions::isOk() {
    return static_cast<bool>(fi);
  }


  bool Functions::hasLoop() {
    return fi && (s_loop != 0);
  }


  bool Functions::initRule() {
    if (!fi) return false;
    s_init = fi->ctx.findFunction("init");
    s_loop = fi->ctx.findFunction("loop");
    return true;
  }


  static bool __call(Context& ctx, SimFunction* f, vec4f* args = nullptr) {
    if (!f) return false;
    ctx.evalWithCatch(f, args);
    auto ex = ctx.getException();
    if (ex) {
      spdlog::error("Error {}", ex);
      return false;
    }
    return true;
  }


  bool Functions::$init() {
    return __call(fi->ctx, s_init);
  }


  bool Functions::$loop(double sec) {
    vec4f args[] = { 
      cast<double>::from(sec) 
    };
    return __call(fi->ctx, s_loop, args);
  }


  Functions::Functions() : fi(0) {}
  Functions::~Functions() {}
}