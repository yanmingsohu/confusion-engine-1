#pragma once
#define YAML_CPP_STATIC_DEFINE 


class NoCopy {
protected:
  virtual ~NoCopy() {}
public:
  NoCopy() {}
private:
  NoCopy(const NoCopy&) = delete;
  void operator=(const NoCopy&) = delete;
};