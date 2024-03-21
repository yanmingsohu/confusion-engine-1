#pragma once
#include "core/config.h"

class asIScriptFunction;
class asIScriptModule;
class asIScriptContext;

namespace cfeg {
  
  template<class So> class SoRefConstructor {
  public:
    inline void operator()(So* p) {
      p->AddRef();
    }
  };


  // From engine->CreateContext();
  template<> class SoRefConstructor<asIScriptContext> {
  public:
    inline void operator()(asIScriptContext* p) {
    }
  };


  template<class So> 
  class SoRef {
  private:
    So *p;
  public:
    SoRef() : p(0) {}
    SoRef(So *so) : p(so) {
      SoRefConstructor<So>()(p);
    }
    ~SoRef() {
      reset();
    }
    SoRef(SoRef& o) : p(o.p) {
      p->AddRef();
    }
    SoRef(SoRef&& o) : p(o.p) {
    }
    SoRef& operator=(SoRef& o) {
      if (o.p != p) {
        reset();
        p = o.p;
        p->AddRef();
      }
      return *this;
    }
    SoRef& operator=(SoRef&& o) {
      p = o.p;
      return *this;
    }
    inline void reset() {
      if (p) {
        p->Release();
        p = 0;
      }
    }
    inline So* operator->() {
      return p;
    }
    inline So* get() {
      return p;
    }
  };

}