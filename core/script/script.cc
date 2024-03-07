#include "core/script/script.h"
#include "core/singleton.h"
#include "core/log.h"
#include "angelscript.h"
#include <mutex>
#include <atomic>

namespace cfeg {

  #define ReleasePoint(p, fn)  if(p) { p->fn; p = 0; }

  static const char* asErrorCode(int code);


  struct FunctionArg {
  private:
    asIScriptContext* ctx;
    std::string msg;
    int index;
    int error;
  public:
    FunctionArg(asIScriptContext* c) : ctx(c), index(0), error(0) {}

    std::string errorMessage() { return msg; }
    int hasError() { return error; }

  #define PUSH_FN(type, name) \
    void push##name(type d) { \
      if (int r = ctx->SetArg##name(index, d)) {  \
        msg.append("\n  Set arg[");               \
        msg.append(std::to_string(index));        \
        msg.append("] as " #type " (" #name ")"); \
        msg.append(" error ");                    \
        msg.append(asErrorCode(r));               \
        ++error;  \
      }           \
      ++index;    \
    } 

    // pushXxx 系列函数, 按顺序压入函数参数.
    PUSH_FN(double, Double)
    PUSH_FN(float, Float)
    PUSH_FN(asBYTE, Byte)
    PUSH_FN(asWORD, Word)
    PUSH_FN(asDWORD, DWord)
    PUSH_FN(asQWORD, QWord)
    PUSH_FN(void*, Address)
    PUSH_FN(void*, Object)

    void pushVarType(void *p, int typeId) {
      if (int r = ctx->SetArgVarType(index, p, typeId)) {
        msg.append("\n  Set arg["); 
        msg.append(std::to_string(index));        
        msg.append("] as void* (VarType)");           
        msg.append(" error ");               
        msg.append(asErrorCode(r));          
      }
      ++index;
    }
  };


  struct InternalFunctions {
    asIScriptFunction* s_init = 0;
    asIScriptFunction* s_loop = 0;
    asIScriptModule* mod = 0;

    InternalFunctions(asIScriptModule* _mod) {
      mod = _mod;
      s_init = findFunction("init");
      s_loop = findFunction("loop");
    }
    ~InternalFunctions() {
      ReleasePoint(s_init, Release());
      ReleasePoint(s_loop, Release());
      ReleasePoint(mod, Discard());
    }

    asIScriptFunction* findFunction(const char* name) {
      if (!mod) {
        Error("Module is null");
        return 0;
      }
      asIScriptFunction* fn = mod->GetFunctionByName(name);
      if (!fn) {
        Error("Not found function `{}`", name);
      }
      // 此时 fn 引用计数为 1
      fn->AddRef();
      return fn;
    }
  };


  bool Functions::isOk() {
    return ctx && static_cast<bool>(f);
  }


  bool Functions::hasLoop() {
    return ctx && static_cast<bool>(f) && f->s_loop;
  }


  bool Functions::call(asIScriptFunction* f, SetArgs args) {
    if (!(f && ctx)) return false;

    if (int r = ctx->Prepare(f)) {
      Error("`{}` Prepare fail({}) To: {}", 
          filename, r, f->GetDeclaration());
      return false;
    }

    if (args) {
      FunctionArg fa(ctx);
      args(fa);

      if (fa.hasError()) {
        Error("`{}` Set function arguments fail: \nTo: {} {} ", 
            filename, f->GetDeclaration(), fa.errorMessage());
        return false;
      }
    }

    if(ctx->Execute() == asEXECUTION_EXCEPTION) {
      Error("`{}` An exception {}\n", filename, ctx->GetExceptionString());
      return false;
    }
    return true;
  }


  bool Functions::$init() {
    return call(f->s_init);
  }


  bool Functions::$loop(double sec) {
    return call(f->s_loop, [=](FunctionArg& fa){
      fa.pushDouble(sec);
    });
  }


  Functions::Functions() : ctx(0) {
  }


  Functions::~Functions() {
  }


  void Functions::bind(asIScriptContext* c) {
    ctx = c;
  }


  void Functions::update(asIScriptModule* _mod, std::string &file, std::string &mod) {
    f.reset(new InternalFunctions(_mod));
    filename = file;
    modname = mod;
  }


  void ModuleConfig::addVar(const char* decl) {
    var.push_back(std::string(decl));
  }


  void ModuleConfig::addVar(std::string decl) {
    var.push_back(decl);
  }


  ModuleConfig::Vector& ModuleConfig::varVector() {
    return var;
  }


  std::string ModuleConfig::def(std::string name, std::string value) {
    std::string d("string ");
    d += name;
    d += " ='";
    d += value; //忽略了有引号的情况
    d += "';";
    return d;
  }


  bool compileScript(SourceCode* code, Functions &f, ModuleConfig::Ptr& mc) {
    asIScriptEngine& engine = singleton::getScriptEngine();
    std::string filename = code->filename();
    std::string modname = code->modName();

    asIScriptModule* mod = engine.GetModule(
        filename.c_str(), asGM_CREATE_IF_NOT_EXISTS);

    if (mod->AddScriptSection(
        filename.c_str(), code->buffer(), code->size(), 0) < 0) {
      Error("Add `{}` Section fail.", filename);
      return false;
    }

    if (mc) {
      const char* varname = "inner_define";
      int line = 0;
      for (std::string var : mc->varVector()) {
        mod->AddScriptSection(varname, var.c_str(), var.size(), line++);
      }
    }

    // Build方法会删除任何先前编译的脚本内容，
    // 包括从CompileFunction和CompileGlobalVar动态添加的内容
    if (int r = mod->Build()) {
      Error("Build `{}` fail({}).", filename, r);
      return false;
    }

    f.update(mod, filename, modname);
    return true;
  }


  static const char* asErrorCode(int code) {
  #define sON(x)  case x: ret = #x; break
    const char* ret = 0;
    switch (code) {
      sON(asERROR);
      sON(asCONTEXT_ACTIVE);
      sON(asCONTEXT_NOT_FINISHED);
      sON(asCONTEXT_NOT_PREPARED);
      sON(asINVALID_ARG);
      sON(asNO_FUNCTION);
      sON(asNOT_SUPPORTED);
      sON(asINVALID_NAME);
      sON(asNAME_TAKEN);
      sON(asINVALID_DECLARATION);
      sON(asINVALID_OBJECT);
      sON(asINVALID_TYPE);
      sON(asALREADY_REGISTERED);
      sON(asMULTIPLE_FUNCTIONS);
      sON(asNO_MODULE);
      sON(asNO_GLOBAL_VAR);
      sON(asINVALID_CONFIGURATION);
      sON(asINVALID_INTERFACE);
      sON(asCANT_BIND_ALL_FUNCTIONS);
      sON(asLOWER_ARRAY_DIMENSION_NOT_REGISTERED);
      sON(asWRONG_CONFIG_GROUP);
      sON(asCONFIG_GROUP_IS_IN_USE);
      sON(asILLEGAL_BEHAVIOUR_FOR_TYPE);
      sON(asWRONG_CALLING_CONV);
      sON(asBUILD_IN_PROGRESS);
      sON(asINIT_GLOBAL_VARS_FAILED);
      sON(asOUT_OF_MEMORY);
      sON(asMODULE_IS_IN_USE);
    }
    return ret;
  #undef sON
  }
}