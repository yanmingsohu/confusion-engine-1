#include "core/primitive/material.h"
#include "core/singleton.h"
#include "core/screen.h"
#include "core/log.h"
#include "core/fs.h"

#include "filament/Material.h"
#include "filament/MaterialInstance.h"
#include "filament/Engine.h"
#include "filament/Texture.h"
#include "filament/TextureSampler.h"

#include "stb_image.h"
#include "assimp/scene.h"

namespace cfeg {

  static void free_image(void *buf, size_t size, void *user) {
    stbi_image_free(buf);
  }


  void MaterialBinding::release_texture(filament::Texture* t) {
    singleton::getEngine().destroy(t);
  }

  
  MaterialBinding::MaterialBinding(aiMaterial* a, std::string base) 
  : amat(a)
  , basedir(base)
  , name(a->GetName().C_Str())
  {
  }


  MaterialBinding::~MaterialBinding() {
    amat = 0;
    if (fmat) {
      Warn("Created material but not used.");
      singleton::getEngine().destroy(fmat);
      fmat = 0;
    }
  }
  
  
  filament::MaterialInstance* MaterialBinding::release() {
    filament::MaterialInstance* ret = fmat;
    fmat = 0;
    return ret;
  }


  bool MaterialBinding::findMaterial(std::string name) {
    if (fmat) {
      Error("Cannot be executed repeatedly findMaterial()");
      return false;
    }

    fmat = singleton::getMaterialFactory().getMat(name, true);
    if (!fmat) {
      Error("Cannot find material `{}`", name);
      return false;
    }
    return true;
  }


  MaterialBinding::BufferIndex MaterialBinding::findTextureData(aiTextureType tt, int index) {
    aiString path;
    if (amat->GetTexture(tt, index, &path)) {
      Error("No texture in material `{}`", amat->GetName().C_Str());
      return -1;
    }

    std::string texpath = basedir +"/"+ path.C_Str();
    FixBuffer texbuf;
    if (!singleton::getFilesystem().readFile(texpath, texbuf)) {
      Error("The texture {} could not be loaded", texpath);
      return -1;
    }

    std::unique_ptr<stbi_uc> texdata(
      stbi_load_from_memory((stbi_uc*)*texbuf, texbuf.size(), 
        &width, &height, &channel, want_channel)
    );
    if (!texdata) {
      Error("The texture {} could not be build", texpath);
      return -1;
    }

    bufArray.emplace_back(std::move(texdata));
    return bufArray.size()-1;
  }


  MaterialBinding::TextureIndex MaterialBinding::buildTexture(
      MaterialBinding::BufferIndex bi, int level, MaterialBinding::SamplerType st)
  {
    if (!bufArray[bi]) {
      Error("Invaild Buffer Index {}", bi);
      return -1;
    }

    filament::Texture::PixelBufferDescriptor buffer(
        bufArray[bi].release(), size_t(width * height * channel),
        pf, filament::Texture::Type::UBYTE, free_image);

    auto& engine = singleton::getEngine();
    filament::Texture* tex = filament::Texture::Builder()
              .width(uint32_t(width))
              .height(uint32_t(height))
              .levels(level)
              .sampler(st)
              .format(tf)
              .build(engine);
    texArray.emplace_back(tex, &MaterialBinding::release_texture);

    tex->setImage(engine, level-1, std::move(buffer));
    return texArray.size()-1;
  }


  bool MaterialBinding::setParameter(std::string name, 
                                     MaterialBinding::TextureIndex i,
                                     MaterialBinding::TextureSampler& s) {
    if (!texArray[i]) {
      Error("Invaild Texture index {}", i);
      return false;
    }
    if (!fmat) {
      Error("First call findMaterial()");
      return false;
    }

    fmat->setParameter(name.c_str(), texArray[i].release(), s);
    return true;
  }


  void MaterialBinding::autoFormatWithChannel() {
    switch (channel) {
      case 4: 
        pf = MaterialBinding::PixelDataFormat::RGBA; 
        tf = MaterialBinding::TextureFormat::RGBA8; 
        break;
      case 3: 
        pf = MaterialBinding::PixelDataFormat::RGB; 
        tf = MaterialBinding::TextureFormat::RGB8; 
        break;
      case 2: 
        pf = MaterialBinding::PixelDataFormat::RG; 
        tf = MaterialBinding::TextureFormat::RG8; 
        break;
      case 1: 
        pf = MaterialBinding::PixelDataFormat::R;
        tf = MaterialBinding::TextureFormat::R8; 
        break;
      default:
        Error("Unknow texture format on channel {}", channel);
    }
  }

}