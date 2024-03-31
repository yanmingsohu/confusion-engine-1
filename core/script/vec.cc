#include "core/config.h"
#include "core/script/script_import.h"
#include "core/types.h"

namespace cfeg {

  template<class V, class P>
  static void vec3_ins(ClassInfo<V> &s, const char* tp) {
    s.prop(tp, "z", asOFFSET(V, z));
    s.prop(tp, "b", asOFFSET(V, b));

    char funDecl[255];
    snprintf(funDecl, sizeof(funDecl), "void set(%s,%s,%s)", tp, tp, tp);
    s.method(funDecl, asMETHODPR(V, set, (P,P,P), void));
  }


  template<class V, class P>
  static void vec4_ins(ClassInfo<V> &s, const char* tp) {
    vec3_ins<V,P>(s, tp);
    s.prop(tp, "w", asOFFSET(V, w));
    s.prop(tp, "a", asOFFSET(V, a));

    char funDecl[255];
    snprintf(funDecl, sizeof(funDecl), "void set(%s,%s,%s,%s)", tp, tp, tp, tp);
    s.method(funDecl, asMETHODPR(V, set, (P,P,P,P), void));
  }


  template<class V>
  static void def_vec_type_ins(const char* name, const char* scriptType,
      void fn4(ClassInfo<V>&, const char*) =0) {
    ClassInfo<V> s(name);
    s.objValue();
    s.method("string toString()", asMETHOD(V, toString));
    s.prop(scriptType, "x", asOFFSET(V, x));
    s.prop(scriptType, "y", asOFFSET(V, y));
    s.prop(scriptType, "r", asOFFSET(V, r));
    s.prop(scriptType, "g", asOFFSET(V, g));
    if (fn4) {
      fn4(s, scriptType);
    }
  }


  /**
   * Vec3f eye;
   * eye.set(0, 0, 3.0);
   * eye.x; eye.y; eye.z;
   * 
   * Vec4d n;
   * n.set(0, 1, 2, 3);
   * n.w; n.a;
   */
  void script_vec_types() {
    def_vec_type_ins<Vec4d >("Vec4d",  "double",  vec4_ins<Vec4d,  double>);
    def_vec_type_ins<Vec4f >("Vec4f",  "float",   vec4_ins<Vec4f,  float>);
    def_vec_type_ins<Vec4i >("Vec4i",  "int",     vec4_ins<Vec4i,  int32_t>);
    def_vec_type_ins<Vec4ui>("Vec4ui", "int",     vec4_ins<Vec4ui, uint32_t>);
    def_vec_type_ins<Vec4l >("Vec4l",  "int64",   vec4_ins<Vec4l,  int64_t>);
    def_vec_type_ins<Vec4ul>("Vec4ul", "uint64",  vec4_ins<Vec4ul, uint64_t>);

    def_vec_type_ins<Vec3d >("Vec3d",  "double",  vec3_ins<Vec3d,  double>);
    def_vec_type_ins<Vec3f >("Vec3f",  "float",   vec3_ins<Vec3f,  float>);
    def_vec_type_ins<Vec3i >("Vec3i",  "int",     vec3_ins<Vec3i,  int32_t>);
    def_vec_type_ins<Vec3ui>("Vec3ui", "int",     vec3_ins<Vec3ui, uint32_t>);
    def_vec_type_ins<Vec3l >("Vec3l",  "int64",   vec3_ins<Vec3l,  int64_t>);
    def_vec_type_ins<Vec3ul>("Vec3ul", "uint64",  vec3_ins<Vec3ul, uint64_t>);
  }

}