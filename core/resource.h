#pragma once
#include <memory>
#include <stdint.h>
#include <functional>
#include "core/fs.h"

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


  class Res {
  protected:
    static filament::Engine* engine;
  public:
    virtual ~Res() {};
    static void init(filament::Engine *e) {
      engine = e;
    }
  };


  class Primitive : public Res {
  public:
    typedef std::shared_ptr<Primitive> Ref;
    typedef filament::VertexBuffer VB;
    typedef filament::IndexBuffer IB;
    typedef filament::MaterialInstance MI;
    typedef void TargetBuilder(uint16_t index, VB*, IB*, MI*);

  private:
    filament::VertexBuffer** vb;
    filament::IndexBuffer** ib;
    filament::MaterialInstance** mi;
    const uint16_t bc;
    filament::Box* aabb;
    ModelData md;

  public:

    Primitive(uint16_t count);
    virtual ~Primitive();
    void set(uint16_t index, VB*, IB*);
    void set(uint16_t index, MI*);
    void merge(aiAABB*);
    // 调用之后 ModelData 为 NULL
    void set(ModelData&);
    uint16_t numMeshes();
    filament::Box& getAabb();
    /**
     * 在每一个顶点缓冲区上调用 TargetBuilder, 
     * 同时应该增加 Primitive 的引用 (比如 share_ptr).
     * VB & IB 一定不是NULL, MI 可能是 NULL
     */
    void to(std::function<TargetBuilder>);
  };


  Primitive::Ref build_3d_model(cfeg::Screen*, ModelData&);
  
}