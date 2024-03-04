#include "core/log.h"
#include <memory>

namespace cfeg {

  static spdlog::logger* __init() {
    spdlog::logger* log = spdlog::default_logger_raw();
    auto formatter = std::make_unique<spdlog::pattern_formatter>();
    formatter->set_pattern("%H:%M:%S.%e -%6t %L] %^%v%$");
    log->set_formatter(std::move(formatter));
    return log;
  }

  spdlog::logger* getLogger() {
    static spdlog::logger* log = __init();
    return log;
  }

}
