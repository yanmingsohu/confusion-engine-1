#include <stdio.h>
#include <numbers>
#include "math/mat4.h"
#include "math/vec3.h"
#include "core/types.h"

using Mat4 = filament::math::mat4;
using Vec3 = filament::math::vec3<double>;

void print(const char* title, Mat4& m) {
  printf("[%s]\n", title);
  printf("  %f %f %f %f \n", m[0][0], m[0][1], m[0][2], m[0][3]);
  printf("  %f %f %f %f \n", m[1][0], m[1][1], m[1][2], m[1][3]);
  printf("  %f %f %f %f \n", m[2][0], m[2][1], m[2][2], m[2][3]);
  printf("  %f %f %f %f \n", m[3][0], m[3][1], m[3][2], m[3][3]);
}

void print(const char* title, Vec3& v) {
  printf("[%s] (%f,%f,%f)\n", title, v.x, v.y, v.z);
}

int main() {
  Mat4 m;
  print("ori", m);

  Vec3 v(1, 1, 1);
  m *= Mat4::translation(v);
  print("translation", m);

  // cfeg::Mat4d& mm = reinterpret_cast<cfeg::Mat4d&>(m);
  // printf("arr: %s", mm.toString().c_str());

  // https://www.desmos.com/3d/
  m *= Mat4::rotation(std::numbers::pi*2, Vec3{1,0,0});
  print("rotation", m);

  // https://www.gamedev.net/forums/topic/97011-getting-direction-vector-from-matrix/
  Vec3 dir(m[2][0], m[2][1], m[2][2]);
  // dir = filament::math::double3::normalize(dir);
  
  print("dir", dir);

  return 0;
}