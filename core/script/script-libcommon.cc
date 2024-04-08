#include "core/config.h"
#include "core/singleton.h"
#include "core/log.h"
#include "core/script/script_import.h"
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

  
  void script_vec_types();
  void script_game_object();
  void script_screen();
  void script_misc_functions();
  void script_math_module();
  void script_material();
  void script_input();


  void initScriptEngine() {
    api::GlobalWriterScope __gw;
    asIScriptEngine &engine = singleton::getScriptEngine();
    engine.SetMessageCallback(asFUNCTION(onMsg), 0, asCALL_CDECL);
    RegisterStdString(&engine);

    script_vec_types();
    script_screen();
    script_misc_functions();
    script_math_module();
    script_material();
    script_game_object();
    script_input();
  }

}
