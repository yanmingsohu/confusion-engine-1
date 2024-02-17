#include <memory>

struct aiScene;

namespace filament  {
  class Scene;
  class Engine;
}

namespace cfeg {
  class Screen;

namespace bus {

enum TaskType {
  CREATE_NEW_ENTITY,
};

// 由执行器实现
typedef void create_game_entity(cfeg::Screen*, std::unique_ptr<aiScene>&);

// 调用该方法创建新的游戏(3d模型)对象, aiScene 内存管理必须独立
void add_new_entity(std::unique_ptr<aiScene>&);
// 在主线程的渲染循环中调用, 函数应该在执行了 maxMS 指定的毫秒后返回
// 并在下一次执行时继续未完成的任务.
void doing_graph_processor(int maxMS);

// set 用于初始化 task 中的全局变量, 只应该调用一次
void set(create_game_entity*);
void set(cfeg::Screen*);
void releaseAll();


void build_3d_module(cfeg::Screen *t, std::unique_ptr<aiScene> &s);


}}