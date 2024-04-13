#pragma once

struct aiScene;
struct aiAABB;
struct aiMaterial;
class asIScriptContext;

#ifdef _MSC_VER
enum aiTextureType;
#endif

struct SDL_Window;
struct SDL_Renderer;
union SDL_Event;

class ImGuiIO;
struct ImDrawData;
struct ImGuiContext;

struct SDL_Window;
union SDL_Event;

namespace Assimp {
  class Importer;
}

namespace utils {
  class Entity;
}

namespace filament {
  class Engine;
  class VertexBuffer;
  class IndexBuffer;
  class Box;
  class RenderableManager;
  class MaterialInstance;
  class Material;
  class Renderer;
  class SwapChain;
  class Camera;
  class View;
  class Scene;
  class Skybox;
  class Texture;
  class TextureSampler;
}

namespace cfeg {
  class Screen;
  class MaterialFactory;
  class FileSystem;
  class Mat;
  class Screen;
  class Skybox;
  class Gui;
  class Frame;
  class IGuiRender;
  class SystemConf;
  class GameLogicProxy;
  class GameInput;
}