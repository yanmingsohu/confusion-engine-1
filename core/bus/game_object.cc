#include "core/bus/game_object.h"
#include "core/bus/includs.h"
#include "core/bus/graph.h"
#include "core/primitive/primitive.h"
#include "core/script/script.h"
#include "core/singleton.h"
#include "angelscript.h"

namespace cfeg::bus {

  using GPH = GameObjectManager::PCache::Handle;
  static cfeg::Primitive::Cache priCache;


  GameObjectManager::GameObjectManager() 
  : t(&GameObjectManager::run, this)
  , ctx(singleton::getScriptEngine().CreateContext()) 
  {
  }


  GameObjectManager::~GameObjectManager() {
    t.join();
  }


  void GameObjectManager::run() {
    while (running()) {
      Req gr;
      if (q.popTimeout(gr)) {
        Guard guard(forTypes);
        gr.work(this);
      }
    }
  }


  bool GameObjectManager::findType(
      std::string type, GameObjectManager::Types::iterator &i) {
    i = types.find(type);
    return i != types.end();
  }


  GPH GameObjectManager::getPrimitive(GameObjectMeta &meta, GameLogicProxy* logic) {
    if (priCache.has(meta.primitive)) {
      return priCache.get(meta.primitive);
    } else {
      auto &fs = cfeg::singleton::getFilesystem();
      auto model = fs.load3dres(meta.primitive);
      auto ph = cfeg::build_3d_model(model, meta.primitive, logic);
      return priCache.save(ph.release());
    }
  }


  void GameObjectManager::makeInstance(GameObjectMeta &meta, ObjID id) {
    std::unique_ptr<GameLogicProxy> gl;
    if (!createLogic(gl, ctx, meta.moduleName, meta.logic)) {
      Error("Cannot create `{}::{}` as IGameLogic", meta.moduleName, meta.name);
      return;
    }
    gl->bindContext(ctx);

    GPH ph = getPrimitive(meta, gl.get());
    GOH gh = createGameObject(ph, std::move(gl), id);
    Work wk(gh);
    gameObjects.insert(GArray::value_type(id, wk));
        
    std::mutex& lock = forTypes;

    graphManager()->push(GraphManager::Req([gh, wk, &lock](GraphManager* gm){
      Guard guard(lock);
      gh->buildRenderable();
      
      scriptWorks()->push(
          ScriptWorkManager::Req(new Work(wk)) );
    }));
  }


  bool GameObjectManager::deleteInstance(ObjID id) {
    auto itr = gameObjects.find(id);
    if (itr != gameObjects.end()) {
      itr->second.recycling();
      gameObjects.erase(itr);
      return true;
    }
    return false;
  }


  void GameObjectManager::set(Meta &&m) {
    Guard guard(forTypes);
    auto ret = types.insert(Types::value_type(m.name, m));
    if (ret.second) {
      Debug("Game Object Meta `{}`", m.name);
    } else {
      Error("Fail Game Object Meta `{}`", m.name);
    }
  }


  void GameObjectManager::push(Req &&r) {
    q.push(std::forward<Req>(r));
  }


  bool GameObjectManager::Work::loop(double sec) {
    gameObj->onFrame(sec);

    // if (gameObj->needUpdateDisplay() && graphManager()->notBusy()) {
    //   GOH go = gameObj;
    //   graphManager()->push(GraphManager::Req([go](GraphManager* gm){
    //     go->updateDisplay(gm->getTransformManager());
    //   }));
    // }
    return flag->load() == Flag::Running;
  }


  void GameObjectManager::Work::bind(SoRef<asIScriptContext> c) {
    gameObj->bind(c);
  }


  void GameObjectManager::updateAll(GraphManager* gm, Frame& frame) {
    Guard guard(forTypes);
    auto itr = gameObjects.begin();
    auto& tfm = gm->getTransformManager();

    while (itr != gameObjects.end()) {
      GOH& go = itr->second.gameObj;
      if (go->needUpdateDisplay()) {
        go->updateDisplay(tfm);
      }
      ++itr;
    }
  }
  

  void put_object_meta(GameObjectMeta& m) {
    goManager()->set(std::move(m));
  }
  

  ObjID make_game_object(std::string &filename) {
    static std::atomic_uint32_t id = 1;
    ObjID rid = id++;
    goManager()->push(GameObjectManager::Req(
      [=](GameObjectManager* g){
        GameObjectManager::Types::iterator itr;
        if (g->findType(filename, itr)) {
          g->makeInstance(itr->second, rid);
        } else {
          Error("Cannot find game object meta name `{}`", filename);
        }
      }));
    return rid;
  }


  void remove_game_object(ObjID id) {
    goManager()->push(GameObjectManager::Req(
      [=](GameObjectManager* g){
        if (!g->deleteInstance(id)) {
          Error("Cannot delete game object `{}`", id);
        }
      }));
  }

}