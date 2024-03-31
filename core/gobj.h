#pragma once
#include "core/config.h"
#include "core/primitive.h"
#include "core/types.h"
#include "core/frame.h"
#include "core/script/ref.h"
#include "utils/Entity.h"
#include "filament/TransformManager.h"
#include <memory>

class asIScriptContext;

namespace cfeg {

  using RealNum = double;
  using Mat4 = Mat44<RealNum>;
  using Vec3arg = Vec3<RealNum>;
  class Screen;
  class GameLogicProxy;


  struct ObjState {
    Vec4d loc;
    Vec4d dir;
    Mat4 mat;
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
    filament::TransformManager::Instance trans;
    ~Renderable();
    void operator=(utils::Entity &&other);
    void addtoScreen();
    void removeScreen();
    bool isNull();
    void release();
  };


  class GameObject : public IFrame {
  public:
    using PrimitiveHandle = Primitive::Cache::Handle;
    using Logic = std::unique_ptr<GameLogicProxy>;

  private:
    StatePool::Handle state;
    // std::unique_ptr<ObjState> state;
    PrimitiveHandle primitive;
    Renderable renderable;
    Logic logic;
    const ObjID id;

  public:
    GameObject(PrimitiveHandle, ObjID, Logic&&);
    virtual ~GameObject();

    void show();
    void hide();
    ObjID getId();
    void rotation(RealNum radian, Vec3arg&);
    void translation(Vec3arg&);
    void scaling(Vec3arg&);

    void onFrame(double);
    void bind(SoRef<asIScriptContext>&);
    void updateTransform(filament::TransformManager& tm);
    // 在显示线程中调用
    void buildRenderable();
  };

  using HGameObject = std::shared_ptr<GameObject>;

  HGameObject createGameObject(
    GameObject::PrimitiveHandle, GameObject::Logic&&, ObjID);

}