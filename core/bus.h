#include <memory>
#include <string>

struct aiScene;

namespace filament  {
  class Scene;
  class Engine;
}

namespace cfeg {
  class Screen;
}

namespace cfeg::bus {
  
void initialization(cfeg::Screen* s);
void destruction();

// 在主线程的渲染循环中调用, 函数应该在执行了 maxMS 指定的毫秒后返回
// 并在下一次执行时继续未完成的任务.
void doing_graph_processor(int maxMS);

void load_script(std::string& filename, bool everyThread=false);
void load_entity(std::string& filename);
void load_material(std::string& filename, std::string& mName);

}