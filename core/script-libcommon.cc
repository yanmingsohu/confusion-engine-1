#include "core/config.h"
#include "core/script.h"
#include "core/gobj.h"
#include "core/singleton.h"
#include "core/bus.h"
#include "core/log.h"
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


  static void log(std::string a) {
    spdlog::info(a);
  }


  static void dbg(std::string a) {
    spdlog::debug(a);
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
  };
  

  void initScriptEngine() {
    asIScriptEngine &engine = singleton::getScriptEngine();
    engine.SetMessageCallback(asFUNCTION(onMsg), 0, asCALL_CDECL);
    RegisterStdString(&engine);

    engine.RegisterGlobalFunction(
      "void log(const string &in)", asFUNCTION(log), asCALL_CDECL); 
    engine.RegisterGlobalFunction(
      "void dbg(const string &in)", asFUNCTION(dbg), asCALL_CDECL); 
    engine.RegisterGlobalFunction(
      "void load_material(const string &in, const string &in)", 
      asFUNCTION(bus::load_material), asCALL_CDECL); 

    using GOM = bus::GameObjectMeta;
    ClassInfo<GOM> game_object_meta("GameObjectMeta");
    game_object_meta.objValue();
    game_object_meta.prop("string name", asOFFSET(GOM, name));
    game_object_meta.prop("string script", asOFFSET(GOM, script));
    game_object_meta.prop("string primitive", asOFFSET(GOM, primitive));

    engine.RegisterGlobalFunction(
      "void put_object_meta(GameObjectMeta &in)", 
      asFUNCTION(bus::put_object_meta), asCALL_CDECL);

    engine.RegisterGlobalFunction(
      "uint make_game_object(string &in)",
      asFUNCTION(bus::make_game_object), asCALL_CDECL);
  }

}
