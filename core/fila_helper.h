#pragma once

namespace cfeg {

  template<class T> class Destoryer : NoCopy {
  private:
    T *p;
  public:
    Destoryer(T *t) : p(t) {}
    Destoryer() : p(nullptr) {}
    ~Destoryer();
    T* operator->() { return p; }
    void operator=(T*);
  };

}