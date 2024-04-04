#include "core/script/ref.h"
#include "angelscript.h"

namespace cfeg {

  // Never release a module
  void SoRefRelease<asIScriptModule>::operator()(asIScriptModule* p) {
    // p->Discard();
  }
  
}