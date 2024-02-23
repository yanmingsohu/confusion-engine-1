#include "core/config.h"
#include "core/gobj.h"
#include "core/resource.h"

namespace cfeg {

  using StatePool = ObjectPool<ObjState>;
  static StatePool state_pool;


  GameObject::GameObject() {
    state = state_pool.malloc();
  }


  GameObject::~GameObject() {
  }

}