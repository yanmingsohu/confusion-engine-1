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
#include "filament/Texture.h"
#include "filament/TextureSampler.h"
#include "utils/Entity.h"
#include "utils/EntityManager.h"

#include <filesystem>
#include "stb_image.h"
#include "assimp/scene.h"

#include "core/config.h"
#include "core/screen.h"
#include "core/resource.h"
#include "core/singleton.h"
#include "core/primitive/primitive.h"
#include "core/log.h"

using namespace filament;

namespace cfeg {

  typedef cfeg::Screen Scr;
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
        snprintf(msg, sizeof(msg), "%f", *static_cast<float*>(d));
        break;
      case aiPTI_Double:
        snprintf(msg, sizeof(msg), "%lf", *static_cast<double*>(d));
        break;
      case aiPTI_String:
        return static_cast<aiString*>(d)->C_Str();
      case aiPTI_Integer:
        snprintf(msg, sizeof(msg), "%d", *static_cast<int32_t*>(d));
        break;
      case aiPTI_Buffer:
        snprintf(msg, sizeof(msg), "[ %x %x %x %x %x ...]", p->mData[0], 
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
        snprintf(msg, sizeof(msg), "%d", *static_cast<int32_t*>(e.mData));
        break;
      case AI_UINT64:
        snprintf(msg, sizeof(msg), "%lld", *static_cast<uint64_t*>(e.mData));
        break;
      case AI_FLOAT:
        snprintf(msg, sizeof(msg), "%f", *static_cast<float*>(e.mData));
        break;
      case AI_DOUBLE:
        snprintf(msg, sizeof(msg), "%lf", *static_cast<double*>(e.mData));
        break;
      case AI_INT64:
        snprintf(msg, sizeof(msg), "%lld", *static_cast<int64_t*>(e.mData));
        break;
      case AI_UINT32:
        snprintf(msg, sizeof(msg), "%ld", *static_cast<uint32_t*>(e.mData));
        break;

      case AI_AISTRING:
        return static_cast<aiString*>(e.mData)->C_Str();
        break;
      case AI_AIVECTOR3D: {
        auto v = static_cast<aiVector3D*>(e.mData);
        snprintf(msg, sizeof(msg), "v(%f %f %f)", v->x, v->y, v->z);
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
          Warn("Unknow sharp vertext index count");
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


  class AutoIndent {
  private:
    std::stringstream& log;
    int sp;
    char t[255];
    int osp;

  public:
    AutoIndent(std::stringstream& s) : log(s), sp(0), osp(sizeof(t)-2) {
      memset(t, ' ', sizeof(t));
      t[0] = '\n';
      t[osp+1] = 0;
    }
    const char* end() {
      if (osp != sp) {
        if (sp >= sizeof(t)-1) return "\n";
        t[osp+1] = ' ';
        t[sp+1] = 0;
        osp = sp;
      }
      return t;
    }
    AutoIndent& operator++(int) {
      sp += 2;
      return *this;
    }
    AutoIndent& operator--(int) {
      sp -= 2;
      if (sp < 0) sp = 0;
      return *this;
    }
    std::stringstream& operator++() {
       sp += 2;
       log << end();
       return log;
    }
    std::stringstream& operator--() {
       sp -= 2;
       if (sp < 0) sp = 0;
       log << end();
       return log;
    }
    std::stringstream& operator*() {
      log << end();
      return log;
    }

    class Scope {
      AutoIndent& a;
    public:
      Scope(AutoIndent& b) : a(b) {
        a++;
      }
      ~Scope() {
        a--;
      }
    };
  };


  class ConvertBuilder {
  private:
    filament::Engine& engine;
    MaterialFactory &mf;
    ModelData &md;
    
    std::stringstream buf;
    AutoIndent log;
    Primitive::Ref pri;
    std::string filename;
    std::string tpath;

  public:
    ConvertBuilder(ModelData& m, std::string& fn) 
      : engine(singleton::getEngine())
      , mf(singleton::getMaterialFactory())
      , filename(fn)
      , md(m)
      , pri(std::make_unique<Primitive>(m->mNumMeshes, fn))
      , log(buf)
      , tpath(std::filesystem::path(fn).parent_path().string())
    {
    }

    Primitive::Ref&& release() {
      // Debug("Primitive: \n{}", buf.str());
      auto &fs = singleton::getFilesystem();
      if (!fs.isReadonly()) {
        std::filesystem::path file(filename +".info.txt");
        auto outpath = tpath +"/"+ file.filename().string();
        fs.writeFile(outpath, buf.str());
      }

      pri->hold(md);
      return std::move(pri);
    }

    void bind_texture(MaterialInstance* mat, aiMaterial *aimat);

    void build_mesh(const int mindex);
    void build_material(const int index);
    void build_primitive();

    void print_header();
    void print_textures();
    void print_materials();
    void print_meta_data();
    void print_animations();
  };


  void ConvertBuilder::print_header() {
    *log 
      << "3D Module from:" << filename
      << ", Anim:" << md->mNumAnimations
      << ", Light:" << md->mNumLights
      << ", Camera:" << md->mNumCameras
      << ", Skeleton:" << md->mNumSkeletons;
    log++;
  }


  void ConvertBuilder::build_mesh(const int mindex) {
    aiMesh* m = md->mMeshes[mindex];
    int _bufIndex = 0;
    int normalBufIndex = -1;
    int colorBufIndex = -1;
    int tcBufIndex = -1;
    int faceBufIndex = -1;
    int verticesBufIndex = -1;

    int16_t i=0;

    *log 
      << "Build Mesh(" << mindex << ") `" << m->mName.C_Str() << "`"
      << ", Vertices:" << m->mNumVertices
      << ", Faces:" << m->mNumFaces
      << ", Bones:" << m->mNumBones
      << ", Anim:" << m->mNumAnimMeshes;

    AutoIndent::Scope _stitle(log);
    *log << "Material Index <" << m->mMaterialIndex << '>';
    
    auto vbb = VertexBuffer::Builder().vertexCount(m->mNumVertices);

    if (m->mNormals) {
      AutoIndent::Scope _sitem(log);
      *log << "Normals ";
      normalBufIndex = _bufIndex++;
      vbb.attribute(VertexAttribute::TANGENTS, normalBufIndex, 
          VertexBuffer::AttributeType::FLOAT3, 0, 0);
    }

    if (m->mColors[0]) {
      AutoIndent::Scope _sitem(log);
      *log << "Colors " << flag(m->mColors, AI_MAX_NUMBER_OF_COLOR_SETS);
      colorBufIndex = _bufIndex++;
      vbb.attribute(VertexAttribute::COLOR, colorBufIndex, 
          VertexBuffer::AttributeType::FLOAT4, 0, 0);
    }

    if (m->mTextureCoords[0]) {
      AutoIndent::Scope _sitem(log);
      *log << "Texture Coords";
      tcBufIndex = _bufIndex++;
      vbb.attribute(VertexAttribute::UV0, tcBufIndex, 
          VertexBuffer::AttributeType::FLOAT3, 0, 0);
    }

    if (m->mVertices) {
      verticesBufIndex = _bufIndex++;
      vbb.attribute(VertexAttribute::POSITION, verticesBufIndex, 
          VertexBuffer::AttributeType::FLOAT3, 0, 0);
    }

    auto vb = vbb.bufferCount(_bufIndex).build(engine);

    if (m->mNormals) {
      vb->setBufferAt(engine, normalBufIndex,
        VertexBuffer::BufferDescriptor(
          m->mNormals, sizeof(aiVector3D) * m->mNumVertices, nullptr));
    }

    if (m->mColors[0]) {
      vb->setBufferAt(engine, colorBufIndex,
        VertexBuffer::BufferDescriptor(
          m->mColors[0], sizeof(aiColor4D) * m->mNumVertices, nullptr));
    }

    if (m->mTextureCoords[0]) {
      vb->setBufferAt(engine, tcBufIndex,
        VertexBuffer::BufferDescriptor(
          m->mTextureCoords[0], sizeof(aiVector3D) * m->mNumVertices, nullptr));
    }

    if (m->mVertices) {
      vb->setBufferAt(engine, verticesBufIndex,
        VertexBuffer::BufferDescriptor(
          m->mVertices, sizeof(aiVector3D) * m->mNumVertices, nullptr));
    }

    auto ib = IndexBuffer::Builder()
            .indexCount(m->mNumFaces * 3)
            .bufferType(IndexBuffer::IndexType::USHORT)
            .build(engine);

    if (m->mFaces) {
      VertexIndex *indexBuf = new VertexIndex[m->mNumFaces];
      for (int i=0; i< m->mNumFaces; ++i) {
        indexBuf[i].set(m->mFaces[i]);
      }
      
      ib->setBuffer(engine,
        IndexBuffer::BufferDescriptor(
          indexBuf, sizeof(VertexIndex) * m->mNumFaces, deleteArray));
    }

    pri->set(mindex, vb, ib);
    pri->merge(&m->mAABB);
  }


  void ConvertBuilder::print_textures() {
    *log << "Textures";
    // if (s->GetEmbeddedTexture()) {
    //   Debug("    (Embedded)");
    // }

    for (int i=0; i< md->mNumTextures; ++i) {
      AutoIndent::Scope _mt(log);
      aiTexture *t = md->mTextures[i];
      *log 
        << i << ") " << t->mFilename.C_Str()
        << " - " << t->achFormatHint << ", "
        <<  t->mWidth << 'x' << t->mHeight;
    }
  }


  void ConvertBuilder::print_materials() {
    *log << "Materials";
    for (int i=0; i< md->mNumMaterials; ++i) {
      AutoIndent::Scope _mt(log);
      aiMaterial *m = md->mMaterials[i];
      *log << i << ") "<< m->GetName().C_Str();

      for (int j=0; j< m->mNumProperties; ++j) {
        AutoIndent::Scope _prop(log);
        aiMaterialProperty *p = m->mProperties[j];
        *log 
          << "- "<< p->mKey.C_Str() 
          << '(' << p->mDataLength << ") = " << stringify(p);
      }
    }
    // aiGetMaterialTexture()
  }


  static void free_image(void *buf, size_t size, void *user) {
    stbi_image_free(buf);
  }


  void ConvertBuilder::bind_texture(MaterialInstance* mat, aiMaterial *aimat) {
    using Tex = filament::Texture;

    aiString path;
    if (aimat->GetTexture(aiTextureType::aiTextureType_DIFFUSE, 0, &path)) {
      Warn("No texture in material `{}`", aimat->GetName().C_Str());
      Warn("  On Model {}", filename);
      return;
    }

    std::string texpath = tpath +"/"+ path.C_Str();
    FixBuffer texbuf;
    if (!singleton::getFilesystem().readFile(texpath, texbuf)) {
      Error("The texture {} could not be loaded", texpath);
      Error("  On Model {}", filename);
      return;
    }

    int w, h, n;
    std::unique_ptr<stbi_uc> data(
      stbi_load_from_memory((stbi_uc*)*texbuf, texbuf.size(), &w, &h, &n, 0)
    );
    if (!data) {
      Error("The texture {} could not be build", texpath);
      Error("  On Model {}", filename);
      return;
    }

    Tex::Format format;
    Tex::InternalFormat iformat;
    switch (n) {
      case 4: format = Tex::Format::RGBA; 
        iformat = Tex::InternalFormat::RGBA8; break;
      case 3: format = Tex::Format::RGB; 
        iformat = Tex::InternalFormat::RGB8; break;
      case 2: format = Tex::Format::RG; 
        iformat = Tex::InternalFormat::RG8; break;
      case 1: format = Tex::Format::R;
        iformat = Tex::InternalFormat::R8; break;
      default:
        Error("Unknow texture format {}", n);
        Error("  On Model {}", filename);
        return;
    }

    Tex::PixelBufferDescriptor buffer(data.release(), size_t(w * h * n),
               format, Tex::Type::UBYTE, free_image);

    auto tex = Tex::Builder()
              .width(uint32_t(w))
              .height(uint32_t(h))
              .levels(1)
              .sampler(Tex::Sampler::SAMPLER_2D)
              .format(iformat)
              .build(engine);

    tex->setImage(engine, 0, std::move(buffer));

    using MinFilter = TextureSampler::MinFilter;
    using MagFilter = TextureSampler::MagFilter;
    TextureSampler sampler(MinFilter::LINEAR, MagFilter::LINEAR);

    mat->setParameter("albedo", tex, sampler);
  }


  void ConvertBuilder::build_material(const int index) {
    auto m = md->mMeshes[index];
    aiMaterial *aimat = md->mMaterials[ m->mMaterialIndex ];

    // auto mat = mf.getMat(name, true);
    auto mat = mf.getMat("bakedTexture", true);

    if (mat) {
      bind_texture(mat, aimat);
      pri->set(index, mat);
    } else {
      Warn("Build material cannot bind material '{}'", aimat->GetName().C_Str());
    }
  }


  void ConvertBuilder::build_primitive() {
    for (int i=0; i< md->mNumMeshes; ++i) {
      build_mesh(i);
      build_material(i);
    }
  }


  void ConvertBuilder::print_meta_data() {
    *log << "Meta Data";
    aiMetadata *amd = md->mMetaData;
    for (int i=0; i< amd->mNumProperties; ++i) {
      AutoIndent::Scope item(log);
      *log
        << i << ") " << amd->mKeys[i].C_Str()
        << ", " << stringify(amd->mValues[i]);
    }
  }


  void ConvertBuilder::print_animations() {
    *log << "Animations";
    for (int i=0; i< md->mNumAnimations; ++i) {
      aiAnimation* ani = md->mAnimations[i];
      AutoIndent::Scope title(log);
      *log
        << i << ") " << ani->mName.C_Str()
        << ", Duration:" << ani->mDuration
        << ", Ticks:" << ani->mTicksPerSecond << "/sec";
      
      AutoIndent::Scope subtitle(log);
      *log << "aiNodeAnim ->";
      for (int c=0; c < ani->mNumChannels; ++c) {
        AutoIndent::Scope item(log);
        aiNodeAnim* ch = ani->mChannels[c];
        *log << c << "] " << ch->mNodeName.C_Str();
      }

      *log << "aiMeshAnim ->";
      for (int m=0; m < ani->mNumMeshChannels; ++m) {
        AutoIndent::Scope item(log);
        aiMeshAnim* mesh = ani->mMeshChannels[m];
        *log << m << "] " << mesh->mName.C_Str();
      }

      *log << "aiMeshMorphAnim ->";
      for (int m=0; m < ani->mNumMorphMeshChannels; ++m) {
        AutoIndent::Scope item(log);
        aiMeshMorphAnim* morph = ani->mMorphMeshChannels[m];
        *log << m << "] " << morph->mName.C_Str();
      }
    }
  }


  Primitive::Ref build_3d_model(ModelData &s, std::string &key) {
    ConvertBuilder cbuild(s, key);

    cbuild.print_header();
    cbuild.print_meta_data();
    cbuild.print_textures();
    cbuild.print_materials();
    cbuild.print_animations();
    cbuild.build_primitive();

    return cbuild.release();
  }


  utils::Entity Primitive::buildRenderable() {
    RenderableManager::Builder rb(numMeshes());
    to([&](uint16_t index, Primitive::VB* vb, Primitive::IB* ib, Primitive::MI* mi){
      rb.geometry(index, backend::PrimitiveType::TRIANGLES, vb, ib);
      if (mi) {
        rb.material(index, mi);
      }
    });

    auto &engine = singleton::getEngine();
    utils::Entity renderable = utils::EntityManager::get().create();
    rb.boundingBox(getAabb())
      .culling(false)
      .receiveShadows(false)
      .castShadows(false)
      .build(engine, renderable);
    return renderable;
  }

} // cfeg END