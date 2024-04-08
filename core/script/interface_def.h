#pragma once

class asIScriptFunction;
class asITypeInfo;


namespace cfeg {

  struct GoLogicInf {
    static inline const char *Sname[] = {
       "void onFrame(double)"
      ,"void onMaterial(matr::Binding@)"
      ,"void bind(GameObject@)"
      ,"void unbind()"
    };

    enum Func {
      onFrame,
      onMaterial,
      bind,
      unbind,
    };

    static const char* get(Func);
    static asIScriptFunction* get(asITypeInfo* t, GoLogicInf::Func);
  };

}