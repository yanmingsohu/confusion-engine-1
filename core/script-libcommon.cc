#include "core/config.h"
#include "core/script.h"
#include "core/gobj.h"
#include "core/singleton.h"
#include "core/bus/bus.h"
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

    enum Options {
      BEV_CONSTRUCT = 1,
      BEV_DESTRUCT = 1<<1,
      ASSIGN_CONSTRUCT = 1<<2,
    };

    ClassInfo(const char* n) : engine(singleton::getScriptEngine()), name(n) {
    }

    void objGlobalRef() {
      engine.RegisterObjectType(name, 0, asOBJ_REF | asOBJ_NOCOUNT);
    }

    void objValue(uint64_t o = BEV_CONSTRUCT|BEV_DESTRUCT|ASSIGN_CONSTRUCT) {
      engine.RegisterObjectType(name, sizeof(T), asOBJ_VALUE);
      if (o & BEV_CONSTRUCT) {
        genConstruct();
      }
      if (o & BEV_DESTRUCT) {
        genDestruct();
      }
      if (o & ASSIGN_CONSTRUCT) {
        opAssignConstruct();
      }
    }

    void genCounter() {
      engine.RegisterObjectBehaviour(name, asBEHAVE_ADDREF, 
        "void f()", asMETHOD(T,AddRef), asCALL_THISCALL);
      engine.RegisterObjectBehaviour(name, asBEHAVE_RELEASE, 
        "void f()", asMETHOD(T,Release), asCALL_THISCALL);
    }

    void genConstruct() {
      engine.RegisterObjectBehaviour(
        name, asBEHAVE_CONSTRUCT, "void f()", 
        asFUNCTION(constructor), asCALL_CDECL_OBJLAST);
    }

    void genDestruct() {
      engine.RegisterObjectBehaviour(
        name, asBEHAVE_DESTRUCT, "void f()", 
        asFUNCTION(destructor), asCALL_CDECL_OBJLAST);
    }

    void opAssignConstruct() {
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

    void method(const char* decl, asSFuncPtr p, asDWORD callConv=asCALL_THISCALL) {
      engine.RegisterObjectMethod(name, decl, p, callConv);
    }
  };

  template<class F>
  inline void glb_func(const char* decl, F f, asDWORD callConv=asCALL_CDECL) {
    singleton::getScriptEngine()
      .RegisterGlobalFunction(decl, asFUNCTION(f), callConv);
  }


  static void log(std::string a) {
    spdlog::info(a);
  }
  static void dbg(std::string a) {
    spdlog::debug(a);
  }

  static void s_globalFunctions() {
    glb_func("void log(const string &in)", log);
    glb_func("void dbg(const string &in)", dbg);
    glb_func("void load_material(const string &in, const string &in)", 
      bus::load_material);
    glb_func("void load_script(const string &in, bool et=false)",
      bus::load_script);
  }


  static void s_gameObject() {
    using GOM = bus::GameObjectMeta;
    ClassInfo<GOM> game_object_meta("GameObjectMeta");
    game_object_meta.objValue();
    game_object_meta.prop("string name", asOFFSET(GOM, name));
    game_object_meta.prop("string script", asOFFSET(GOM, script));
    game_object_meta.prop("string primitive", asOFFSET(GOM, primitive));
    
    glb_func("void put_object_meta(GameObjectMeta &in)", bus::put_object_meta);
    glb_func("uint make_game_object(string &in)", bus::make_game_object);
  }


  static void set_skybox(Skybox::Inf &i) {
    singleton::getScreen().setSkybox(i);
  }

  static void s_screen() {
    ClassInfo<Texture::Inf> t("TextureInf");
    t.objValue();
    t.prop("uint width", asOFFSET(Texture::Inf, width));
    t.prop("uint height", asOFFSET(Texture::Inf, height));
    t.prop("uint depth", asOFFSET(Texture::Inf, depth));
    t.prop("uint8 levels", asOFFSET(Texture::Inf, levels));
    t.prop("uint8 samplerType", asOFFSET(Texture::Inf, samplerType));
    t.prop("uint8 format", asOFFSET(Texture::Inf, format));
    t.prop("uint8 usage", asOFFSET(Texture::Inf, usage));
    t.prop("uint8 sr", asOFFSET(Texture::Inf, sr));
    t.prop("uint8 sg", asOFFSET(Texture::Inf, sg));
    t.prop("uint8 sb", asOFFSET(Texture::Inf, sb));
    t.prop("uint8 sa", asOFFSET(Texture::Inf, sa));

    ClassInfo<Skybox::Inf> s("SkyboxInf");
    s.objValue();
    s.prop("Vec4f color", asOFFSET(Skybox::Inf, color));
    s.prop("float intensity", asOFFSET(Skybox::Inf, intensity));
    s.prop("bool sun", asOFFSET(Skybox::Inf, sun));
    s.prop("TextureInf tex", asOFFSET(Skybox::Inf, tex));

    ClassInfo<CameraInf> carmi("CameraInf");
    carmi.objValue();
    s.prop("double fov", asOFFSET(CameraInf, fov));
    s.prop("double aspect", asOFFSET(CameraInf, aspect));
    s.prop("double near", asOFFSET(CameraInf, near));
    s.prop("double far", asOFFSET(CameraInf, far));
    s.prop("bool useVertical", asOFFSET(CameraInf, useVertical));

    ClassInfo<Screen> sc("Screen");
    sc.objGlobalRef();
    sc.method("void setSkybox(SkyboxInf &in)", asMETHOD(Screen, setSkybox));
    sc.method("void setCamera(CameraInf &in)", asMETHOD(Screen, setCamera));
    sc.method("void updateCamera(Vec3f &in, Vec3f &in, Vec3f &in)",
      asMETHOD(Screen, updateCamera));

    glb_func("Screen& getScreen()", singleton::getScreen);
  }
  
  
  template<class V, class P>
  static void vec3_ins(ClassInfo<V> &s, const char* tp) {
    s.prop(tp, "z", asOFFSET(V, z));
    s.prop(tp, "b", asOFFSET(V, b));

    char funDecl[255];
    sprintf(funDecl, "void set(%s,%s,%s)", tp, tp, tp);
    s.method(funDecl, asMETHODPR(V, set, (P,P,P), void));
  }


  template<class V, class P>
  static void vec4_ins(ClassInfo<V> &s, const char* tp) {
    vec3_ins<V,P>(s, tp);
    s.prop(tp, "w", asOFFSET(V, w));
    s.prop(tp, "a", asOFFSET(V, a));

    char funDecl[255];
    sprintf(funDecl, "void set(%s,%s,%s,%s)", tp, tp, tp, tp);
    s.method(funDecl, asMETHODPR(V, set, (P,P,P,P), void));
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
