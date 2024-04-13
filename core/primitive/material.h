#pragma once
#include "core/extdecl.h"
#include "filament/Texture.h"
#include "filament/TextureSampler.h"
#include <string>
#include <memory>
#include <vector>

#ifdef __clang__
#include "assimp/material.h"
#endif

namespace cfeg {

  typedef unsigned char stbi_uc;


  class MaterialBinding {
  public:
    static void release_texture(filament::Texture*); 

    using PixelDataFormat = filament::Texture::Format;
    using TextureFormat   = filament::Texture::InternalFormat;
    using SamplerType     = filament::Texture::Sampler;
    using TextureSampler  = filament::TextureSampler;
    using BufferArray     = std::vector<std::unique_ptr<stbi_uc>>;
    using BufferIndex     = int; // Valid values >= 0
    using TexturePtr      = std::unique_ptr<filament::Texture, decltype(&release_texture)>;
    using TextureArray    = std::vector<TexturePtr>;
    using TextureIndex    = int; // Valid values >= 0

  private:
    filament::MaterialInstance *fmat = 0;
    BufferArray bufArray;
    aiMaterial* amat;
    std::string basedir;
    TextureArray texArray;
    std::string name;

    int width = 0;
    int height = 0;
    int channel = 0;
    int want_channel = 0;

    PixelDataFormat pf;
    TextureFormat tf;

  public:
    MaterialBinding(aiMaterial*, std::string base);
    ~MaterialBinding();

    bool findMaterial(std::string);
    BufferIndex findTextureData(aiTextureType, int index);
    std::string getName() { return name; }

    // Valid before calling findTextureData()
    void wantChannel(int c) { want_channel = c; }

    // Valid after calling findTextureData()
    int getWidth() { return width; }
    int getHeight() { return height; }
    int getChannel() { return channel; }
    void autoFormatWithChannel();
    void setPixelDataFormat(PixelDataFormat f) { pf = f; };
    void setTextureFormat(TextureFormat f) { tf = f; }

    TextureIndex buildTexture(BufferIndex, int level, SamplerType);
    bool setParameter(std::string, TextureIndex, TextureSampler&);

    filament::MaterialInstance* release();
  };

}