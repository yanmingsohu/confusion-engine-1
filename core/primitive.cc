#include "filament/Engine.h"
#include "filament/VertexBuffer.h"
#include "filament/IndexBuffer.h"
#include "filament/Material.h"
#include "filament/MaterialInstance.h"
#include "filament/Box.h"

#include "core/resource.h"
#include "core/primitive.h"
#include "core/screen.h"
#include "core/singleton.h"
#include "core/log.h"
#include "assimp/scene.h"

namespace cfeg {
  
  using namespace filament;


  static filament::math::float3 from(aiVector3D &v) {
    return filament::math::float3(v.x, v.y, v.z);
  }


  static filament::Box from(aiAABB &ab) {
    return Box(from(ab.mMin), from(ab.mMax));
  }


  Primitive::~Primitive() {
    delete aabb;
    aabb = 0;

    auto& engine = singleton::getEngine();
    for (uint16_t i=0; i<bc; ++i) {
      if (vb[i]) engine.destroy(vb[i]);
      if (ib[i]) engine.destroy(ib[i]);
      if (mi[i]) engine.destroy(mi[i]);
    }
    delete[] vb;
    delete[] ib;
    delete[] mi;
    vb = 0;
    ib = 0;
    mi = 0;
  }


  Primitive::Primitive(uint16_t count, std::string& i) : bc(count), index(i) {
    aabb = new filament::Box;
    vb = new VertexBuffer*[bc];
    ib = new IndexBuffer*[bc];
    mi = new MaterialInstance*[bc];
    memset(vb, 0, sizeof(VertexBuffer*) * bc);
    memset(ib, 0, sizeof(IndexBuffer*) * bc);
    memset(mi, 0, sizeof(MaterialInstance*) * bc);
  }


  void Primitive::set(uint16_t i, VertexBuffer* svb, IndexBuffer* sib) {
    assert(vb[i] == 0 && "is used");
    assert(ib[i] == 0 && "is used");
    vb[i] = svb;
    ib[i] = sib;
  }


  void Primitive::set(uint16_t i, MaterialInstance* smi) {
    assert(mi[i] == 0 && "is used");
    mi[i] = smi;
  }


  void Primitive::set(ModelData& src) {
    md = std::move(src);
  }


  void Primitive::merge(aiAABB* other) {
    aabb->unionSelf(from(*other));
  }


  filament::Box& Primitive::getAabb() {
    return *aabb;
  }


  uint16_t Primitive::numMeshes() {
    return bc;
  }


  std::string Primitive::indexKey() {
    return index;
  }


  void Primitive::to(TargetBuilder cb) {
    for (uint16_t i=0; i<bc; ++i) {
      if (vb[i] && ib[i]) {
        cb(i, vb[i], ib[i], mi[i]);
      }
    }
  }

}