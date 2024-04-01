#pragma once
#include <memory>
#include <stdint.h>
#include <functional>
#include <string>
#include <cassert>
#include <vector>

#include "utils/Entity.h"
#include "core/resource.h"

struct aiScene;
struct aiAABB;


namespace filament {
  class Engine;
  class VertexBuffer;
  class IndexBuffer;
  class Box;
  class RenderableManager;
  class MaterialInstance;
}


namespace cfeg {

  class Screen;
  class MaterialFactory;
  
  
  class Primitive : public Res {
  public:
    using Ref = std::unique_ptr<Primitive>;
    using VB = filament::VertexBuffer;
    using IB = filament::IndexBuffer;
    using MI = filament::MaterialInstance;
    using TargetBuilder = std::function<void(uint16_t index, VB*, IB*, MI*)>;
    using Cache = ResCache<Primitive>;

  private:
    VB** vb;
    IB** ib;
    MI** mi;
    const uint16_t bc;
    const std::string index;
    filament::Box* aabb;
    ModelData md;

  public:

    Primitive(uint16_t count, std::string& _index);
    virtual ~Primitive();
    void set(uint16_t index, VB*, IB*);
    void set(uint16_t index, MI*);
    void merge(aiAABB*);
    // 调用之后 ModelData 为 NULL
    void set(ModelData&);
    uint16_t numMeshes();
    filament::Box& getAabb();
    std::string indexKey();
    /**
     * 在每一个顶点缓冲区上调用 TargetBuilder, 
     * 同时应该增加 Primitive 的引用 (比如 share_ptr).
     * VB & IB 一定不是NULL, MI 可能是 NULL
     */
    void to(TargetBuilder);
    /**
     * 用模型数据构建可显示实体(在指定的屏幕上).
     */
    utils::Entity buildRenderable();
  };


  Primitive::Ref build_3d_model(ModelData&, std::string&);
  std::string show_attributes(filament::MaterialInstance *m);

}