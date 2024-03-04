#include "core/config.h"
#include "core/gobj.h"
#include "core/resource.h"
#include <memory>

namespace cfeg {

  using StatePool = ObjectPool<ObjState>;
  static StatePool state_pool;


  HGameObject createGameObject() {
    return HGameObject(new GameObject());
  }


  GameObject::GameObject() {
    state = state_pool.malloc();
  }


  GameObject::~GameObject() {
  }


  int GameObject::test(int a, int b) {
    return a+b;
  }

}

