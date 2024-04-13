#include "filament/Engine.h"
#include "filament/VertexBuffer.h"
#include "filament/IndexBuffer.h"
#include "filament/Material.h"
#include "filament/MaterialInstance.h"
#include "filament/Box.h"
#include "filament/MaterialEnums.h"

#include "core/primitive/primitive.h"
#include "core/singleton.h"
#include "core/log.h"
#include "assimp/scene.h"
#include <sstream>

namespace cfeg {
  
  using namespace filament;


  static filament::math::float3 from(aiVector3D &v) {
    return filament::math::float3(v.x, v.y, v.z);
  }


  static filament::Box from(aiAABB &ab) {
    // return filament::Box(from(ab.mMin), from(ab.mMax));
    return filament::Box().set(from(ab.mMin), from(ab.mMax));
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


  void Primitive::hold(ModelData& src) {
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


  std::string show_attributes(Primitive::MI *m) {
    using P = filament::Property;
    const auto bitset = m->getMaterial()->getRequiredAttributes();
    std::stringstream buf;

    #define MP(n) \
      if (bitset.getBitsAt(static_cast<uint8_t>(P::n))) \
      buf << #n

    buf << m->getName();
    buf << "{";
    MP(BASE_COLOR);
    MP(ROUGHNESS);
    MP(METALLIC);
    MP(REFLECTANCE);
    MP(AMBIENT_OCCLUSION);
    MP(CLEAR_COAT);
    MP(CLEAR_COAT_ROUGHNESS);
    MP(CLEAR_COAT_NORMAL);
    MP(ANISOTROPY);
    MP(ANISOTROPY_DIRECTION);
    MP(THICKNESS);
    MP(SUBSURFACE_POWER);
    MP(SUBSURFACE_COLOR);
    MP(SHEEN_COLOR);
    MP(SHEEN_ROUGHNESS);
    MP(SPECULAR_COLOR);
    MP(GLOSSINESS);
    MP(EMISSIVE);
    MP(NORMAL);
    MP(POST_LIGHTING_COLOR);
    MP(CLIP_SPACE_TRANSFORM);
    MP(ABSORPTION);
    MP(TRANSMISSION);
    MP(IOR);
    MP(MICRO_THICKNESS);
    MP(BENT_NORMAL);
    buf << "}";
    return buf.str();
  }

}