#pragma once
#include "core/script/script_import.h"

#include "magic_enum/magic_enum.hpp"
#include <string>
#include <functional>

namespace cfeg::Enum {

  using NameFilter = std::function<std::string(std::string&&)>;


  std::string default_f(std::string&& s);
  NameFilter removePrefixS(std::string prefix);
  NameFilter removePrefix(const char prefix[]);


  template<class T>
  static void regType(const char* name_to_script, NameFilter filter = default_f) {
    constexpr std::size_t c = magic_enum::enum_count<T>();
    constexpr auto ns = magic_enum::enum_names<T>();
    constexpr auto vs = magic_enum::enum_values<T>();

    EnumInfo ei(name_to_script);
    for (int i=0; i<c; ++i) {
      std::string fname = filter(std::string(ns[i]));
      ei.add(fname.c_str(), vs[i]);
    }
  }

}