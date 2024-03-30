#include "core/config.h"
#include "core/gobj.h"
#include "core/resource.h"
#include "core/screen.h"
#include "core/singleton.h"
#include "utils/Entity.h"
#include "utils/EntityManager.h"
#include "filament/Scene.h"
#include "filament/TransformManager.h"
#include "math/mat4.h"
#include <memory>

namespace cfeg {

  using StatePool = ObjectPool<ObjState>;
  using RealMat4 = filament::math::details::TMat44<RealNum>;
  using RealVec3 = filament::math::vec3<RealNum>;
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


  void GameObject::updateTransform(filament::TransformManager& tm) {
    assert(sizeof(RealMat4) == sizeof(Mat4) && "bat mat size");
    auto& mat = reinterpret_cast<RealMat4&>(state->mat);
    tm.setTransform(renderable.trans, mat);
  }


  void GameObject::rotation(RealNum radian, Vec3arg& vec) {
    auto& mat = reinterpret_cast<RealMat4&>(state->mat);
    mat *= RealMat4::rotation(radian, reinterpret_cast<RealVec3&>(vec));
  }


  void GameObject::translation(Vec3arg& vec) {
    auto& mat = reinterpret_cast<RealMat4&>(state->mat);
    mat *= RealMat4::translation(reinterpret_cast<RealVec3&>(vec));
  }
  
  
  void GameObject::scaling(Vec3arg& vec) {
    auto& mat = reinterpret_cast<RealMat4&>(state->mat);
    mat *= RealMat4::scaling(reinterpret_cast<RealVec3&>(vec));
  }


  Renderable::~Renderable() {
    release();
  }


  void Renderable::release() {
    if (!e.isNull()) {
      removeScreen();
      singleton::getEngine().getTransformManager().destroy(e);
      utils::EntityManager::get().destroy(e);
    }
  }


  void Renderable::operator=(utils::Entity &&other) {
    release();
    e = other;
    auto &tm = singleton::getEngine().getTransformManager(); 
    tm.create(e);
    trans = tm.getInstance(e);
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

