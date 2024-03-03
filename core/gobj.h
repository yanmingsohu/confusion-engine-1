#pragma once
#include "core/config.h"
#include "core/primitive.h"
#include <memory>

namespace cfeg {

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


  class GameObject {
  private:
    StatePool::Handle state;
    Primitive::Ref primitive;

  public:
    GameObject();
    virtual ~GameObject();
    int test(int,int);
  };

  using HGameObject = std::shared_ptr<GameObject>;

  HGameObject createGameObject();

}