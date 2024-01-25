#undef NDEBUG

#include <string>
#include <assert.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include "angelscript.h"
#include "scriptstdstring/scriptstdstring.h"
#include "spdlog/spdlog.h"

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
  // const char* type;
  switch (msg->type) {
    default:
    case asMSGTYPE_INFORMATION:
      // type = "\033[1;31mAngelScript info";
      spdlog::info(*msg);
      break;
    case asMSGTYPE_WARNING:
      // type = "\033[1;33mAngelScript warning";
      spdlog::warn(*msg);
      break;
    case asMSGTYPE_ERROR:
      // type = "\033[1;37mAngelScript error";
      spdlog::error(*msg);
      break;
  }
  // printf("%s on %s(%d/%d) %s \033[0m\n", 
  //     type, msg->section, msg->row, msg->col, msg->message);
}


int main() {
  ifstream myfile("test/hallo.as");

  string code;
  if ( myfile.is_open() ) {
    stringstream strStream;
    strStream << myfile.rdbuf(); //read the file
    code = strStream.str();
    std::cout << code << std::endl;
  } else {
    std::cout << "cannot open code\n"; 
    return 1;
  }

  int r = 0;
  asIScriptEngine *engine = asCreateScriptEngine();

  r = engine->SetMessageCallback(asFUNCTION(MessageCallback), 0, asCALL_CDECL); 
  assert( r >= 0 ); 
  RegisterStdString(engine);
  
  r = engine->RegisterGlobalFunction("void print(const string &in)", asFUNCTION(print), asCALL_CDECL); 
  assert( r >= 0 );
  r = engine->RegisterGlobalFunction("void log(const string &in)", asFUNCTION(log), asCALL_CDECL); 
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
  assert( r == 0 );

  func->Release();
  mod->Discard();
  ctx->Release();
  engine->ShutDownAndRelease();

  printf("bye\n");
  return r;
}