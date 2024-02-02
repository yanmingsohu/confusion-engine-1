#pragma once

#define YAML_CPP_STATIC_DEFINE 
#define CONFUSION_ENGINE_VER_MAJ 0
#define CONFUSION_ENGINE_VER_MIN 1

class NoCopy {
protected:
  virtual ~NoCopy() {}
public:
  NoCopy() {}
private:
  NoCopy(const NoCopy&) = delete;
  void operator=(const NoCopy&) = delete;
};