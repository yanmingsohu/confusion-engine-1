#include "core/resource.h"
#include "core/script/ref.h"
#include <string>
#include <stdio.h>

class A {
public:
  const char* n;
  int i=0;
  A(const char* _n) : n(_n) {
    printf("A(%s)\n", n);
  }
  ~A() {
    printf("~A(%s)\n", n);
  }
  void AddRef() {
    printf("AddRef(%s)\n", n);
    ++i;
  }
  void Release() {
    printf("Release(%s)\n", n);
    --i;
  }
  void check() {
    if (i) printf("!!!!!!!! BAD %d\n", i);
    else printf("OK(%s,%d)\n", n, i);
  }
};


  template<class So> 
  class SoRef {
  private:
    So *p;
  public:
    SoRef() : p(0) {
      printf("(c1)");
    }
    SoRef(So *so) : p(so) {
      printf("(c2)");
      if (p) cfeg::SoRefConstructor<So>()(p);
    }
    ~SoRef() {
      printf("(~)");
      reset();
    }
    SoRef(SoRef& o) : p(o.p) {
      printf("(c3)");
      // p->AddRef();
      if (p) cfeg::SoRefAddRef<So>()(p);
    }
    SoRef(SoRef&& o) : p(o.p) {
      printf("(=2)");
    }
    SoRef& operator=(SoRef& o) {
      printf("(=1)");
      if (o.p != p) {
        reset();
        p = o.p;
        if (p) cfeg::SoRefAddRef<So>()(p);
      }
      return *this;
    }
    SoRef& operator=(SoRef&& o) {
      printf("(=3)");
      p = o.p;
      o.p = 0;
      return *this;
    }
    inline void reset() {
      if (p) {
        // p->Release();
        cfeg::SoRefRelease<So>()(p);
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


int main() {
  A *a = new A("a");
  A *b = new A("b");
  using Ref = SoRef<A>;

  {
    printf("T1:\n");
    Ref t(a);
  }
  a->check();

  {
    printf("\nT2:\n");
    Ref t = a;
  }
  a->check();

  {
    printf("\nT3:\n");
    Ref t;
    printf(" - \n");
    t = a;
  }
  a->check();

  {
    printf("\nT4:\n");
    Ref t1 = a;
    printf(" - \n");
    Ref t2 = t1;
  }
  a->check();

  {
    printf("\nT5:\n");
    Ref t1 = a;
    printf(" - \n");
    Ref t2 = a;
    t2 = t1;
  }
  a->check();

  {
    printf("\nT6:\n");
    Ref t1 = a;
    printf(" - \n");
    Ref t2 = b;
    t2 = t1;
  }
  a->check();
  b->check();

  {
    printf("\nT6:\n");
    Ref t1 = a;
    printf(" - \n");
    Ref t2;
    t2 = t1;
  }
  a->check();
  return 0;
}