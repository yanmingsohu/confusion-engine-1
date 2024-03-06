#pragma once
#include <stdint.h>

namespace cfeg {

  template<class T> struct Vec4 {
    union {
      struct {
        T x;
        T y;
        T z;
        T w;
      };
      struct {
        T r;
        T g;
        T b;
        T a;
      };
    };

    template<class S> T& operator=(S&& b) {
      x = b.x;
      y = b.y;
      z = b.z;
      w = b.w;
      return *this;
    }
  };

  template<class T> struct Vec3 {
    union {
      struct {
        T x;
        T y;
        T z;
      };
      struct {
        T r;
        T g;
        T b;
      };
    };

    template<class S> T& operator=(S&& b) {
      x = b.x;
      y = b.y;
      z = b.z;
      return *this;
    }
  };

  using Vec4d = Vec4<double>;
  using Vec4f = Vec4<float>;
  using Vec4i = Vec4<int32_t>;
  using Vec4ui = Vec4<uint32_t>;
  using Vec4l = Vec4<int64_t>;
  using Vec4ul = Vec4<uint64_t>;
  
  using Vec3d = Vec3<double>;
  using Vec3f = Vec3<float>;
  using Vec3i = Vec3<int32_t>;
  using Vec3ui = Vec3<uint32_t>;
  using Vec3l = Vec3<int64_t>;
  using Vec3ul = Vec3<uint64_t>;
}