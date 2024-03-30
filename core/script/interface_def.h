#pragma once

class asIScriptFunction;
class asITypeInfo;


namespace cfeg {

  struct GoLogicInf {
    static inline const char *Sname[] = {
      "void onFrame(double)",
      "void bind(GameObject@)",
      "void unbind()",
    };

    enum Func {
      onFrame,
      bind,
      unbind,
    };

    static const char* get(Func);
    static asIScriptFunction* get(asITypeInfo* t, GoLogicInf::Func);
  };

}