#pragma once
#include "core/config.h"
#include "core/fs.h"
#include <memory>


namespace cfeg {

  struct ScriptInternal;
  struct FunctionsInternal;
  class Functions;


  void load_all_script_libs();


  class Script : public NoCopy {
  private:
    ScriptInternal *si;
    FileSystem *fs;

  public:
    Script(FileSystem *f);
    virtual ~Script();

    bool compile(const char* filename, Functions &f);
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
    bool isOk();

  friend class Script;
  };

}