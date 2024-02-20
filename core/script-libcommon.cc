#include "script.h"
#include "spdlog/spdlog.h"
#include "daScript/daScript.h"
#include "daScript/misc/performance_time.h"

using namespace das;


// Dont put this in namespace.
static void da_default_libs() {
  // NEED_ALL_DEFAULT_MODULES;
  NEED_MODULE(Module_BuiltIn);
  NEED_MODULE(Module_Strings);
  NEED_MODULE(Module_DASBIND);
}

#ifndef NDEBUG // 当 Das 不是用 DEBUG 模式编译, 而项目用了 Debug.
namespace das {
  das::atomic<uint64_t> das::g_smart_ptr_total {0}; 
}
#endif

namespace cfeg {

  #define MMHeader  long magic = 0
  // Module auto release <*this>
  #define MM(_module_class)  magic += long(intptr_t(new _module_class()))
  #define FN(fnn, t) \
        std::string fnn##_fn_name = full +"." #fnn; \
        addExtern<DAS_BIND_FUN(fnn)>( \
          *this, lib, #fnn, SideEffects::t, fnn##_fn_name.c_str())


  class Mod : public das::Module {
  public:
    const std::string full;
    const std::string name;
    const std::string space;

    Mod(std::string _name, std::string nameSpace = "cpp") 
    : Module(_name), name(_name), space(nameSpace),
      full(makeFull(_name, nameSpace))
    {
    }

    virtual ~Mod() {
      // SPDLOG_DEBUG("Das Module `{}` exit", name);
    }

    virtual ModuleAotType aotRequire(TextWriter & tw) const override {
      tw << "#include \"core/script.h\"\n";
      return ModuleAotType::cpp;
    }

    virtual void init(ModuleLibrary &) = 0;

    void init() {
      DAS_PROFILE_SECTION(full);
      ModuleLibrary lib(this);
      this->init(lib);
      verifyBuiltinNames(VerifyBuiltinFlags::verifyAll);
      verifyAotReady();
    }

  private:
    static std::string makeFull(std::string &_name, std::string nameSpace) {
      std::string full = nameSpace;
      full += "::";
      full += _name;
      return full;
    }
  };

  
  class Module_Basic : public Mod {
  public:
    Module_Basic() : Mod("basic") {
      Mod::init();
    }

    virtual void init(ModuleLibrary &lib) override {
      FN(log, invoke);
    }

    static void log(const char *text, Context *ctx, LineInfoArg *at) {
      spdlog::info("{}", text);
    }
  };


  // Called on every thread
  void load_all_script_libs() {
    MMHeader;
    da_default_libs();
    MM(Module_Basic);
  }

}
