#pragma once
#include "core/config.h"
#include "core/bus/bus.h"
#include "core/bus/script_work.h"
#include "concurrentqueue/blockingconcurrentqueue.h"
#include <thread>
#include <mutex>
#include <vector>

namespace cfeg::bus {
  
  class GameObjectManager {
  public:
    struct Req {
      std::string name;
      uint32_t id;

      Req() = default;
      Req(std::string &n, uint32_t i) : name(n), id(i) {}
    };

    using GOH     = cfeg::HGameObject;
    using Meta    = GameObjectMeta;
    using Queue   = moodycamel::BlockingConcurrentQueue<Req>;
    using Types   = std::map<std::string, Meta>;
    using Guard   = std::lock_guard<std::mutex>;
    using GArray  = std::vector<GOH>;
    using PrimitiveCache = cfeg::Primitive::Cache;

    //TODO: bind game object.
    class Work : public ScriptWorkThread::Action { 
    private:
      GOH gameObj;
    public:
      Work() {}
      Work(Work* w) : ScriptWorkThread::Action(w) {}
    };

  private:
    Types types;
    PrimitiveCache priCache;
    GArray gameObjects;
    std::mutex forTypes;
    Queue q;
    std::thread t;

    void run();
    PrimitiveCache::Handle getPrimitive(GameObjectMeta &meta);
    void makeInstance(GameObjectMeta &meta, Req &req);

  public:
    GameObjectManager();
    ~GameObjectManager();

    void set(Meta &&m);
    void push(Req &&g);
  };

}