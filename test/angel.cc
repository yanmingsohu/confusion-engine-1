#undef NDEBUG

#include <string>
#include <assert.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include "angelscript.h"
#include "scriptstdstring/scriptstdstring.h"
#include "spdlog/spdlog.h"
#include "physfs.h"
#include "core/fs.h"

using namespace std;
using namespace cfeg;


template<>
struct fmt::formatter<asSMessageInfo> : fmt::formatter<std::string> {
  auto format(const asSMessageInfo &msg, format_context &ctx) const -> decltype(ctx.out())
  {
    return format_to(ctx.out(), "{}({},{}): {}", 
        msg.section, msg.row, msg.col, msg.message);
  }
};


void MessageCallback(const asSMessageInfo *msg) {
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


void print(string &msg) {
  printf("%s", msg.c_str());
}


void __log(string &msg) {
  spdlog::info(msg);
}


int main() {
  FileSystem fs;

  if (!fs.mount("./test")) {
    return 1;
  }
  
  std::string filename = "hallo.as";
  FixBuffer buf;
  if (!fs.readFile(filename, buf)) {
    return 2;
  }
  
  std::cout << buf.get() << std::endl;

  spdlog::info("Angel Script v{} [{}]", asGetLibraryVersion(), asGetLibraryOptions());
  int r = 0;
  asIScriptEngine *engine = asCreateScriptEngine();

  r = engine->SetMessageCallback(asFUNCTION(MessageCallback), 0, asCALL_CDECL); 
  assert( r >= 0 ); 
  RegisterStdString(engine);
  
  r = engine->RegisterGlobalFunction(
      "void print(const string &in)", asFUNCTION(print), asCALL_CDECL); 
  assert( r >= 0 );
  r = engine->RegisterGlobalFunction(
      "void log(const string &in)", asFunctionPtr(__log), asCALL_CDECL); 
  assert( r >= 0 );

  asIScriptFunction* func = 0;
  asIScriptModule* mod = engine->GetModule("test", asGM_CREATE_IF_NOT_EXISTS);

  r = mod->AddScriptSection(filename.c_str(), buf.get(), buf.size(), 0);
  assert( r == 0 );

  r = mod->Build();
  assert( r >= 0 );

  printf("Function count %d \n", mod->GetFunctionCount());

  func = mod->GetFunctionByName("main");
  assert(func);

  asIScriptContext* ctx = engine->CreateContext();
  ctx->Prepare(func);
  r = ctx->Execute();
  if( r != asEXECUTION_FINISHED )
  {
    if( r == asEXECUTION_EXCEPTION )
    {
      spdlog::error("An exception {}\n", ctx->GetExceptionString());
    }
  }

  func->Release();
  ctx->Release();
  engine->ShutDownAndRelease();

  printf("\n  bye.\n");
  return r;
}