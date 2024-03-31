#pragma once
#include "core/config.h"
#include "core/bus/bus.h"
#include "core/gobj.h"
#include "core/bus/script_work.h"
#include "concurrentqueue/blockingconcurrentqueue.h"
#include <thread>
#include <mutex>
#include <vector>
#include <atomic>
#include <unordered_map>

class asIScriptContext;


namespace cfeg::bus {
  
  class GameObjectManager {
  public:
    struct Req {
      std::string name;
      ObjID id;

      Req() = default;
      Req(std::string &n, ObjID i) : name(n), id(i) {}
    };

    using GOH     = cfeg::HGameObject;
    using Meta    = GameObjectMeta;
    using Queue   = moodycamel::BlockingConcurrentQueue<Req>;
    using Types   = std::unordered_map<std::string, Meta>;
    using Guard   = std::lock_guard<std::mutex>;
    using GArray  = std::unordered_map<ObjID, GOH>;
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
    std::mutex forTypes;
    SoRef<asIScriptContext> ctx;
    Types types;
    PrimitiveCache priCache;
    GArray gameObjects;
    Queue q;
    std::thread t;

    void run();
    PrimitiveCache::Handle getPrimitive(GameObjectMeta &meta);
    void makeInstance(GameObjectMeta &meta, Req &req);
    // GOH find(ObjID);
    // void waitMakeOver(ObjID);

  public:
    GameObjectManager();
    ~GameObjectManager();

    void set(Meta &&m);
    void push(Req &&g);
  };

}