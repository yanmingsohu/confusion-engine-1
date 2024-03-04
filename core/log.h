#pragma once
#include "core/config.h"
#include "spdlog/spdlog.h"
#include <memory>

// 不应该在 .h 文件中引入这个文件
namespace cfeg {

   spdlog::logger* getLogger();

  template<typename... T>
  inline void Log(spdlog::level::level_enum lvl, spdlog::format_string_t<T...> fmt, T &&...args) {
    getLogger()->log(lvl, fmt, std::forward<T>(args)...);
  }

  template<typename... T>
  inline void Trace(spdlog::format_string_t<T...> fmt, T &&...args) {
    getLogger()->trace(fmt, std::forward<T>(args)...);
  }

  template<typename... T>
  inline void Debug(spdlog::format_string_t<T...> fmt, T &&...args) {
    getLogger()->debug(fmt, std::forward<T>(args)...);
  }

  template<typename... T>
  inline void Info(spdlog::format_string_t<T...> fmt, T &&...args) {
    getLogger()->info(fmt, std::forward<T>(args)...);
  }

  template<typename... T>
  inline void Warn(spdlog::format_string_t<T...> fmt, T &&...args) {
    getLogger()->warn(fmt, std::forward<T>(args)...);
  }

  template<typename... T>
  inline void Error(spdlog::format_string_t<T...> fmt, T &&...args) {
    getLogger()->error(fmt, std::forward<T>(args)...);
  }

  template<typename... T>
  inline void Critical(spdlog::format_string_t<T...> fmt, T &&...args) {
    getLogger()->critical(fmt, std::forward<T>(args)...);
  }

  inline void set_log_level(spdlog::level::level_enum lvl) {
    getLogger()->set_level(lvl);
  }
  
  // #define Log       spdlog::log
  // #define Trace     spdlog::trace
  // #define Debug     spdlog::debug
  // #define Info      spdlog::info
  // #define Warn      spdlog::warn
  // #define Error     spdlog::error
  // #define Critical  spdlog::critical

}
