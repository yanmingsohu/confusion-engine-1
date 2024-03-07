#include "core/config.h"
#include "core/script/script_import.h"
#include "core/gobj.h"
#include "core/bus/bus.h"

namespace cfeg {

  void script_game_object() {
    using GOM = bus::GameObjectMeta;
    ClassInfo<GOM> game_object_meta("GameObjectMeta");
    game_object_meta.objValue();
    game_object_meta.prop("string name", asOFFSET(GOM, name));
    game_object_meta.prop("string script", asOFFSET(GOM, script));
    game_object_meta.prop("string primitive", asOFFSET(GOM, primitive));
    
    glb_func("void put_object_meta(GameObjectMeta &in)", bus::put_object_meta);
    glb_func("uint make_game_object(string &in)", bus::make_game_object);
  }

}