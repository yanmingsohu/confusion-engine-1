#pragma once
#include "core/config.h"
#include <memory>
#include <string>
#include <functional>

class asIScriptFunction;
class asIScriptModule;
class asIScriptContext;


namespace cfeg {

  class Functions;
  class SourceCode;
  struct FunctionArg;
  struct InternalFunctions;
  
  using SetArgs = std::function<void(FunctionArg&)>;

  void initScriptEngine();
  bool compileScript(SourceCode* code, Functions &f);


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
  };


  class Functions {
  private:
    std::shared_ptr<InternalFunctions> f;
    std::string filename;
    asIScriptContext* ctx = 0;

    bool call(asIScriptFunction* f, SetArgs args = 0);
    void update(asIScriptModule* mod, std::string &file);

  public:
    Functions();
    virtual ~Functions();

    bool isOk();
    bool hasLoop();
    void bind(asIScriptContext* c);

    bool $init();
    bool $loop(double sec);

    friend bool compileScript(SourceCode*, Functions&);
  };



}