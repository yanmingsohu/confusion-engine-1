#include "core/bus/game_object.h"
#include "core/bus/includs.h"
#include "core/primitive.h"

namespace cfeg::bus {

  using GPH = GameObjectManager::PrimitiveCache::Handle;


  GameObjectManager::GameObjectManager() : t(&GameObjectManager::run, this) {
  }


  GameObjectManager::~GameObjectManager() {
    t.join();
  }


  void GameObjectManager::run() {
    while (running()) {
      Req gr;
      if (q.wait_dequeue_timed(gr, std::chrono::seconds(1))) {
        Guard guard(forTypes);
        auto itr = types.find(gr.name);

        if (itr != types.end()) {
          makeInstance(itr->second, gr);
        } else {
          Warn("Cannot find game object type name `{}`", gr.name);
        }
      }
    }
  }


  GPH GameObjectManager::getPrimitive(GameObjectMeta &meta) {
    if (priCache.has(meta.primitive)) {
      return priCache.get(meta.primitive);
    } else {
      auto &fs = cfeg::singleton::getFilesystem();
      auto model = fs.load3dres(meta.primitive);
      auto ph = cfeg::build_3d_model(model, meta.primitive);
      return priCache.save(ph.release());
    }
  }


  void GameObjectManager::makeInstance(GameObjectMeta &meta, Req &req) {
    GPH ph = getPrimitive(meta);
    GOH gh = createGameObject(ph, req.id);
    gh->show();
    gameObjects.push_back(gh);
    //TODO: bing script 
  }


  void GameObjectManager::set(Meta &&m) {
    Guard guard(forTypes);
    types.insert(Types::value_type(m.name, m));
    Debug("Game Object Meta `{}`", m.name);
  }


  void GameObjectManager::push(Req &&g) {
    auto r = q.enqueue(g);
    assert(r && "cannot enqueue");
  }
  

  void put_object_meta(GameObjectMeta& m) {
    goManager()->set(std::move(m));
  }
  

  ObjID make_game_object(std::string &filename) {
    static std::atomic_uint32_t id = 1;
    ObjID rid = id++;
    goManager()->push(GameObjectManager::Req(filename, rid));
    return rid;
  }

}