#include "core/script/ref.h"
#include "angelscript.h"

namespace cfeg {

  void SoRefRelease<asIScriptModule>::operator()(asIScriptModule* p) {
    p->Discard();
  }
  
}