#pragma once
#include "core/singleton.h"
#include "core/log.h"
#include "angelscript.h"
#include <stdio.h>
#include <new>

namespace cfeg {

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
    using ClassType = T;

    enum Options {
      BEV_CONSTRUCT     = 1,
      BEV_DESTRUCT      = 1<<1,
      ASSIGN_CONSTRUCT  = 1<<2,
    };

    ClassInfo(const char* n) : engine(singleton::getScriptEngine()), name(n) {
    }

    void objGlobalRef() {
      engine.RegisterObjectType(name, 0, asOBJ_REF | asOBJ_NOCOUNT);
    }

    void objRef() {
      engine.RegisterObjectType(name, 0, asOBJ_REF);
      genCounter();
    }

    void podValue() {
      engine.RegisterObjectType(name, sizeof(T), asOBJ_VALUE | asGetTypeTraits<T>());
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
      snprintf(def, sizeof(def), "%s& opAssign(%s &in)", name, name);
      // 默认赋值构造函数
      engine.RegisterObjectMethod(
        name, def, asMETHODPR(T, operator=, (const T&), T&), asCALL_THISCALL);
    }

    void prop(const char* declaration, int byteOffset) {
      engine.RegisterObjectProperty(name, declaration, byteOffset);
    }

    void prop(const char* type, const char* var, int byteOffset) {
      char declaration[256];
      snprintf(declaration, sizeof(declaration), "%s %s", type, var);
      engine.RegisterObjectProperty(name, declaration, byteOffset);
    }

    void method(const char* decl, asSFuncPtr p, asDWORD callConv=asCALL_THISCALL) {
      engine.RegisterObjectMethod(name, decl, p, callConv);
    }
  };


  class InterfaceInfo {
  private:
    const char* name;
    asIScriptEngine &engine;
  public:
    InterfaceInfo(const char* n) : name(n), engine(singleton::getScriptEngine()) {
      engine.RegisterInterface(name);
    }

    void method(const char* decl) {
      engine.RegisterInterfaceMethod(name, decl);
    }

    asITypeInfo* getType() {
      return engine.GetTypeInfoByName(name);
    }
  };


  class Namespace {
  private:
    asIScriptEngine &engine;
    const char* old;
  public:
    Namespace(const char* name) 
    : engine(singleton::getScriptEngine())
    , old(engine.GetDefaultNamespace()) 
    {
      engine.SetDefaultNamespace(name);
    }

    ~Namespace() {
      engine.SetDefaultNamespace(old);
    }
  };


  class EnumInfo {
  private:
    asIScriptEngine &engine;
    const char* n;
  public:
    EnumInfo(const char* name) 
        : n(name), engine(singleton::getScriptEngine()) {
      engine.RegisterEnum(name);
    }

    template<class T>
    void add(const char* item, T v) {
      engine.RegisterEnumValue(n, item, int(v));
    }
  };


  template<class F>
  inline void glb_func(const char* decl, F f, asDWORD callConv=asCALL_CDECL) {
    singleton::getScriptEngine()
      .RegisterGlobalFunction(decl, asFUNCTION(f), callConv);
  }

}