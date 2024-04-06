#include "core/script/script.h"
#include "core/singleton.h"
#include "core/log.h"
#include "core/script/interface_def.h"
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

  #define __push(name, ctype)  \
    void push##name(ctype d) { \
      if (int r = ctx->SetArg##name(index, d)) {  \
        argErrorMsg(r, #ctype, "push"#name);      \
        ++error;  \
      }           \
      ++index;    \
    } 

    // pushXxx 系列函数, 按顺序压入函数参数.
    __push(Double, double)
    __push(Float, float)
    __push(Byte, asBYTE)
    __push(Word, asWORD)
    __push(DWord, asDWORD)
    __push(QWord, asQWORD)
    __push(Address, void*)
    __push(Object, void*)

    template<class T>
    void setObject(T *obj) {
      if (int r = ctx->SetObject(obj)) {
        char addr[255];
        snprintf(addr, sizeof(addr), "0x%p", obj);

        msg.append("\n  Set this{"); 
        msg.append(addr);
        msg.append("} error ");
        msg.append(asErrorCode(r));
        ++error;
      }
      // no index++
    }

    template<class T>
    void setObject(SoRef<T> obj) {
      setObject(obj.get());
    }

    void pushVarType(void *p, int typeId) {
      if (int r = ctx->SetArgVarType(index, p, typeId)) {
        argErrorMsg(r, "void*", "pushVarType");
        ++error;
      }
      ++index;
    }

    void argErrorMsg(int ret, const char* ctype, const char* fnName) {
      msg.append("\n  Set arg["); 
      msg.append(std::to_string(index));
      msg.append("] as ");
      msg.append(fnName);
      msg.append("(");
      msg.append(ctype);
      msg.append(") error ");
      msg.append(asErrorCode(ret));
    }
  };


  static asIScriptFunction* findFunction(
    asIScriptModule* mod, const char* name, bool optionFound = false)
  {
    if (!mod) {
      Error("findFunction: Module is null");
      return 0;
    }
    // 此时 fn 引用计数为 0
    asIScriptFunction* fn = mod->GetFunctionByName(name);
    if (!fn) {
      if (optionFound) {
        Debug("findFunction: skip function `{}`", name);
      } else {
        Error("findFunction: Not found `{}`", name);
      }
    }
    return fn;
  }


  struct InternalFunctions {
    SoRef<asIScriptFunction> s_init;
    SoRef<asIScriptFunction> s_loop;
    //asIScriptModule* m_mod;

    InternalFunctions(asIScriptModule* mod) {
      //m_mod = mod;
      s_init = findFunction(mod, "init");
      s_loop = findFunction(mod, "loop", true);
    }
  };


  bool Functions::isOk() {
    return ctx && static_cast<bool>(pf);
  }


  bool Functions::hasLoop() {
    return ctx && static_cast<bool>(pf) && pf->s_loop;
  }


  static bool callf(asIScriptContext* ctx, 
                    asIScriptFunction* f, 
                    std::string& filename,
                    SetArgs args=0) 
  {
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


  static bool callf(SoRef<asIScriptContext>& c, 
                    SoRef<asIScriptFunction>& f,
                    std::string& filename,
                    SetArgs args=0) 
  {
    return callf(c.get(), f.get(), filename, args);
  }


  bool Functions::call(SoRef<asIScriptFunction> f, SetArgs args) {
    if (!(f && ctx)) return false;
    return callf(ctx, f, filename, args);
  }


  bool Functions::$init() {
    return call(pf->s_init);
  }


  bool Functions::$loop(double sec) {
    return call(pf->s_loop, [=](FunctionArg& fa){
      fa.pushDouble(sec);
    });
  }


  Functions::Functions() : ctx(0) {
  }


  Functions::~Functions() {
  }


  void Functions::bind(SoRef<asIScriptContext> c) {
    ctx = c;
  }


  void Functions::update(asIScriptModule* _mod, std::string &file, std::string &mod) {
    pf.reset(new InternalFunctions(_mod));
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
        modname.c_str(), asGM_CREATE_IF_NOT_EXISTS);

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

    char constant_code[1024] = {0};
    auto ccLen = snprintf(constant_code, sizeof(constant_code),
      "const string __file = '%s'; const string __module = '%s';", 
      filename.c_str(), modname.c_str());
    mod->AddScriptSection("constant", constant_code, ccLen, 0);

    // Build方法会删除任何先前编译的脚本内容，
    // 包括从CompileFunction和CompileGlobalVar动态添加的内容
    if (int r = mod->Build()) {
      Error("Build `{}` fail({}).", filename, r);
      return false;
    }

    f.update(mod, filename, modname);
    return true;
  }


  static std::string defaultConstructorDecl(std::string &classname) {
    std::string decl(classname);
    decl.append("@ ").append(classname).append("()");
    return decl;
  }


  static asITypeInfo* findClass(std::string& module, std::string& classname) {
    auto &se = singleton::getScriptEngine();

    asIScriptModule* mod = se.GetModule(module.c_str(), asGM_ONLY_IF_EXISTS);
    if (!mod) {
      Error("Cannot find module `{}` to build GameObject", module);
      return 0;
    }

    asITypeInfo* type = mod->GetTypeInfoByName(classname.c_str());
    if (!type) {
      Error("Cannot find class `{}` to build GameObject", classname);
      return 0;
    }
    return type;
  }


  static asIScriptObject* createByDefaultConstructor(
      SoRef<asIScriptContext>& ctx, 
      std::string& module,
      std::string& classname, 
      asITypeInfo* type) 
  {
    std::string fact = defaultConstructorDecl(classname);
    asIScriptFunction* constructor = type->GetFactoryByDecl(fact.c_str());
    if (!constructor) {
      Error("Cannot find default constructor in class `{}`", classname);
      return 0;
    }

    if (!callf(ctx.get(), constructor, module)) {
      Error("Cannot call constructor in class `{}`", classname);
      return 0;
    }

    asIScriptObject* obj = *((asIScriptObject**)ctx->GetAddressOfReturnValue());
    if (!obj) {
      Error("Cannot get instance in class `{}`", classname);
      return 0;
    }
    return obj;
  }


  bool createLogic(std::unique_ptr<GameLogicProxy>& gl, 
                   SoRef<asIScriptContext> ctx,
                   std::string& module, 
                   std::string& classname) {
    asITypeInfo* type = findClass(module, classname);
    if (!type) return false;
    
    if(!isIGameLogic(type)) {
      Error("Class `{}` must is IGameLogic", classname);
      return false;
    }

    asIScriptObject* obj = createByDefaultConstructor(
        ctx, module, classname, type);
    if (!obj) return false;

    gl.reset(new GameLogicProxy(module, type, obj));
    return true;
  }


  GameLogicProxy::GameLogicProxy(std::string& m, 
                                 asITypeInfo* t, 
                                 asIScriptObject* o)
    : type(t), instance(o), module(m) 
  {
    $onFrame = GoLogicInf::get(t, GoLogicInf::Func::onFrame);
    $onMaterial = GoLogicInf::get(t, GoLogicInf::Func::onMaterial);
    $bind = GoLogicInf::get(t, GoLogicInf::Func::bind);
    $unbind = GoLogicInf::get(t, GoLogicInf::Func::unbind);
  }


  // 头文件不了解 asITypeInfo 的实现, 导致找不到 SoRef::reset, 编译失败.
  GameLogicProxy::~GameLogicProxy() {
  }


  void GameLogicProxy::bindContext(SoRef<asIScriptContext> c) {
    ctx = c;
  }


  void GameLogicProxy::onFrame(double sec) {
    callf(ctx, $onFrame, module, [=](FunctionArg& fa){
      fa.setObject(instance);
      fa.pushDouble(sec);
    });
  }


  void GameLogicProxy::bind(GameObject* obj) {
    callf(ctx, $bind, module, [=](FunctionArg& fa){
      fa.setObject(instance);
      fa.pushObject(obj);
    });
  }


  void GameLogicProxy::unbind() {
    if ($unbind.get()) callf(ctx, $unbind, module, [=](FunctionArg& fa){
      fa.setObject(instance);
    });
  }


  void GameLogicProxy::onMaterial(MaterialBinding* mb) {
    callf(ctx, $onMaterial, module, [=](FunctionArg& fa){
      fa.setObject(instance);
      fa.pushObject(mb);
    });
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