#pragma once
#include <memory>
#include <vector>
#include <forward_list>
#include <mutex>
#include "core/config.h"
#include "core/extdecl.h"

namespace cfeg {

  struct GuiInternal;

  class IGuiRender {
  private:
    bool remove_flag = false;
  public:
    using Num = double;
    virtual ~IGuiRender() {}
    virtual void render(Num now) = 0;
    virtual void remove() final { remove_flag = true; }
    virtual bool isRemove() final { return remove_flag; }
  };


  class Gui : NoCopy {
  public:
    using RenderRef = std::shared_ptr<IGuiRender>;
    using RenderQueue = std::forward_list<RenderRef>;
    using IntefnalRef = std::unique_ptr<GuiInternal>;

  private:
    bool success;
    std::string configPath;
    IntefnalRef gi;
    RenderQueue q;
    std::mutex lock;
    ImGuiContext* ctx;

    bool isEmpty();
    void renderQueue(Frame& f);
    
  public:
    Gui();
    ~Gui();

    void init(SDL_Window*, std::string path = "");
    bool oneFrame(SDL_Event* event, Frame& f);
    void push(RenderRef& r);
    void push(RenderRef&& r);
    filament::View* guiView();
  };
  
} // namespace cfeg
