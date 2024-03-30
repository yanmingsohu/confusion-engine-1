#include "core/config.h"
#include "core/script/script_import.h"
#include "core/gobj.h"
#include "core/bus/bus.h"
#include "core/script/ref.h"
#include "core/script/script.h"
#include "core/script/interface_def.h"

namespace cfeg {

  static SoRef<asITypeInfo> typeIGameLogic;


  /**
   * GameObjectMeta t1;
   * t1.name = "camera";
   * t1.primitive = "object/camera.obj";
   * t1.script = "object/camera.as";
   * t1.logic = "CZombie";
   * t1.moduleName = __module;
   * put_object_meta(t1);
   */
  static void object_meta_inf() {
    using GOM = bus::GameObjectMeta;
    ClassInfo<GOM> game_object_meta("GameObjectMeta");
    game_object_meta.objValue();
    game_object_meta.prop("string name", asOFFSET(GOM, name));
    game_object_meta.prop("string script", asOFFSET(GOM, script));
    game_object_meta.prop("string primitive", asOFFSET(GOM, primitive));
    game_object_meta.prop("string logic", asOFFSET(GOM, logic));
    game_object_meta.prop("string moduleName", asOFFSET(GOM, moduleName));
    
    glb_func("void put_object_meta(GameObjectMeta &in)", bus::put_object_meta);
  }


  /**
   * uint id = make_game_object("camera");
   */
  static void func_inf() {
    glb_func("uint make_game_object(string &in)", bus::make_game_object);
  }


  /**
   * GameObject@ a;
   * a.show();
   */
  static void game_obj_inf() {
    using O = GameObject;
    ClassInfo<O> gobj("GameObject");
    gobj.objGlobalRef();
    gobj.method("void show()", asMETHOD(O, show));
    gobj.method("void hide()", asMETHOD(O, hide));
    gobj.method("void rotation(double, Vec3d &in)", asMETHOD(O, rotation));
    gobj.method("void translation(Vec3d &in)", asMETHOD(O, translation));
    gobj.method("void scaling(Vec3d &in)", asMETHOD(O, scaling));
  }


  /**
   * class CZombie : IGameLogic {
   *   void onFrame(double sec) {...}
   *   void bind(GameObject@ g) {...}
   *   void unbind() <- option
   * }
   */
  static void game_logic_interface() {
    InterfaceInfo gl("IGameLogic");
    gl.method(GoLogicInf::get(GoLogicInf::Func::onFrame));
    gl.method(GoLogicInf::get(GoLogicInf::Func::bind));
    // option function
    // gl.method(GoLogicInf::get(GoLogicInf::Func::unbind));
    typeIGameLogic = gl.getType();
  }


  void script_game_object() {
    object_meta_inf();
    game_obj_inf();
    game_logic_interface();
    func_inf();
  }


  bool isIGameLogic(asITypeInfo* type) {
    return type && type->Implements(typeIGameLogic.get());
  }

}