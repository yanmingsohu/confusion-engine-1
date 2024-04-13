#pragma once
#include "core/config.h"
#include "core/bus/bus.h"
#include "core/gobj.h"
#include "core/bus/script_work.h"
#include "core/bus/graph.h"
#include "core/bus/queue.h"
#include <thread>
#include <mutex>
#include <vector>
#include <atomic>
#include <unordered_map>
#include <functional>

class asIScriptContext;


namespace cfeg::bus {


  class GameObjectManager {
  public:
    using Callback = std::function<void(GameObjectManager*)>;

    enum Flag : uint8_t {
      Running,
      Recycling,
    };

    struct Req {
      Callback work;
      Req() = default;
      Req(Callback&& w) : work(w) {}
    };

    class Work;
    using GOH     = cfeg::HGameObject;
    using Meta    = GameObjectMeta;
    using Queue   = cfeg::bus::Queue<Req>;
    using Types   = std::unordered_map<std::string, Meta>;
    using Guard   = std::lock_guard<std::mutex>;
    using GArray  = std::unordered_map<ObjID, Work>;
    using FlagT   = std::atomic<Flag>;
    using PCache  = cfeg::Primitive::Cache;

    class Work : public ScriptWorkThread::Action { 
      friend class GameObjectManager;
    private:
      GOH gameObj;
      std::shared_ptr<FlagT> flag;
      
    public:
      Work(GOH& g) 
      : gameObj(g)
      , flag(std::make_shared<FlagT>(Flag::Running)) {}

      bool loop(double sec) override;
      bool init() override {
        return true;
      }
      Action* copy() override {
        return 0;
      }
      void bind(SoRef<asIScriptContext> c) override;
      bool hasLoop() override {
        return static_cast<bool>(gameObj);
      }
      bool compile(ScriptWorkThread::Req& req) override {
        return true;
      }
      void recycling() {
        flag->store(Flag::Recycling);
      }
    };

  private:
    Queue q;
    std::mutex forTypes;
    SoRef<asIScriptContext> ctx;
    Types types;
    GArray gameObjects;
    std::thread t;

    void run();
    PCache::Handle getPrimitive(GameObjectMeta &meta, GameLogicProxy* logic);
    // GOH find(ObjID);
    // void waitMakeOver(ObjID);

  public:
    GameObjectManager();
    ~GameObjectManager();

    void set(Meta &&m);
    void push(Req &&g);
    bool findType(std::string type, Types::iterator &i);
    void makeInstance(GameObjectMeta &meta, ObjID id);
    bool deleteInstance(ObjID id);
    void updateAll(GraphManager* gm, Frame& frame);
  };

}