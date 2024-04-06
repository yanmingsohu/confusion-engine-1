#include "filament/Texture.h"
#include "filament/TextureSampler.h"
#include "assimp/scene.h"

#include "core/script/enum_helper.h"
#include "core/script/script.h"
#include "core/script/script_import.h"
#include "core/primitive/material.h"

namespace cfeg {

  
  static void regMaterialEnums() {
    // from "filament/filament/backend/include/backend/DriverEnums.h"
    Enum::regType<filament::Texture::Format>("PixelDataFormat");
    Enum::regType<filament::Texture::InternalFormat>("TextureFormat");
    Enum::regType<filament::Texture::Sampler>("SamplerType");
    Enum::regType<filament::TextureSampler::MinFilter>("MinFilter");
    Enum::regType<filament::TextureSampler::MagFilter>("MagFilter");
    Enum::regType<filament::TextureSampler::WrapMode>("WrapMode");
    Enum::regType<filament::TextureSampler::CompareMode>("CompareMode");
    Enum::regType<filament::TextureSampler::CompareFunc>("CompareFunc");

    // from "assimp/include/assimp/material.h"
    Enum::regType<aiTextureType>("TextureType", Enum::removePrefix("aiTextureType_"));
  }


  static void regMaterialBinding() {
    using T = MaterialBinding;
    ClassInfo<T> ci("Binding");
    ci.objGlobalRef();
    ci.method("bool findMaterial(string)", asMETHOD(T, findMaterial));
    ci.method("int findTextureData(TextureType, int)", asMETHOD(T, findTextureData));
    ci.method("string getName()", asMETHOD(T, getName));
    ci.method("void wantChannel(int)", asMETHOD(T, wantChannel));
    ci.method("int getWidth()", asMETHOD(T, getWidth));
    ci.method("int getHeight()", asMETHOD(T, getHeight));
    ci.method("int getChannel()", asMETHOD(T, getChannel));
    ci.method("void autoFormatWithChannel()", asMETHOD(T, autoFormatWithChannel));
    ci.method("void setPixelDataFormat(PixelDataFormat)", asMETHOD(T, setPixelDataFormat));
    ci.method("void setTextureFormat(TextureFormat)", asMETHOD(T, setTextureFormat));
    ci.method("int buildTexture(int,int,SamplerType)", asMETHOD(T, buildTexture));
    ci.method("bool setParameter(string,int,TextureSampler &in)", asMETHOD(T, setParameter));
  }


  static void regTextureSampler() {
    using T = filament::TextureSampler;
    ClassInfo<T> ci("TextureSampler");
    ci.objValue();
    ci.method("void setMinFilter(MinFilter)", asMETHOD(T, setMinFilter));
    ci.method("void setMagFilter(MagFilter)", asMETHOD(T, setMagFilter));
    ci.method("void setWrapModeS(WrapMode)", asMETHOD(T, setWrapModeS));
    ci.method("void setWrapModeT(WrapMode)", asMETHOD(T, setWrapModeT));
    ci.method("void setWrapModeR(WrapMode)", asMETHOD(T, setWrapModeR));
    ci.method("void setAnisotropy(float)", asMETHOD(T, setAnisotropy));
    ci.method("void setCompareMode(CompareMode,CompareFunc)", asMETHOD(T, setCompareMode));
  }


  void script_material() {
    Namespace material_ns("matr");
    regMaterialEnums();
    regTextureSampler();
    regMaterialBinding();
  }

}