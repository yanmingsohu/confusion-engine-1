#pragma once
#include <stdint.h>
#include <string>

namespace cfeg {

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

    void set(T _x, T _y, T _z) {
      x=_x; y=_y; z=_z;
    }

    std::string toString() {
      std::string buf("Vec3{");
      buf.append(std::to_string(x)).append(",");
      buf.append(std::to_string(y)).append(",");
      buf.append(std::to_string(z));
      buf.append("}");
      return buf;
    }
  };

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

    void set(T _x, T _y, T _z) {
      x=_x; y=_y; z=_z;
    }
    void set(T _x, T _y, T _z, T _w) {
      x=_x; y=_y; z=_z; w=_w;
    }

    std::string toString() {
      std::string buf("Vec4{");
      buf.append(std::to_string(x)).append(",");
      buf.append(std::to_string(y)).append(",");
      buf.append(std::to_string(z)).append(",");
      buf.append(std::to_string(w));
      buf.append("}");
      return buf;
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


  template<class T> struct Mat44 {
    union {
      T v[16];
      T r[4][4];
    };
    Mat44() 
    : v{1,0,0,0,
        0,1,0,0,
        0,0,1,0,
        0,0,0,1}
    {
    }

    std::string toString() {
      std::string buf("Mat44{");
      for (int i=0; i<16; ++i) {
        if (i%4 == 0) buf += '\n';
        buf += std::to_string(v[i]);
        buf += ',';
      }
      buf += '}';
      return buf;
    }

    inline void getPosition(Vec3<T>& vec) {
      vec.x = v[12];
      vec.y = v[13];
      vec.z = v[14];
    }

    inline void getDirection(Vec3<T>& vec) {
      vec.x = v[8];
      vec.y = v[9];
      vec.z = v[10];
    }

    inline void getUpDirection(Vec3<T>& vec) {
      vec.x = v[4];
      vec.y = v[5];
      vec.z = v[6];
    }

    inline void getXDirection(Vec3<T>& vec) {
      vec.x = v[0];
      vec.y = v[1];
      vec.z = v[2];
    }
  };

  using Mat4f = Mat44<float>;
  using Mat4d = Mat44<double>;
}