#include "core/screen.h"
#include "assimp/scene.h"
#include "spdlog/spdlog.h"
#include "core/resource.h"

#include "filament/FilamentAPI.h"
#include "filament/Engine.h"
#include "filament/SwapChain.h"
#include "filament/Renderer.h"
#include "filament/RenderableManager.h"
#include "filament/View.h"
#include "filament/Viewport.h"
#include "filament/Scene.h"
#include "filament/VertexBuffer.h"
#include "filament/IndexBuffer.h"
#include "filament/Material.h"
#include "filament/MaterialInstance.h"
#include "filament/Camera.h"
#include "filament/Skybox.h"
#include "filament/Box.h"
#include "utils/Entity.h"
#include "utils/EntityManager.h"

using namespace filament;

namespace cfeg {
namespace bus {

  #define LOG  spdlog::info

  typedef cfeg::Screen Tar;
  typedef filament::RenderableManager::Builder Rmb;


  static backend::PrimitiveType ttype(const unsigned int at) {
    switch (static_cast<aiPrimitiveType>(at)) {
      case aiPrimitiveType_POINT:
        return backend::PrimitiveType::POINTS;
      case aiPrimitiveType_LINE:
        return backend::PrimitiveType::LINES;
      case aiPrimitiveType_TRIANGLE:
        return backend::PrimitiveType::TRIANGLES;

      case aiPrimitiveType_POLYGON:
      case aiPrimitiveType_NGONEncodingFlag:
      default:
        return backend::PrimitiveType::POINTS;
    }
  }

  
  static const char* stringify(aiMaterialProperty *p) {
    static char msg[255] = "";
    void* d = static_cast<void*>(p->mData);

    switch (p->mType) {
      case aiPTI_Float:
        sprintf(msg, "%f", *static_cast<float*>(d));
        break;
      case aiPTI_Double:
        sprintf(msg, "%lf", *static_cast<double*>(d));
        break;
      case aiPTI_String:
        return static_cast<aiString*>(d)->C_Str();
      case aiPTI_Integer:
        sprintf(msg, "%d", *static_cast<int32_t*>(d));
        break;
      case aiPTI_Buffer:
        sprintf(msg, "[ %d %d %d %d %d ...]", p->mData[0], 
          p->mData[1], p->mData[2], p->mData[3], p->mData[4]);
        break;
    }
    return msg;
  }


  static const char* stringify(aiMetadataEntry &e) {
    static char msg[255] = "";
    switch (e.mType) {
      case AI_BOOL:
        return e.mType ? "True" : "False";
      case AI_INT32:
        sprintf(msg, "%d", *static_cast<int32_t*>(e.mData));
        break;
      case AI_UINT64:
        sprintf(msg, "%lld", *static_cast<uint64_t*>(e.mData));
        break;
      case AI_FLOAT:
        sprintf(msg, "%f", *static_cast<float*>(e.mData));
        break;
      case AI_DOUBLE:
        sprintf(msg, "%lf", *static_cast<double*>(e.mData));
        break;
      case AI_INT64:
        sprintf(msg, "%lld", *static_cast<int64_t*>(e.mData));
        break;
      case AI_UINT32:
        sprintf(msg, "%ld", *static_cast<uint32_t*>(e.mData));
        break;

      case AI_AISTRING:
        return static_cast<aiString*>(e.mData)->C_Str();
        break;
      case AI_AIVECTOR3D: {
        auto v = static_cast<aiVector3D*>(e.mData);
        sprintf(msg, "v(%f %f %f)", v->x, v->y, v->z);
        break;
      }
      case AI_AIMETADATA:
        return "MetaData";
      case AI_META_MAX:
        return "MAX";
    }
    return msg;
  }


  struct VertexIndex {
    uint16_t a, b, c;

    void set(const aiFace& f) {
      switch (f.mNumIndices) {
        case 1:
          a = b = c = f.mIndices[0];
          break;

        case 2:
          a = b = f.mIndices[0];
          c = f.mIndices[1];
          break;

        default:
          spdlog::warn("Unknow sharp vertext index count");
        case 3:
          a = f.mIndices[0];
          b = f.mIndices[1];
          c = f.mIndices[2];
          break;
      }
    }
  };


  static void deleteArray(void* buffer, size_t size, void* user) {
    delete [] buffer;
  }


  static filament::math::float3 from(aiVector3D &v) {
    return filament::math::float3(v.x, v.y, v.z);
  }


  static filament::Box from(aiAABB &ab) {
    return Box(from(ab.mMin), from(ab.mMax));
  }


  template<class T>
  static std::string flag(T *p, const int len) {
    std::string f;
    for (int j=0; j<len; ++j) {
      if (p[j]) {
        f += '[';
        f += std::to_string(j);
        f += "] ";
      } else {
        f += std::to_string(j);
        f += ' ';
      }
    }
    return f;
  }


  static void build_mesh(Tar *t, aiMesh* m, Rmb& rb, const int mindex, Box& aabb) {
    auto *engine = t->getEngine();
    auto vbb = VertexBuffer::Builder().vertexCount(m->mNumVertices);
    int _bufIndex = 0;
    int normalBufIndex = -1;
    int colorBufIndex = -1;
    int tcBufIndex = -1;
    int faceBufIndex = -1;
    int verticesBufIndex = -1;

    int16_t i=0;

    LOG("  Build Mesh({}) `{}`, Vertices:{}, Faces:{}, Bones:{}, Anim:{}", 
      mindex, m->mName.C_Str(), m->mNumVertices, m->mNumFaces, 
      m->mNumBones, m->mNumAnimMeshes);
    LOG("    Material Index <{}>", m->mMaterialIndex);
    
    if (m->mNormals) {
      LOG("    Normals");
      normalBufIndex = _bufIndex++;
      vbb.attribute(VertexAttribute::TANGENTS, normalBufIndex, 
          VertexBuffer::AttributeType::FLOAT3, 0, 0);
    }

    if (m->mColors[0]) {
      LOG("    Colors {}", flag(m->mColors, AI_MAX_NUMBER_OF_COLOR_SETS));
      colorBufIndex = _bufIndex++;
      vbb.attribute(VertexAttribute::COLOR, colorBufIndex, 
          VertexBuffer::AttributeType::FLOAT4, 0, 0);
    }

    if (m->mTextureCoords[0]) {
      LOG("    Texture Coords");
      tcBufIndex = _bufIndex++;
      vbb.attribute(VertexAttribute::UV0, tcBufIndex, 
          VertexBuffer::AttributeType::FLOAT3, 0, 0);
    }

    if (m->mVertices) {
      verticesBufIndex = _bufIndex++;
      vbb.attribute(VertexAttribute::POSITION, verticesBufIndex, 
          VertexBuffer::AttributeType::FLOAT3, 0, 0);
    }

    auto vb = vbb.bufferCount(_bufIndex).build(*engine);

    if (m->mNormals) {
      vb->setBufferAt(*engine, normalBufIndex,
        VertexBuffer::BufferDescriptor(
          m->mNormals, sizeof(aiVector3D) * m->mNumVertices, nullptr));
    }

    if (m->mColors[0]) {
      vb->setBufferAt(*engine, colorBufIndex,
        VertexBuffer::BufferDescriptor(
          m->mColors[0], sizeof(aiColor4D) * m->mNumVertices, nullptr));
    }

    if (m->mTextureCoords[0]) {
      vb->setBufferAt(*engine, tcBufIndex,
        VertexBuffer::BufferDescriptor(
          m->mTextureCoords[0], sizeof(aiVector3D) * m->mNumVertices, nullptr));
    }

    if (m->mVertices) {
      vb->setBufferAt(*engine, verticesBufIndex,
        VertexBuffer::BufferDescriptor(
          m->mVertices, sizeof(aiVector3D) * m->mNumVertices, nullptr));
    }

    auto ib = IndexBuffer::Builder()
            .indexCount(m->mNumFaces * 3)
            .bufferType(IndexBuffer::IndexType::USHORT)
            .build(*engine);

    if (m->mFaces) {
      VertexIndex *indexBuf = new VertexIndex[m->mNumFaces];
      for (int i=0; i< m->mNumFaces; ++i) {
        indexBuf[i].set(m->mFaces[i]);
      }
      
      ib->setBuffer(*engine,
        IndexBuffer::BufferDescriptor(
          indexBuf, sizeof(VertexIndex) * m->mNumFaces, deleteArray));
    }

    rb.geometry(mindex, backend::PrimitiveType::TRIANGLES, vb, ib);
    aabb.unionSelf(from(m->mAABB));
  }


  static void print_textures(Tar *t, ModelData &s, Rmb& rb) {
    LOG("  Textures");
    // if (s->GetEmbeddedTexture()) {
    //   LOG("    (Embedded)");
    // }

    for (int i=0; i< s->mNumTextures; ++i) {
      aiTexture *t = s->mTextures[i];
      LOG("    {}) {} - {} {}x{}", i, t->mFilename.C_Str(), 
        t->achFormatHint, t->mWidth, t->mHeight);
    }
  }


  static void print_materials(Tar *t, ModelData &s, Rmb& rb) {
    LOG("  Materials");
    for (int i=0; i< s->mNumMaterials; ++i) {
      aiMaterial *m = s->mMaterials[i];
      LOG("    {}) {}", i, m->GetName().C_Str());

      for (int j=0; j< m->mNumProperties; ++j) {
        aiMaterialProperty *p = m->mProperties[j];
        LOG("      - {}({}) = {}", 
          p->mKey.C_Str(), p->mDataLength, stringify(p));
      }
    }
  }


  static void build_meshs(Tar *t, ModelData &s, Rmb& rb, Box& aabb) {
    for (int i=0; i< s->mNumMeshes; ++i) {
      auto m = s->mMeshes[i];
      build_mesh(t, m, rb, i, aabb);
      
      aiMaterial *aimat = s->mMaterials[ m->mMaterialIndex ];
      auto mat = t->getMat(aimat->GetName().C_Str());
      if (mat) {
        rb.material(i, mat);
      } else {
        LOG("    Cannot bind material '{}'", aimat->GetName().C_Str());
      }
    }
  }


  static void print_meta_data(aiMetadata *md) {
    LOG("  Meta Data");
    for (int i=0; i< md->mNumProperties; ++i) {
      LOG("    {}) {} = {}", i, md->mKeys[i].C_Str(), stringify(md->mValues[i]));
    }
  }


  //TODO: release object.
  void build_3d_module(Tar *t, ModelData &s) {
    LOG("3D Module `{}`, Anim:{}, Light:{}, Camera:{}, Skeleton:{}", 
      s->mName.C_Str(), s->mNumAnimations, s->mNumLights, s->mNumCameras,
      s->mNumSkeletons);

    Primitive::Ref pri(new Primitive(s->mNumMeshes));
    Box aabb;
    auto *engine = t->getEngine();
    RenderableManager::Builder rb(s->mNumMeshes);

    print_meta_data(s->mMetaData);
    print_textures(t, s, rb);
    print_materials(t, s, rb);
    build_meshs(t, s, rb, aabb);

    utils::Entity renderable = utils::EntityManager::get().create();
    rb.boundingBox(aabb)
      .culling(false)
      .receiveShadows(false)
      .castShadows(false)
      .build(*engine, renderable);
    t->getScene()->addEntity(renderable);
  }

} // bus END

  filament::Engine* Res::engine = 0;


  Primitive::~Primitive() {
    delete aabb;
    aabb = 0;

    for (uint16_t i=0; i<bc; ++i) {
      if (vb[i]) engine->destroy(vb[i]);
      if (ib[i]) engine->destroy(ib[i]);
    }
    delete[] vb;
    delete[] ib;
    vb = 0;
    ib = 0;
  }


  Primitive::Primitive(uint16_t count) : bc(count) {
    aabb = new filament::Box;
    vb = new VertexBuffer*[bc];
    ib = new IndexBuffer*[bc];
    memset(vb, 0, sizeof(VertexBuffer*) * bc);
    memset(ib, 0, sizeof(IndexBuffer*) * bc);
  }


  void Primitive::set(uint16_t i, VertexBuffer* svb, IndexBuffer* sib) {
    assert(vb[i] == 0 && "is used");
    assert(ib[i] == 0 && "is used");
    vb[i] = svb;
    ib[i] = sib;
  }


  void Primitive::merge(aiAABB* other) {
    aabb->unionSelf(bus::from(*other));
  }


  filament::Box& Primitive::getAabb() {
    return *aabb;
  }


  void Primitive::to(TargetBuilder cb) {
    for (uint16_t i=0; i<bc; ++i) {
      if (vb[i] && ib[i]) {
        cb(i, vb[i], ib[i]);
      }
    }
  }

} // cfeg END