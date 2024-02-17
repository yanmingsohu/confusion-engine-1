#pragma once
#include <memory>
#include <stdint.h>
#include "core/fs.h"

struct aiScene;
struct aiAABB;


namespace filament {
  class Engine;
  class VertexBuffer;
  class IndexBuffer;
  class Box;
  class RenderableManager;
}


namespace cfeg {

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
    typedef void TargetBuilder(uint16_t index, VB*, IB*);

  private:
    filament::VertexBuffer** vb;
    filament::IndexBuffer** ib;
    const uint16_t bc;
    filament::Box* aabb;
    ModelData ais;

  public:

    Primitive(uint16_t count);
    virtual ~Primitive();
    void set(uint16_t index, VB*, IB*);
    void merge(aiAABB*);
    filament::Box& getAabb();
    /**
     * 在每一个顶点缓冲区上调用 TargetBuilder, 
     * 同时应该增加 Primitive 的引用 (比如 share_ptr).
     */
    void to(TargetBuilder);
  };

}