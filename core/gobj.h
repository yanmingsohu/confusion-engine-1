#pragma once
#include "core/config.h"
#include "core/primitive.h"
#include "utils/Entity.h"
#include <memory>

namespace cfeg {

  class Screen;

  template<class T> struct Vec4 {
    T x;
    T y;
    T z;
    T w;
  };

  using Vec4d = Vec4<double>;


  struct ObjState {
    Vec4d loc;
    Vec4d dir;
    double speed;
    // 测量速度的最后时间(秒)
    double speed_time;
    // 负值表示正在减速
    double acceleration;
  };
  
  using StatePool = ObjectPool<ObjState>;
  using ObjID = uint32_t;


  struct Renderable {
    utils::Entity e;
    ~Renderable();
    void operator=(utils::Entity &&other);
    void addto(Screen*);
    void remove(Screen*);
    bool isNull();
  };


  class GameObject {
  public:
    using PrimitiveHandle = Primitive::Cache::Handle;

  private:
    StatePool::Handle state;
    PrimitiveHandle primitive;
    Renderable renderable;
    Screen* screen;
    const ObjID id;

  public:
    GameObject(PrimitiveHandle, ObjID);
    virtual ~GameObject();
    void show();
    void hide();
    void bind(Screen*);
  };

  using HGameObject = std::shared_ptr<GameObject>;

  HGameObject createGameObject(GameObject::PrimitiveHandle h, ObjID);

}