#include "core/config.h"
#include "core/gobj.h"
#include "core/resource.h"
#include "core/screen.h"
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
    assert(screen && "not bind screen");
    if (renderable.isNull()) {
      renderable = primitive->buildRenderable();
    }
    renderable.addto(screen);
  }


  void GameObject::hide() {
    assert(screen && "not bind screen");
    if (renderable.isNull()) return;
    renderable.remove(screen);
  }


  void GameObject::bind(Screen* s) {
    screen = s;
  }


  Renderable::~Renderable() {
    if (!e.isNull()) {
      utils::EntityManager::get().destroy(e);
    }
  }


  void Renderable::operator=(utils::Entity &&other) {
    e = other;
  }


  void Renderable::addto(Screen* s) {
    s->getScene()->addEntity(e);
  }
  
  
  void Renderable::remove(Screen* s) {
    s->getScene()->remove(e);
  }


  bool Renderable::isNull() {
    return e.isNull();
  }
}

