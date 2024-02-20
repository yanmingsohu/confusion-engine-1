#include "core/helper.h"
#include "spdlog/spdlog.h"
#include "yaml-cpp/yaml.h"

namespace YAML {

  // YAML 自定义转换器
  bool convert<Level>::decode(const Node &node, Level &rhs) {
    std::string name = node.as<std::string>();
    if (name == "debug") {
      rhs = spdlog::level::debug;
    } 
    else if (name == "info") {
      rhs = spdlog::level::info;
    }
    else if (name == "trace" || name == "all") {
      rhs = spdlog::level::trace;
    }
    else if (name == "warn") {
      rhs = spdlog::level::warn;
    }
    else if (name == "err") {
      rhs = spdlog::level::err;
    }
    else if (name == "off") {
      rhs = spdlog::level::trace;
    } 
    else {
      return false;
    }
    return true;
  }

}