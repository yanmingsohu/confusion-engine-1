#include "core/config.h"
#include "core/script.h"
#include "core/gobj.h"
#include "core/singleton.h"
#include "core/bus.h"
#include "core/log.h"
#include "core/screen.h"
#include "core/types.h"
#include "angelscript.h"
#include "scriptstdstring/scriptstdstring.h"
#include <string>

template<>
struct fmt::formatter<asSMessageInfo> : fmt::formatter<std::string> {
  auto format(const asSMessageInfo &msg, format_context &ctx) const -> decltype(ctx.out())
  {
    return format_to(ctx.out(), "{}({},{}): {}", 
        msg.section, msg.row, msg.col, msg.message);
  }
};


namespace cfeg {

  static void onMsg(const asSMessageInfo *msg) {
    switch (msg->type) {
      default:
      case asMSGTYPE_INFORMATION:
        spdlog::info(*msg);
        break;
      case asMSGTYPE_WARNING:
        spdlog::warn(*msg);
        break;
      case asMSGTYPE_ERROR: 
        spdlog::error(*msg);
        break; 
    }
  }


  template<class T>
  class ClassInfo {
  private:
    asIScriptEngine &engine;
    const char* name;

    static void constructor(void *memory) {
      new(memory) T();
    }
  
    static void destructor(void *memory) {
      ((T*)memory)->~T();
    }

  public:
    using C = T;
    ClassInfo(const char* n) : engine(singleton::getScriptEngine()), name(n) {
    }

    void objValue() {
      engine.RegisterObjectType(name, sizeof(T), asOBJ_VALUE);
      engine.RegisterObjectBehaviour(
        name, asBEHAVE_CONSTRUCT, "void f()", 
        asFUNCTION(constructor), asCALL_CDECL_OBJLAST);
      engine.RegisterObjectBehaviour(
        name, asBEHAVE_DESTRUCT, "void f()", 
        asFUNCTION(destructor), asCALL_CDECL_OBJLAST);

      char def[255];
      sprintf(def, "%s& opAssign(%s &in)", name, name);
      // 默认赋值构造函数
      engine.RegisterObjectMethod(
        name, def, asMETHODPR(T, operator=, (const T&), T&), asCALL_THISCALL);
    }

    void prop(const char* declaration, int byteOffset) {
      engine.RegisterObjectProperty(name, declaration, byteOffset);
    }

    void prop(const char* type, const char* var, int byteOffset) {
      char declaration[99];
      sprintf(declaration, "%s %s", type, var);
      engine.RegisterObjectProperty(name, declaration, byteOffset);
    }

    void method(const char* decl, asSFuncPtr p, asDWORD callConv) {
      engine.RegisterObjectMethod(name, decl, p, callConv);
    }
  };


  static void log(std::string a) {
    spdlog::info(a);
  }
  static void dbg(std::string a) {
    spdlog::debug(a);
  }

  static void s_globalFunctions() {
    auto &e = singleton::getScriptEngine();
    e.RegisterGlobalFunction(
      "void log(const string &in)", asFUNCTION(log), asCALL_CDECL); 

    e.RegisterGlobalFunction(
      "void dbg(const string &in)", asFUNCTION(dbg), asCALL_CDECL); 

    e.RegisterGlobalFunction(
      "void load_material(const string &in, const string &in)", 
      asFUNCTION(bus::load_material), asCALL_CDECL); 
  }


  static void s_gameObject() {
    auto &e = singleton::getScriptEngine();
    using GOM = bus::GameObjectMeta;
    ClassInfo<GOM> game_object_meta("GameObjectMeta");
    game_object_meta.objValue();
    game_object_meta.prop("string name", asOFFSET(GOM, name));
    game_object_meta.prop("string script", asOFFSET(GOM, script));
    game_object_meta.prop("string primitive", asOFFSET(GOM, primitive));
    
    e.RegisterGlobalFunction(
      "void put_object_meta(GameObjectMeta &in)", 
      asFUNCTION(bus::put_object_meta), asCALL_CDECL);

    e.RegisterGlobalFunction(
      "uint make_game_object(string &in)",
      asFUNCTION(bus::make_game_object), asCALL_CDECL);
  }


  static void set_skybox(Skybox::Inf &i) {
    singleton::getScreen().setSkybox(i);
  }

  static void s_screen() {
    using Ti = Texture::Inf;
    ClassInfo<Ti> t("TextureInf");
    t.objValue();
    t.prop("uint width", asOFFSET(Ti, width));
    t.prop("uint height", asOFFSET(Ti, height));
    t.prop("uint depth", asOFFSET(Ti, depth));
    t.prop("uint8 levels", asOFFSET(Ti, levels));
    t.prop("uint8 samplerType", asOFFSET(Ti, samplerType));
    t.prop("uint8 format", asOFFSET(Ti, format));
    t.prop("uint8 usage", asOFFSET(Ti, usage));
    t.prop("uint8 sr", asOFFSET(Ti, sr));
    t.prop("uint8 sg", asOFFSET(Ti, sg));
    t.prop("uint8 sb", asOFFSET(Ti, sb));
    t.prop("uint8 sa", asOFFSET(Ti, sa));

    using SKi = Skybox::Inf; 
    ClassInfo<SKi> s("SkyboxInf");
    s.objValue();
    s.prop("Vec4f color", asOFFSET(SKi, color));
    s.prop("float intensity", asOFFSET(SKi, intensity));
    s.prop("bool sun", asOFFSET(SKi, sun));
    s.prop("TextureInf tex", asOFFSET(SKi, tex));

    auto &e = singleton::getScriptEngine();
    e.RegisterGlobalFunction(
      "void set_skybox(SkyboxInf &in)",
      asFUNCTION(set_skybox), asCALL_CDECL);
  }
  
  
  template<class V, class P>
  static void vec3_ins(ClassInfo<V> &s, const char* tp) {
    s.prop(tp, "z", asOFFSET(V, z));
    s.prop(tp, "b", asOFFSET(V, b));

    char funDecl[255];
    sprintf(funDecl, "void set(%s,%s,%s)", tp, tp, tp);
    s.method(funDecl, asMETHODPR(V, set, (P,P,P), void), asCALL_THISCALL);
  }


  template<class V, class P>
  static void vec4_ins(ClassInfo<V> &s, const char* tp) {
    vec3_ins<V,P>(s, tp);
    s.prop(tp, "w", asOFFSET(V, w));
    s.prop(tp, "a", asOFFSET(V, a));

    char funDecl[255];
    sprintf(funDecl, "void set(%s,%s,%s,%s)", tp, tp, tp, tp);
    s.method(funDecl, asMETHODPR(V, set, (P,P,P,P), void), asCALL_THISCALL);
  }


  template<class V>
  static void def_vec_type_ins(const char* name, const char* scriptType,
      void fn4(ClassInfo<V>&, const char*) =0) {
    ClassInfo<V> s(name);
    s.objValue();
    s.prop(scriptType, "x", asOFFSET(V, x));
    s.prop(scriptType, "y", asOFFSET(V, y));
    s.prop(scriptType, "r", asOFFSET(V, r));
    s.prop(scriptType, "g", asOFFSET(V, g));
    if (fn4) {
      fn4(s, scriptType);
    }
  }


  static void s_vec_types() {
    def_vec_type_ins<Vec4d>("Vec4d", "double", vec4_ins<Vec4d, double>);
    def_vec_type_ins<Vec4f>("Vec4f", "float", vec4_ins<Vec4f, float>);
    def_vec_type_ins<Vec4i>("Vec4i", "int", vec4_ins<Vec4i, int32_t>);
    def_vec_type_ins<Vec4ui>("Vec4ui", "int", vec4_ins<Vec4ui, uint32_t>);
    def_vec_type_ins<Vec4l>("Vec4l", "int64", vec4_ins<Vec4l, int64_t>);
    def_vec_type_ins<Vec4ul>("Vec4ul", "uint64", vec4_ins<Vec4ul, uint64_t>);

    def_vec_type_ins<Vec3d>("Vec3d", "double", vec3_ins<Vec3d, double>);
    def_vec_type_ins<Vec3f>("Vec3f", "float", vec3_ins<Vec3f, float>);
    def_vec_type_ins<Vec3i>("Vec3i", "int", vec3_ins<Vec3i, int32_t>);
    def_vec_type_ins<Vec3ui>("Vec3ui", "int", vec3_ins<Vec3ui, uint32_t>);
    def_vec_type_ins<Vec3l>("Vec3l", "int64", vec3_ins<Vec3l, int64_t>);
    def_vec_type_ins<Vec3ul>("Vec3ul", "uint64", vec3_ins<Vec3ul, uint64_t>);
  }
  

  void initScriptEngine() {
    asIScriptEngine &engine = singleton::getScriptEngine();
    engine.SetMessageCallback(asFUNCTION(onMsg), 0, asCALL_CDECL);
    RegisterStdString(&engine);

    s_vec_types();
    s_gameObject();
    s_screen();
    s_globalFunctions();
  }

}
