#include "backends/imgui_impl_sdl3.h"
#include "imgui.h"
#include "SDL3/SDL.h"
#include "core/log.h"
#include "core/gui/guio.h"
#include "core/singleton.h"
#include "core/frame.h"
#include "core/backend.h"

#include <filament/Camera.h>
#include <filament/Fence.h>
#include <filament/IndexBuffer.h>
#include <filament/Material.h>
#include <filament/MaterialInstance.h>
#include <filament/RenderableManager.h>
#include <filament/Scene.h>
#include <filament/Texture.h>
#include <filament/TextureSampler.h>
#include <filament/TransformManager.h>
#include <filament/VertexBuffer.h>
#include <filament/View.h>
#include <filament/Viewport.h>
#include <utils/EntityManager.h>

namespace cfeg {

  using namespace filament;

  extern "C" {
    extern const uint8_t FILAGUI_RESOURCES_PACKAGE[];
    extern int FILAGUI_RESOURCES_UIBLIT_OFFSET;
    extern int FILAGUI_RESOURCES_UIBLIT_SIZE;
  }


  // see: filament/libs/filagui/src/ImGuiHelper.cpp
  class GuiInternal {
  private:
    utils::Entity mCameraEntity;
    utils::Entity mRenderable;
    filament::TextureSampler mSampler;
    filament::Engine* mEngine = nullptr;
    filament::View* mView = nullptr;
    filament::Scene* mScene = nullptr;
    filament::Material* mMaterial = nullptr;
    filament::Camera* mCamera = nullptr;
    filament::Texture* mTexture = nullptr;
    std::vector<filament::VertexBuffer*> mVertexBuffers;
    std::vector<filament::IndexBuffer*> mIndexBuffers;
    std::vector<filament::MaterialInstance*> mMaterialInstances;
    bool mHasSynced = false;

  public:
    GuiInternal(SDL_Window* window) {
      mEngine = &(singleton::getEngine());
      mScene = mEngine->createScene();
      mView = mEngine->createView();

      // Create a simple alpha-blended 2D blitting material.
      mMaterial = Material::Builder()
              .package(FILAGUI_RESOURCES_PACKAGE + FILAGUI_RESOURCES_UIBLIT_OFFSET, 
                       FILAGUI_RESOURCES_UIBLIT_SIZE)
              .build(*mEngine);

      createAtlasTexture();
      
      utils::EntityManager& em = utils::EntityManager::get();
      mCameraEntity = em.create();
      mCamera = mEngine->createCamera(mCameraEntity);

      mView->setCamera(mCamera);

      mView->setPostProcessingEnabled(false);
      mView->setBlendMode(View::BlendMode::TRANSLUCENT);
      mView->setShadowingEnabled(false);

      //Attach a scene for our one and only Renderable.
      mView->setScene(mScene);

      mRenderable = em.create();
      mScene->addEntity(mRenderable);
      // ImGui::StyleColorsDark();

      int width, height;
      SDL_GetWindowSize(window, &width, &height);
      #ifdef TARGET_OS_MAC
        // width <<= 1;
        // height <<= 1;
      #endif
      
      mCamera->setProjection(
          Camera::Projection::ORTHO, 0.0, double(width/2), double(height/2), 0.0, 0.0, 1.0);
      mView->setViewport({ 0, 0, uint32_t(width*2), uint32_t(height*2) });
    }

    ~GuiInternal() {
      mEngine->destroy(mScene);
      mEngine->destroy(mRenderable);
      mEngine->destroyCameraComponent(mCameraEntity);
      mEngine->destroy(mView);

      for (auto& mi : mMaterialInstances) {
          mEngine->destroy(mi);
      }
      mEngine->destroy(mMaterial);
      mEngine->destroy(mTexture);
      for (auto& vb : mVertexBuffers) {
          mEngine->destroy(vb);
      }
      for (auto& ib : mIndexBuffers) {
          mEngine->destroy(ib);
      }

      utils::EntityManager& em = utils::EntityManager::get();
      em.destroy(mRenderable);
      em.destroy(mCameraEntity);
    }

    filament::View* getView() {
      return mView;
    }

    void renderDrawData(ImDrawData* commands) {
      mHasSynced = false;
      auto& rcm = mEngine->getRenderableManager();
      ImGuiIO& io = ImGui::GetIO();

      // Avoid rendering when minimized and scale coordinates for retina displays.
      const int fbwidth = (int)(io.DisplaySize.x * io.DisplayFramebufferScale.x);
      const int fbheight = (int)(io.DisplaySize.y * io.DisplayFramebufferScale.y);
      if (fbwidth == 0 || fbheight == 0)
          return;
      commands->ScaleClipRects(io.DisplayFramebufferScale);

      // Ensure that we have enough vertex buffers and index buffers.
      createBuffers(commands->CmdListsCount);

      // Count how many primitives we'll need, then create a Renderable builder.
      size_t nPrims = 0;
      // std::unordered_map<uint64_t, filament::MaterialInstance*> scissorRects;
      for (int cmdListIndex = 0; cmdListIndex < commands->CmdListsCount; cmdListIndex++) {
          const ImDrawList* cmds = commands->CmdLists[cmdListIndex];
          nPrims += cmds->CmdBuffer.size();
      }
      auto rbuilder = RenderableManager::Builder(nPrims);
      rbuilder.boundingBox({{ 0, 0, 0 }, { 10000, 10000, 10000 }}).culling(false);

      // Ensure that we have a material instance for each primitive.
      const size_t previousSize = mMaterialInstances.size();
      if (nPrims > mMaterialInstances.size()) {
          mMaterialInstances.resize(nPrims);
          for (size_t i = previousSize; i < mMaterialInstances.size(); i++) {
              mMaterialInstances[i] = mMaterial->createInstance();
          }
      }

      // Recreate the Renderable component and point it to the vertex buffers.
      rcm.destroy(mRenderable);

      int bufferIndex = 0;
      int primIndex = 0;
      for (int cmdListIndex = 0; cmdListIndex < commands->CmdListsCount; cmdListIndex++) {
          const ImDrawList* cmds = commands->CmdLists[cmdListIndex];
          populateVertexData(bufferIndex,
                  cmds->VtxBuffer.Size * sizeof(ImDrawVert), cmds->VtxBuffer.Data,
                  cmds->IdxBuffer.Size * sizeof(ImDrawIdx), cmds->IdxBuffer.Data);

          for (const auto& pcmd : cmds->CmdBuffer) {
            if (pcmd.UserCallback) {
                pcmd.UserCallback(cmds, &pcmd);
                // printf("User callback %x\n", &pcmd.UserCallback);
            } else {
              MaterialInstance* materialInstance = mMaterialInstances[primIndex];
              materialInstance->setScissor(
                  pcmd.ClipRect.x,
                  (fbheight - pcmd.ClipRect.w),
                  (uint16_t) (pcmd.ClipRect.z - pcmd.ClipRect.x),
                  (uint16_t) (pcmd.ClipRect.w - pcmd.ClipRect.y));

              if (pcmd.TextureId) {
                materialInstance->setParameter("albedo", (Texture const*)pcmd.TextureId, mSampler);
              } else {
                materialInstance->setParameter("albedo", mTexture, mSampler);
              }

              rbuilder.geometry(primIndex, 
                    RenderableManager::PrimitiveType::TRIANGLES,
                    mVertexBuffers[bufferIndex], mIndexBuffers[bufferIndex],
                    pcmd.IdxOffset, pcmd.ElemCount)
                  .blendOrder(primIndex, primIndex)
                  .material(primIndex, materialInstance);
              primIndex++;
            }
          }
          bufferIndex++;
      }

      if (commands->CmdListsCount > 0) {
        rbuilder.build(*mEngine, mRenderable);
      }
    }

  private:
    void createVertexBuffer(size_t bufferIndex, size_t capacity) {
      syncThreads();
      mEngine->destroy(mVertexBuffers[bufferIndex]);
      mVertexBuffers[bufferIndex] = VertexBuffer::Builder()
              .vertexCount(capacity)
              .bufferCount(1)
              .attribute(VertexAttribute::POSITION, 0, VertexBuffer::AttributeType::FLOAT2, 0,
                      sizeof(ImDrawVert))
              .attribute(VertexAttribute::UV0, 0, VertexBuffer::AttributeType::FLOAT2,
                      sizeof(filament::math::float2), sizeof(ImDrawVert))
              .attribute(VertexAttribute::COLOR, 0, VertexBuffer::AttributeType::UBYTE4,
                      2 * sizeof(filament::math::float2), sizeof(ImDrawVert))
              .normalized(VertexAttribute::COLOR)
              .build(*mEngine);
    }


    void createIndexBuffer(size_t bufferIndex, size_t capacity) {
      syncThreads();
      mEngine->destroy(mIndexBuffers[bufferIndex]);
      mIndexBuffers[bufferIndex] = IndexBuffer::Builder()
              .indexCount(capacity)
              .bufferType(IndexBuffer::IndexType::USHORT)
              .build(*mEngine);
    }


    void createBuffers(int numRequiredBuffers) {
      if (numRequiredBuffers > mVertexBuffers.size()) {
          size_t previousSize = mVertexBuffers.size();
          mVertexBuffers.resize(numRequiredBuffers, nullptr);
          for (size_t i = previousSize; i < mVertexBuffers.size(); i++) {
              // Pick a reasonable starting capacity; it will grow if needed.
              createVertexBuffer(i, 1000);
          }
      }
      if (numRequiredBuffers > mIndexBuffers.size()) {
          size_t previousSize = mIndexBuffers.size();
          mIndexBuffers.resize(numRequiredBuffers, nullptr);
          for (size_t i = previousSize; i < mIndexBuffers.size(); i++) {
              // Pick a reasonable starting capacity; it will grow if needed.
              createIndexBuffer(i, 5000);
          }
      }
    }


    void populateVertexData(size_t bufferIndex, size_t vbSizeInBytes, void* vbImguiData,
            size_t ibSizeInBytes, void* ibImguiData)
    {
      // Create a new vertex buffer if the size isn't large enough, then copy the ImGui data into
      // a staging area since Filament's render thread might consume the data at any time.
      size_t requiredVertCount = vbSizeInBytes / sizeof(ImDrawVert);
      size_t capacityVertCount = mVertexBuffers[bufferIndex]->getVertexCount();
      if (requiredVertCount > capacityVertCount) {
          createVertexBuffer(bufferIndex, requiredVertCount);
      }
      size_t nVbBytes = requiredVertCount * sizeof(ImDrawVert);
      void* vbFilamentData = malloc(nVbBytes);
      // if (!vbFilamentData) Error("malloc fail!");
      memcpy(vbFilamentData, vbImguiData, nVbBytes);
      mVertexBuffers[bufferIndex]->setBufferAt(*mEngine, 0,
              VertexBuffer::BufferDescriptor(vbFilamentData, nVbBytes,
                  [](void* buffer, size_t size, void* user) {
                      // printf("free vertex %x\n", buffer);
                      free(buffer);
                  }, /* user = */ nullptr));

      // Create a new index buffer if the size isn't large enough, then copy the ImGui data into
      // a staging area since Filament's render thread might consume the data at any time.
      size_t requiredIndexCount = ibSizeInBytes / 2;
      size_t capacityIndexCount = mIndexBuffers[bufferIndex]->getIndexCount();
      if (requiredIndexCount > capacityIndexCount) {
          createIndexBuffer(bufferIndex, requiredIndexCount);
      }
      size_t nIbBytes = requiredIndexCount * 2;
      void* ibFilamentData = malloc(nIbBytes);
      // if (!ibFilamentData) Error("malloc fail!");
      memcpy(ibFilamentData, ibImguiData, nIbBytes);
      mIndexBuffers[bufferIndex]->setBuffer(*mEngine,
              IndexBuffer::BufferDescriptor(ibFilamentData, nIbBytes,
                  [](void* buffer, size_t size, void* user) {
                      // printf("free index %x\n", buffer);
                      free(buffer);
                  }, /* user = */ nullptr));
    }


    void createAtlasTexture() {
      mEngine->destroy(mTexture);
      ImGuiIO& io = ImGui::GetIO();
      // Create the grayscale texture that ImGui uses for its glyph atlas.
      static unsigned char* pixels;
      int width, height, psize;
      io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height, &psize);
      const size_t size = (size_t) (width * height * psize);
      // printf("Atlas %d %d %d %d\n", width, height, size, psize);
      Texture::PixelBufferDescriptor pb(
              pixels, size, Texture::Format::RGBA, Texture::Type::UBYTE);
      mTexture = Texture::Builder()
              .width((uint32_t) width)
              .height((uint32_t) height)
              .levels((uint8_t) 1)
              .format(Texture::InternalFormat::RGBA8)
              .sampler(Texture::Sampler::SAMPLER_2D)
              .build(*mEngine);
      mTexture->setImage(*mEngine, 0, std::move(pb));

      mSampler = TextureSampler(
          TextureSampler::MinFilter::LINEAR, TextureSampler::MagFilter::LINEAR);
      mMaterial->setDefaultParameter("albedo", mTexture, mSampler);
    }

    void syncThreads() {
      if (!mHasSynced) {
          // This is called only when ImGui needs to grow a vertex buffer, which occurs a few times
          // after launching and rarely (if ever) after that.
          Fence::waitAndDestroy(mEngine->createFence());
          mHasSynced = true;
      }
    }
  };


  class Fps : public IGuiRender {
  private:
    static constexpr uint32_t averageFrame = 300;
    uint64_t tframe = 0;
    Num last = 0;
    Num used;
    const uint64_t freq;
    Num averagefps = 0;
    uint32_t averagec = 0;
  
  public:
    Fps() : freq(SDL_GetPerformanceFrequency()) {
    }

    void render(Num now) override {
      ++tframe;
      used = now - last;
      last = now;

      Num fps = 1.0 / used;
      if (fps > 9999) fps = 9999;

      if (averagec > averageFrame) {
        averagefps = 0;
        averagec = 0;
      }
      averagefps += fps;
      ++averagec;

      ImGui::Begin("FPS");
      {
        ImGui::Text("%8lld", tframe);
        ImGui::Text("%8.2fms", used *1000);
        ImGui::Text("%8.1ffps", fps);
        ImGui::Text("%8.1ffps", averagefps/averagec);
        if (ImGui::Button("close")) remove();
        if (ImGui::Button("Quit game")) {
          SDL_Event quit;
          quit.type = SDL_EVENT_QUIT;
          SDL_PushEvent(&quit);
        }
      }
      ImGui::End();
    }
  };


  class Demo : public IGuiRender {
  public:
    Demo() {}

    void render(Num now) override {
      ImGui::Begin("Hello, world!");
      {
        float f = 666;
        char buf[255] = "ok";
        ImGui::Text("Hello, world %d", 123);
        if (ImGui::Button("Insert")) {
          Info("save button click");
        }
        ImGui::InputText("string", buf, IM_ARRAYSIZE(buf));
        ImGui::SliderFloat("float", &f, 0.0f, 1.0f);
      }
      ImGui::End();
    }
  };

  
  Gui::Gui() : success(false) {
  }


  filament::View* Gui::guiView() {
    return gi->getView();
  }


  void Gui::init(SDL_Window* window, std::string path) {
    IMGUI_CHECKVERSION();
    ctx = ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    // ImFont* font = io.Fonts->AddFontDefault();
    // ImGui::PushFont(font);
    io.Fonts->Build();

    if (!path.empty()) {
      io.IniFilename = nullptr;
      configPath = path + "gui.ini";
      ImGui::LoadIniSettingsFromDisk(configPath.c_str());
      Debug("gui config {}", configPath);
    }

    success = ImGui_ImplSDL3_InitForSDLRenderer(window, nullptr);
    if (!success) {
      Error("Init ImGui ImGui_ImplSDL3_InitForSDLRenderer fail");
      abort();
    }

    gi = std::make_unique<GuiInternal>(window);
    push(std::make_shared<Demo>());
    push(std::make_shared<Fps>());
  }


  Gui::~Gui() {
    gi.release();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext(ctx);
  }


  bool Gui::oneFrame(SDL_Event* event, Frame& f) {
    if (isEmpty()) return true;

    ImGui::SetCurrentContext(ctx);
    ImGui_ImplSDL3_ProcessEvent(event);
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();

    renderQueue(f);

    ImGui::Render();
    gi->renderDrawData(ImGui::GetDrawData()); //TODO:......fail

    if (!configPath.empty()) {
      ImGuiIO& io = ImGui::GetIO();
      if (io.WantSaveIniSettings) {
        ImGui::SaveIniSettingsToDisk(configPath.c_str());
        io.WantSaveIniSettings = false;
      }
    }
    return true;
  }


  void Gui::renderQueue(Frame& f) {
    std::lock_guard<std::mutex> guard(lock);
    RenderQueue::iterator before = q.before_begin();
    RenderQueue::iterator itr = before;
    ++itr;

    while (itr != q.end()) {
      if ((*itr)->isRemove()) {
        itr = q.erase_after(before);
      } else {
        (*itr)->render(f.now());
        before = itr;
        ++itr;
      }
    }
  }


  void Gui::push(RenderRef& r) {
    std::lock_guard<std::mutex> guard(lock);
    q.push_front(r);
  }


  void Gui::push(RenderRef&& r) {
    std::lock_guard<std::mutex> guard(lock);
    q.push_front(std::move(r));
  }


  bool Gui::isEmpty() {
    std::lock_guard<std::mutex> guard(lock);
    return q.begin() == q.end();
  }

} // namespace cfeg 
