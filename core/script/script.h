#pragma once
#include "core/config.h"
#include "core/script/ref.h"
#include <memory>
#include <string>
#include <functional>
#include <vector>

class asIScriptFunction;
class asIScriptModule;
class asIScriptContext;
class asITypeInfo;
class asIScriptObject;


namespace cfeg {

  class Functions;
  class SourceCode;
  class ModuleConfig;
  class GameObject;
  class MaterialBinding;
  struct FunctionArg;
  struct InternalFunctions;
  
  using SetArgs = std::function<void(FunctionArg&)>;


  class ModuleConfig {
  public:
    using Vector = std::vector<std::string>;
    using Ptr = std::unique_ptr<ModuleConfig>;
  private:
    Vector var;
  public:
    ModuleConfig() = default;
    virtual ~ModuleConfig() = default;
    void addVar(const char* decl);
    void addVar(std::string);
    Vector& varVector();

    std::string def(std::string name, std::string value);
  };


  /**
   * 在进入 Script::compile() 后内存由脚本管理, 否则不安全.
   */
  class SourceCode {
  public:
    virtual ~SourceCode() {}
    virtual uint32_t size() = 0;
    // 转交 char* 的所有权.
    virtual char* buffer() = 0;
    virtual std::string filename() = 0;
    // 同一个模块在多个线程中共享模块变量.
    virtual std::string modName() = 0;
  };


  class Functions {
  private:
    std::shared_ptr<InternalFunctions> pf;
    std::string filename;
    std::string modname;
    SoRef<asIScriptContext> ctx = 0;

    bool call(SoRef<asIScriptFunction> f, SetArgs args = 0);
    void update(asIScriptModule* mod, std::string &file, std::string &modname);

  public:
    Functions();
    virtual ~Functions();

    bool isOk();
    bool hasLoop();
    void bind(SoRef<asIScriptContext> c);

    bool $init();
    bool $loop(double sec);

    friend bool compileScript(SourceCode*, Functions&, ModuleConfig::Ptr&);
  };


  class GameLogicProxy {
  private:
    SoRef<asITypeInfo> type;
    SoRef<asIScriptObject> instance;
    SoRef<asIScriptContext> ctx;
    SoRef<asIScriptFunction> $onFrame;
    SoRef<asIScriptFunction> $bind;
    SoRef<asIScriptFunction> $unbind;
    SoRef<asIScriptFunction> $onMaterial;
    std::string module;

  public:
    GameLogicProxy(std::string&, asITypeInfo*, asIScriptObject*);
    ~GameLogicProxy();
    void bindContext(SoRef<asIScriptContext>);
    void onFrame(double);
    void bind(GameObject*);
    void unbind();
    void onMaterial(MaterialBinding*);
  };


  class ICounter {
  public:
    virtual ~ICounter() = default;
    virtual void AddRef() = 0;
    virtual void Release() = 0;
  };
 

  void initScriptEngine();
  bool compileScript(SourceCode* code, Functions &f, ModuleConfig::Ptr& c);
  bool createLogic(std::unique_ptr<GameLogicProxy>&, 
                   SoRef<asIScriptContext>,
                   std::string& module, 
                   std::string &classname);
  bool isIGameLogic(asITypeInfo* type);
}