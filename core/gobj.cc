#include "core/config.h"
#include "core/gobj.h"
#include "core/resource.h"
#include "core/screen.h"
#include "core/singleton.h"
#include "core/script/script.h"
#include "core/log.h"
#include "core/bus/bus.h"
#include "core/bus/graph.h"
#include "utils/Entity.h"
#include "utils/EntityManager.h"
#include "filament/Scene.h"
#include "filament/TransformManager.h"
#include "math/mat4.h"
#include "angelscript.h"
#include <memory>

namespace cfeg {

  using StatePool = ObjectPool<ObjState>;
  using RealMat4 = filament::math::details::TMat44<RealNum>;
  using RealVec3 = filament::math::vec3<RealNum>;
  static StatePool state_pool;
  
  static_assert(sizeof(RealMat4) == sizeof(Mat4), "bad mat size");


  HGameObject createGameObject(GameObject::PrimitiveHandle h,
                               GameObject::Logic&& logic,
                               ObjID id) {
    return HGameObject(new GameObject(h, id, std::move(logic)));
  }


  GameObject::GameObject(PrimitiveHandle ph, ObjID i, GameObject::Logic&& l) 
  : primitive(ph)
  , id(i)
  , logic(std::move(l))
  , state(state_pool.malloc())
  , renderable(ph) {
  }


  GameObject::~GameObject() {
    logic->unbind();
  }


  void GameObject::show() {
    renderable.addtoScreen();
    is_display = true;
  }


  void GameObject::hide() {
    renderable.removeScreen();
    is_display = false;
  }


  void GameObject::buildRenderable() {
    if (renderable.isNull()) {
      renderable = primitive->buildRenderable();
      logic->bind(this);
    } else {
      Error("Renderable inited ?");
    }
  }


  ObjID GameObject::getId() {
    return id;
  }


  bool GameObject::needUpdateDisplay() {
    return changedTransform && is_display && renderable;
  }


  void GameObject::updateDisplay(filament::TransformManager& tm) {
    if (changedTransform) {
      auto& mat = reinterpret_cast<RealMat4&>(state->mat);
      tm.setTransform(tm.getInstance(*renderable), mat);
      changedTransform = false;
    }
  }


  void GameObject::rotation(RealNum radian, Vec3arg& vec) {
    auto& mat = reinterpret_cast<RealMat4&>(state->mat);
    mat *= RealMat4::rotation(radian, reinterpret_cast<RealVec3&>(vec));
    changedTransform = true;
  }


  void GameObject::translation(Vec3arg& vec) {
    auto& mat = reinterpret_cast<RealMat4&>(state->mat);
    mat *= RealMat4::translation(reinterpret_cast<RealVec3&>(vec));
    changedTransform = true;
  }
  
  
  void GameObject::scaling(Vec3arg& vec) {
    auto& mat = reinterpret_cast<RealMat4&>(state->mat);
    mat *= RealMat4::scaling(reinterpret_cast<RealVec3&>(vec));
    changedTransform = true;
  }


  void GameObject::getPosition(Vec3arg& vec) {
    state->mat.getPosition(vec);
  }
    
    
  void GameObject::getDirection(Vec3arg& vec) {
    state->mat.getDirection(vec);
  }


  void GameObject::onFrame(double sec) {
    logic->onFrame(sec);
  }


  void GameObject::bind(SoRef<asIScriptContext>& c) {
    logic->bindContext(c);
  }


  Renderable::Renderable(PrimitiveHandle& p) : priref(p) {
  }


  Renderable::~Renderable() {
    release();
  }


  Renderable::operator bool() {
    return static_cast<bool>(e);
  }


  void Renderable::release() {
    if (e) {
      using GM = bus::GraphManager;
      utils::Entity t = e;
      // Prevent PrimitiveHandle from being accidentally 
      // released without destroying the displayable object
      PrimitiveHandle ph = priref;
      bus::graphManager()->push(GM::Req([t, ph](GM* gm) {
        PrimitiveHandle pref = ph;
        singleton::getScreen().getScene()->remove(t);
        singleton::getEngine().getTransformManager().destroy(t);
        utils::EntityManager::get().destroy(t);
        singleton::getEngine().destroy(t);
      }));
    }
  }


  void Renderable::operator=(utils::Entity &&other) {
    release();
    e = other;
    auto &tm = singleton::getEngine().getTransformManager(); 
    tm.create(e);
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

