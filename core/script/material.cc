#include "filament/Texture.h"
#include "filament/TextureSampler.h"
#include "assimp/scene.h"
#include <array>
#include <string>

#include "core/script/script.h"
#include "core/script/script_import.h"

namespace cfeg {

  #define Etype(name) EnumHelp_##name

  #define EenumEnum(name, ctype, type, ...)       \
    struct Etype(name) {                          \
      using Real = ctype;                         \
      enum _enum : type { __VA_ARGS__ };                                       \
      constexpr static const Etype(name)::_enum _values[]  = { __VA_ARGS__ };  \
      constexpr static const char * const        _string   = { #__VA_ARGS__ }; \
      constexpr static int size = std::size(_values); \
    };


  template<class T>
  static void enumNames(T &&t, std::string* out) {
    char* p = (char*)t._string;
    char* e = strchr(p, ',');

    for (int i=0; i < t.size; ++i) {
      out[i] = std::string(p, e-p);
      p = e+2;
      e = strchr(p, ',');
      if (!e) e = strchr(p, 0);
    }
  }


  template<class T>
  static void autoEnum(const char* tname, T &&pdf) {
    std::string names[pdf.size];
    enumNames(pdf, names);

    // Debug("Script Enum::<{}>, {}", tname, pdf.size);
    EnumInfo ei(tname);
    for (int i=0; i<pdf.size; ++i) {
      // Debug("  - {} : {}", i, names[i]);
      ei.add(names[i].c_str(), pdf._values[i]);
    }
  }


  // from "filament/filament/backend/include/backend/DriverEnums.h"
  EenumEnum(PixelDataFormat, filament::Texture::Format, uint8_t, \
    R,                  \
    R_INTEGER,          \
    RG,                 \
    RG_INTEGER,         \
    RGB,                \
    RGB_INTEGER,        \
    RGBA,               \
    RGBA_INTEGER,       \
    UNUSED,             \
    DEPTH_COMPONENT,    \
    DEPTH_STENCIL,      \
    ALPHA               \
  )


  // from "filament/filament/backend/include/backend/DriverEnums.h"
  EenumEnum(TextureFormat, filament::Texture::InternalFormat, uint16_t, \
    R8, R8_SNORM, R8UI, R8I, STENCIL8,\
    R16F, R16UI, R16I,\
    RG8, RG8_SNORM, RG8UI, RG8I,\
    RGB565,\
    RGB9_E5,\
    RGB5_A1,\
    RGBA4,\
    DEPTH16,\
    RGB8, SRGB8, RGB8_SNORM, RGB8UI, RGB8I,\
    DEPTH24,\
    R32F, R32UI, R32I,\
    RG16F, RG16UI, RG16I,\
    R11F_G11F_B10F,\
    RGBA8, SRGB8_A8,RGBA8_SNORM,\
    UNUSED, \
    RGB10_A2, RGBA8UI, RGBA8I,\
    DEPTH32F, DEPTH24_STENCIL8, DEPTH32F_STENCIL8,\
    RGB16F, RGB16UI, RGB16I,\
    RG32F, RG32UI, RG32I,\
    RGBA16F, RGBA16UI, RGBA16I,\
    RGB32F, RGB32UI, RGB32I,\
    RGBA32F, RGBA32UI, RGBA32I,\
    EAC_R11, EAC_R11_SIGNED, EAC_RG11, EAC_RG11_SIGNED,\
    ETC2_RGB8, ETC2_SRGB8,\
    ETC2_RGB8_A1, ETC2_SRGB8_A1,\
    ETC2_EAC_RGBA8, ETC2_EAC_SRGBA8,\
    DXT1_RGB, DXT1_RGBA, DXT3_RGBA, DXT5_RGBA,\
    DXT1_SRGB, DXT1_SRGBA, DXT3_SRGBA, DXT5_SRGBA,\
    RGBA_ASTC_4x4,\
    RGBA_ASTC_5x4,\
    RGBA_ASTC_5x5,\
    RGBA_ASTC_6x5,\
    RGBA_ASTC_6x6,\
    RGBA_ASTC_8x5,\
    RGBA_ASTC_8x6,\
    RGBA_ASTC_8x8,\
    RGBA_ASTC_10x5,\
    RGBA_ASTC_10x6,\
    RGBA_ASTC_10x8,\
    RGBA_ASTC_10x10,\
    RGBA_ASTC_12x10,\
    RGBA_ASTC_12x12,\
    SRGB8_ALPHA8_ASTC_4x4,\
    SRGB8_ALPHA8_ASTC_5x4,\
    SRGB8_ALPHA8_ASTC_5x5,\
    SRGB8_ALPHA8_ASTC_6x5,\
    SRGB8_ALPHA8_ASTC_6x6,\
    SRGB8_ALPHA8_ASTC_8x5,\
    SRGB8_ALPHA8_ASTC_8x6,\
    SRGB8_ALPHA8_ASTC_8x8,\
    SRGB8_ALPHA8_ASTC_10x5,\
    SRGB8_ALPHA8_ASTC_10x6,\
    SRGB8_ALPHA8_ASTC_10x8,\
    SRGB8_ALPHA8_ASTC_10x10,\
    SRGB8_ALPHA8_ASTC_12x10,\
    SRGB8_ALPHA8_ASTC_12x12,\
    RED_RGTC1,              \
    SIGNED_RED_RGTC1,       \
    RED_GREEN_RGTC2,        \
    SIGNED_RED_GREEN_RGTC2, \
    RGB_BPTC_SIGNED_FLOAT,  \
    RGB_BPTC_UNSIGNED_FLOAT,\
    RGBA_BPTC_UNORM,        \
    SRGB_ALPHA_BPTC_UNORM, \
  )


  // from "assimp/include/assimp/material.h"
  EenumEnum(TextureType, aiTextureType, int, \
    NONE, \
    DIFFUSE, \
    SPECULAR, \
    AMBIENT, \
    EMISSIVE, \
    HEIGHT, \
    NORMALS, \
    SHININESS, \
    OPACITY, \
    DISPLACEMENT, \
    LIGHTMAP, \
    REFLECTION, \
    BASE_COLOR, \
    NORMAL_CAMERA, \
    EMISSION_COLOR, \
    METALNESS, \
    DIFFUSE_ROUGHNESS, \
    AMBIENT_OCCLUSION, \
    UNKNOWN, \
    SHEEN, \
    CLEARCOAT, \
    TRANSMISSION, \
  )


  // from "filament/filament/backend/include/backend/DriverEnums.h"
  EenumEnum(SamplerType, filament::Texture::Sampler, uint8_t, \
    SAMPLER_2D,             \
    SAMPLER_2D_ARRAY,       \
    SAMPLER_CUBEMAP,        \
    SAMPLER_EXTERNAL,       \
    SAMPLER_3D,             \
    SAMPLER_CUBEMAP_ARRAY,  \
  )


  EenumEnum(SamplerMinFilter, filament::TextureSampler::MinFilter, uint8_t, \
    NEAREST,                \
    LINEAR,                 \
    NEAREST_MIPMAP_NEAREST, \
    LINEAR_MIPMAP_NEAREST,  \
    NEAREST_MIPMAP_LINEAR,  \
    LINEAR_MIPMAP_LINEAR,   \
  )


  EenumEnum(SamplerMagFilter, filament::TextureSampler::MagFilter, uint8_t, \
    NEAREST,                \
    LINEAR,                 \
  )

  
  static void regEnums() {
    autoEnum("PixelDataFormat",   Etype(PixelDataFormat)());
    autoEnum("TextureFormat",     Etype(TextureFormat)());
    autoEnum("TextureType",       Etype(TextureType)());
    autoEnum("SamplerType",       Etype(SamplerType)());
    autoEnum("SamplerMinFilter",  Etype(SamplerMinFilter)());
    autoEnum("SamplerMagFilter",  Etype(SamplerMagFilter)());
  }


  void script_material() {
    regEnums();
  }

}