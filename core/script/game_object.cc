#include "core/config.h"
#include "core/script/script_import.h"
#include "core/gobj.h"
#include "core/bus/bus.h"

namespace cfeg {

  /**
   * GameObjectMeta t1;
   * t1.name = "camera";
   * t1.primitive = "object/camera.obj";
   * t1.script = "object/camera.as";
   * put_object_meta(t1);
   * uint id = make_game_object("camera");
   */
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


  /**
   * class CZombie : IGameLogic {
   *   void onFrame(double sec) {...}
   * }
   */
  void script_gameobj_interface() {
    InterfaceInfo gl("IGameLogic");
    gl.method("void onFrame(double)");
    gl.method("string primitiveFile()");
  }

}