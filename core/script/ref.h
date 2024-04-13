#pragma once
#include "core/config.h"

class asIScriptFunction;
class asIScriptModule;
class asIScriptContext;

#ifdef __clang__
#include "angelscript.h"
#endif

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

  template<class So> class SoRefCloneCheck {
  public:
    enum { Clone = true };
    static constexpr  inline char Msg[] = "ok";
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

  template<> class SoRefCloneCheck<asIScriptModule> {
  public:
    enum { Clone = false };
    static constexpr  inline char Msg[] = "Cannot clone asIScriptModule ref.";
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


  template<class So> class SoRef {
  private:
    So *p;

  public:
    SoRef() : p(0) {
    }

    SoRef(So *so) : p(so) {
      if (p) SoRefConstructor<So>()(p);
    }

    ~SoRef() {
      reset();
    }

    SoRef(SoRef& o) : p(o.p) {
      // SoRefCloneCheck<So>::Msg, error C1001
      static_assert(SoRefCloneCheck<So>::Clone);
      if (p) SoRefAddRef<So>()(p);
    }

    SoRef(SoRef&& o) : p(o.p) {
      o.p = 0;
    }

    inline SoRef& operator=(SoRef& o) {
      static_assert(SoRefCloneCheck<So>::Clone);
      if (o.p != p) {
        reset();
        p = o.p;
        if (p) SoRefAddRef<So>()(p);
      }
      return *this;
    }

    inline SoRef& operator=(SoRef&& o) {
      So *save = p;
      p = o.p;
      o.p = save;
      return *this;
    }

    inline void reset() {
      if (p) {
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

    inline explicit operator bool() {
      return p != 0;
    }
  };

}