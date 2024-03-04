#include "core/config.h"
#include "core/script.h"
#include "core/gobj.h"
#include "core/singleton.h"
#include "core/bus.h"
#include "spdlog/spdlog.h"
#include "angelscript.h"
#include "scriptstdstring/scriptstdstring.h"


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
  }

}
