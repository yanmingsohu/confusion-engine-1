#pragma once
#include "core/config.h"
#include "core/fs.h"
#include <string>
#include <memory>


namespace cfeg {

  struct ScriptInternal;
  struct FunctionsInternal;
  class Functions;


  class Script : public NoCopy {
  private:
    ScriptInternal *si;
    FileSystem *fs;

  public:
    Script(FileSystem *f);
    virtual ~Script();

    bool run(std::string filename, Functions &f);
    void release(Functions f);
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