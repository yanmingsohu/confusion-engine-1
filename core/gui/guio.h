#pragma once
#include <memory>
#include <vector>
#include "core/extdecl.h"

namespace cfeg {

  struct Entitys;

  class Gui {
  private:
    bool success;
    filament::Engine* mEngine = nullptr;
    filament::View* mView = nullptr;
    filament::Scene* mScene = nullptr;
    filament::Material* mMaterial = nullptr;
    filament::Camera* mCamera = nullptr;
    filament::Texture* mTexture = nullptr;
    std::vector<filament::VertexBuffer*> mVertexBuffers;
    std::vector<filament::IndexBuffer*> mIndexBuffers;
    std::vector<filament::MaterialInstance*> mMaterialInstances;
    // uint32_t mRenderable = 0;
    // uint32_t mCameraEntity = 0;
    Entitys* es;
    float lastUsedtime = 0;
    uint32_t tframe = 0;

    void createBuffers(int numRequiredBuffers);
    void populateVertexData(
            size_t bufferIndex, size_t vbSizeInBytes, void* vbData,
            size_t ibSizeInBytes, void* ibData);
    void createVertexBuffer(size_t bufferIndex, size_t capacity);
    void createIndexBuffer(size_t bufferIndex, size_t capacity);
    void createAtlasTexture();
    
  public:
    Gui();
    void init(SDL_Window*);
    virtual ~Gui();
    bool oneFrame(SDL_Event* event, Frame& f);
    void renderDrawData(ImDrawData*);
    void demo();
    void fps();
    void updateFps(float);
    filament::View* guiView();
  };
  
} // namespace cfeg
