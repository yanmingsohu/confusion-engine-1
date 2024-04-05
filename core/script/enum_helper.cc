#include "core/script/enum_helper.h"
#include <string>

namespace cfeg::Enum {

  NameFilter removePrefixS(std::string prefix) {
    const int size = prefix.size();
    return [size](std::string&& s) {
      return s.substr(size);
    };
  }


  NameFilter removePrefix(const char prefix[]) {
    constexpr int size = sizeof(prefix);
    return [size](std::string&& s) {
      return s.substr(size);
    };
  }


  std::string default_f(std::string&& s) {
    return std::move(s);
  }
}