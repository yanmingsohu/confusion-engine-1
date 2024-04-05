#include "filament/Texture.h"
#include "filament/TextureSampler.h"
#include "assimp/scene.h"

#include "core/script/enum_helper.h"
#include "core/script/script.h"
#include "core/script/script_import.h"

namespace cfeg {

  
  static void regMaterialEnums() {
    // from "filament/filament/backend/include/backend/DriverEnums.h"
    Enum::regType<filament::Texture::Format>("PixelDataFormat");
    Enum::regType<filament::Texture::InternalFormat>("TextureFormat");
    Enum::regType<filament::Texture::Sampler>("SamplerType");
    Enum::regType<filament::TextureSampler::MinFilter>("SamplerMinFilter");
    Enum::regType<filament::TextureSampler::MagFilter>("SamplerMagFilter");

    // from "assimp/include/assimp/material.h"
    Enum::regType<aiTextureType>("TextureType", Enum::removePrefix("aiTextureType_"));
  }


  void script_material() {
    Namespace mat("material");
    regMaterialEnums();
  }

}