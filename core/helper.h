#pragma once
#include "core/config.h"
#include "spdlog/spdlog.h"
#include "yaml-cpp/yaml.h"

namespace YAML {

  using Level = spdlog::level::level_enum;

  // YAML 自定义转换器
  template<> 
  struct convert<Level> {
    static bool decode(const Node& node, Level& rhs);
  };

}