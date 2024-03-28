#pragma once
#include <stdint.h>

// #define YAML_CPP_STATIC_DEFINE 
// 关闭 DAS 智能指针的查错代码
//TODO: 启用查错
#define DAS_SMART_PTR_MAGIC 0
#define CONFUSION_ENGINE_VER_MAJ 0
#define CONFUSION_ENGINE_VER_MIN 1

#ifndef NDEBUG
  #define SPDLOG_ACTIVE_LEVEL 0
#endif

#define __debug SPDLOG_DEBUG

class NoCopy {
protected:
  virtual ~NoCopy() {}
public:
  NoCopy() {}
private:
  NoCopy(const NoCopy&) = delete;
  NoCopy(NoCopy&) = delete;
  NoCopy(const NoCopy&&) = delete;
  NoCopy(NoCopy&&) = delete;
  NoCopy& operator=(const NoCopy&) = delete;
  NoCopy& operator=(NoCopy&) = delete;
  NoCopy& operator=(const NoCopy&&) = delete;
  NoCopy& operator=(NoCopy&&) = delete;
};
