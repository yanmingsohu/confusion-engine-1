#pragma once
#include "core/config.h"
#include <memory>
#include <string>

namespace cfeg {

  struct ScriptInternal;
  struct FunctionsInternal;
  class Functions;


  void load_all_script_libs();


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


  class Script : public NoCopy {
  private:
    ScriptInternal *si;

  public:
    Script();
    virtual ~Script();

    bool compile(SourceCode* code, Functions &f);
  };


  class Functions : public NoCopy {
  private:
    std::shared_ptr<FunctionsInternal> fi;

  protected:
    void update(FunctionsInternal *f);

  public:
    Functions();
    virtual ~Functions();
    bool call(const char* funcName);
    bool has(const char* funcName);
    bool isOk();

  friend class Script;
  };

}