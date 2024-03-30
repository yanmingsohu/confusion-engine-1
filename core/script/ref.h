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


  template<class So> class SoRefAddRef {
  public:
    inline void operator()(So* p) {
      p->AddRef();
    }
  };


  template<class So> class SoRefRelease {
  public:
    inline void operator()(So* p) {
      p->Release();
    }
  };


  template<> class SoRefAddRef<asIScriptModule> {
  public:
    inline void operator()(asIScriptModule* p) {}
  };
  template<> class SoRefRelease<asIScriptModule> {
  public:
    void operator()(asIScriptModule* p);
  };
  template<> class SoRefConstructor<asIScriptModule> {
  public:
    inline void operator()(asIScriptModule* p) {}
  };


  // From engine->CreateContext();
  // <Do not>:
  // SoRef<asIScriptContext> ctx = engine->CreateContext();
  // asIScriptContext pctx = ctx.get();
  // SoRef<asIScriptContext> ctx2 = pctx; // !! bad ref count;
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
      if (p) SoRefConstructor<So>()(p);
    }
    ~SoRef() {
      reset();
    }
    SoRef(SoRef& o) : p(o.p) {
      // p->AddRef();
      if (p) SoRefAddRef<So>()(p);
    }
    SoRef(SoRef&& o) : p(o.p) {
    }
    SoRef& operator=(SoRef& o) {
      if (o.p != p) {
        reset();
        p = o.p;
        if (p) SoRefAddRef<So>()(p);
      }
      return *this;
    }
    SoRef& operator=(SoRef&& o) {
      p = o.p;
      o.p = 0;
      return *this;
    }
    inline void reset() {
      if (p) {
        // p->Release();
        SoRefRelease<So>()(p);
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