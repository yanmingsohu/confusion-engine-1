#include "core/config.h"
#include "core/gobj.h"
#include "core/resource.h"
#include "core/screen.h"
#include "core/singleton.h"
#include "utils/Entity.h"
#include "utils/EntityManager.h"
#include "filament/Scene.h"
#include <memory>

namespace cfeg {

  using StatePool = ObjectPool<ObjState>;
  static StatePool state_pool;


  HGameObject createGameObject(GameObject::PrimitiveHandle h, ObjID id) {
    return HGameObject(new GameObject(h, id));
  }


  GameObject::GameObject(PrimitiveHandle ph, ObjID i) : primitive(ph), id(i) {
    state = state_pool.malloc();
  }


  GameObject::~GameObject() {
  }


  void GameObject::show() {
    if (renderable.isNull()) {
      renderable = primitive->buildRenderable();
    }
    renderable.addtoScreen();
  }


  void GameObject::hide() {
    if (renderable.isNull()) return;
    renderable.removeScreen();
  }


  Renderable::~Renderable() {
    if (!e.isNull()) {
      utils::EntityManager::get().destroy(e);
    }
  }


  void Renderable::operator=(utils::Entity &&other) {
    e = other;
  }


  void Renderable::addtoScreen() {
    singleton::getScreen().getScene()->addEntity(e);
  }
  
  
  void Renderable::removeScreen() {
    singleton::getScreen().getScene()->remove(e);
  }


  bool Renderable::isNull() {
    return e.isNull();
  }
}

