#pragma once
#include "core/config.h"
#include "core/bus/bus.h"
#include "core/script/script.h"
#include "core/screen.h"
#include "core/frame.h"
#include "core/script/ref.h"
#include "concurrentqueue/blockingconcurrentqueue.h"
#include <vector>

namespace cfeg::bus {

  class ScriptWorkThread : NoCopy {
  public:
    class Req;
    // Action 会被频繁拷贝, 每个线程上都有一个实例
    // 如果希望多个线程访问同一个对象(比如队列), 则使用 std::shared_ptr
    class Action {
      friend class Req;
    protected:
      cfeg::Functions sfn;
    public:
      Action() = default;
      // 用这个函数复制内部状态
      Action(Action* other) {
        sfn = other->sfn;
      }
      virtual ~Action() = default;
      void bind(SoRef<asIScriptContext> c) {
        sfn.bind(c);
      }
      bool hasLoop() {
        return sfn.hasLoop();
      }

      virtual bool init() = 0;
      virtual bool loop(double sec) = 0;
      // 构造并复制一个新对象, 别忘了 sfn
      virtual Action* copy() = 0;
    };

    using WorkPtr = std::unique_ptr<Action>;

    class Req : public cfeg::SourceCode {
    private:
      std::string file;
      std::string mod;
      FixBuffer buf;
      WorkPtr work;
      bool everyThread;

    public:
      Req() = default;
      Req(std::string& fn, std::string& md, FixBuffer& b, bool et, Action* act);

      uint32_t size() override { return buf.size(); }
      char* buffer() override { return buf.get(); }
      std::string filename() override { return file; }
      std::string modName() override { return mod; }

      bool isEveryThread() { return everyThread; }
      WorkPtr&& moveWork() { return std::move(work); }
      cfeg::Functions& funcRef() { return work->sfn; }

      // 这里不能返回引用, 否则会生成一个临时 Req 并导致 work 指针被释放
      // 而返回的 work 仍然指向这个被释放的指针.
      Req copy();
      void check();
    };

    using Queue = moodycamel::BlockingConcurrentQueue<Req>;
    using Works = std::vector<WorkPtr>;

  private:
    Queue q;
    std::thread t;
    int id;
    cfeg::Frame frame;
    SoRef<asIScriptContext> ctx;
    float lastUsedTime = 0;

  public:
    ScriptWorkThread(int _id);
    ~ScriptWorkThread();

    void run();
    bool makeWorks(Queue& rq, Works& wq);
    void push(Req&& s);
    float utime();
  };

    
  class ScriptWorkManager : NoCopy {
  public:
    using Req = ScriptWorkThread::Req;
    using Queue = ScriptWorkThread::Queue;

  private:
    const int sc;
    ScriptWorkThread** scriptWorks;
    std::thread ct;
    Queue cq;

    void buildModuleVar(Req& req, ModuleConfig::Ptr& mc);
    bool compile(Req& req);
    ScriptWorkThread* findIdleThreads();

  public:
    ScriptWorkManager();
    ~ScriptWorkManager();

    int script_work_count();
    void push(Req &&s);
    void runCompile();
    void sendEvery(Req& r);
    void sendOne(Req& r);
  };

}