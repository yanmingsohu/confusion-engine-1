#include "core/script/interface_def.h"
#include "angelscript.h"

namespace cfeg {

  const char* GoLogicInf::get(GoLogicInf::Func i) {
    return Sname[i];
  }


  asIScriptFunction* GoLogicInf::get(asITypeInfo* t, GoLogicInf::Func i) {
    return t->GetMethodByDecl(get(i));
  }

}