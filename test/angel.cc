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

using namespace std;


void print(string &msg) {
  printf("%s", msg.c_str());
}


void log(string &msg) {
  spdlog::info(msg);
}


template<>
struct fmt::formatter<asSMessageInfo> : fmt::formatter<std::string> {
  auto format(const asSMessageInfo &msg, format_context &ctx) const -> decltype(ctx.out())
  {
    return format_to(ctx.out(), "aScript {}({}/{}): {}", 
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


int main() {
  PHYSFS_init(NULL);
  if (!PHYSFS_mount("./test", "/", 1)) {
    spdlog::error("cannot mount fs");
    return 1;
  }

  auto file = PHYSFS_openRead("hallo.as");
  if (!file) {
    spdlog::error("cannot open file");
    return 2;
  }
  const PHYSFS_sint64 fsize = PHYSFS_fileLength(file);
  char *buf = new char[fsize];
  PHYSFS_readBytes(file, buf, fsize);

  ifstream myfile("test/hallo.as");

  string code(buf, fsize);
  std::cout << code << std::endl;

  int r = 0;
  asIScriptEngine *engine = asCreateScriptEngine();

  r = engine->SetMessageCallback(asFUNCTION(MessageCallback), 0, asCALL_CDECL); 
  assert( r >= 0 ); 
  RegisterStdString(engine);
  
  r = engine->RegisterGlobalFunction(
      "void print(const string &in)", asFUNCTION(print), asCALL_CDECL); 
  assert( r >= 0 );
  r = engine->RegisterGlobalFunction(
      "void log(const string &in)", asFUNCTION(log), asCALL_CDECL); 
  assert( r >= 0 );

  asIScriptFunction* func = 0;
  asIScriptModule* mod = engine->GetModule("test", asGM_CREATE_IF_NOT_EXISTS);

  r = mod->AddScriptSection("s1", code.c_str(), code.size(), 0);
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
  PHYSFS_deinit();
  delete buf;

  printf("\n  bye.\n");
  return r;
}