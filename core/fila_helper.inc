#pragma once
#include "core/fila_helper.h"
#include "core/types.h"
#include "filament/Camera.h"
#include "utils/EntityManager.h"


namespace cfeg {

  template<class T> Destoryer<T>::~Destoryer() {
    if (p) {
      singleton::getEngine().destroy(p);
      p = nullptr;
    }
  }


  template<class T> void Destoryer<T>::operator=(T* o) {
    if (p) {
      Error("cannot do this again");
      abort();
    }
    p = o;
  }


  template<> Destoryer<filament::Camera>::~Destoryer() {
    //do nothing.
  }


  template<> class Destoryer<utils::Entity> : NoCopy {
  private:
    utils::Entity ent;
  public:
    Destoryer() {}

    Destoryer(utils::Entity e) : ent(e) {}

    ~Destoryer() {
      utils::EntityManager::get().destroy(ent);
    }

    utils::Entity operator->() { return ent; }

    void operator=(utils::Entity o) {
      if (ent) {
        utils::EntityManager::get().destroy(ent);
      }
      ent = o;
    }
  };


  inline filament::math::float4 from(Vec4f v) {
    return { v.r, v.g, v.b, v.a };
  }
  inline filament::math::float3 from(Vec3f v) {
    return { v.r, v.g, v.b };
  }
  
}