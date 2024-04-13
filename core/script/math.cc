#include <cmath>
#include "core/config.h"
#include "core/script/script_import.h"
#include "core/log.h"

namespace cfeg {

  
  #define GFf(n, c, rs, ps, rc, pc) \
      glb_func(#rs " math::" #n  #ps , (rc(*)pc)(c))
  #define GF(n, c, rs, ps, rc, pc)  GFf(n, std::c, rs, ps, rc, pc)
  #define GFs(n, c, r, p)           GF(n, c, r, p, r, p)

  #define f1f(n,c)    GFs(n,c, float, (float))
  #define d1d(n,c)    GFs(n,c, double, (double))
  #define df1(n)      f1f(n, n##f); d1d(n, n##l)
  #define df1s(n)     f1f(n, n); d1d(n, n)

  #define f2f(n,c)    GFs(n,c, float, (float,float))
  #define d2d(n,c)    GFs(n,c, double, (double,double))
  #define df2(n)      f2f(n, n##f); d2d(n, n##l)
  #define df2s(n)     f2f(n, n); d2d(n, n)

  #define f2fio(n, c) GF(n,c, float, (float,int &out), float, (float,int*))
  #define d2dio(n, c) GF(n,c, double, (double,int &out), double, (double,int*))
  #define df2io(n)    f2fio(n, n##f); d2dio(n, n##l)

  #define f2fi(n, c)  GFs(n,c, float, (float,int))
  #define d2di(n, c)  GFs(n,c, double, (double,int))
  #define df2i(n)     f2fi(n, n##f); d2di(n, n##l)

  #define f2ffo(n,c)  GF(n,c, float, (float,float &out), float, (float,float*))
  #define d2ddo(n,c)  GF(n,c, double, (double,double &out), double, (double,double*))
  #define df2dfo(n)   f2ffo(n, n##f); d2ddo(n, n##l)

  #define i1f(n, c)   GFs(n,c, int, (float))
  #define i1d(n, c)   GFs(n,c, int, (double))
  #define i1df(n)     i1f(n, n##f); i1d(n, n##l)
  #define i1dfs(n)    i1f(n, n); i1d(n, n)

  #define b1f(n, c)   GFs(n,c, bool, (float))
  #define b1d(n, c)   GFs(n,c, bool, (double))
  #define b1dfs(n)    b1f(n, n); b1d(n, n)

  #define b2f(n, c)   GFs(n,c, bool, (float,float))
  #define b2d(n, c)   GFs(n,c, bool, (double,double))
  #define b2dfs(n)    b2f(n, n); b2d(n, n)

  #define i1i(n,c)    GFs(n,c, int, (int))
  #define l1l(n,c)    GF(n,c, int64, (int64), long, (long))
  #define il1s(n)     i1i(n, n); l1l(n, n)

  #define dt2ii(n,c)  GF(n,c, div_t, (int,int), std::div_t, (int,int))
  #define dt2ll(n,c)  GF(n,c, ldiv_t, (int64,int64), std::ldiv_t, (long,long))
  #define dtlt2(n)    dt2ii(n, n); dt2ll(n, n)

  #define f3ffio(n,c) GF(n,c, float, (float,float,int &out), float, (float,float,int*))
  #define d3ddio(n,c) GF(n,c, double, (double,double,int &out), double, (double,double,int*))
  #define df3dfio(n)  f3ffio(n,n); d3ddio(n,n)

  #define f3fff(n,c)  GFs(n, c, float, (float,float,float))
  #define d3ddd(n,c)  GFs(n, c, double, (double,double,double))
  #define df3df(n)    f3fff(n,n##f); d3ddd(n,n##l)

  #define df2stp(n,r) { \
                        auto fn = wrap_s<r, n>; \
                        GFf(n, fn, r, (string& in), r, (std::string&)); \
                      }
  #define df1st(n)    df2stp(n##f, float);\
                      df2stp(n, double)

  template<class T>
  static void typeDiv(const char* name, const char* type) {
    ClassInfo<T> div_t(name);
    div_t.podValue(asOBJ_APP_CLASS_ALLINTS);
    div_t.genConstruct();
    div_t.genDestruct();
    div_t.opAssignConstruct();
    div_t.prop(type, "quot", asOFFSET(T, quot));
    div_t.prop(type, "rem", asOFFSET(T, rem));
  }

  template<class R, R(*Func)(const char*)>
  static inline R wrap_s(std::string& s) {
    return Func(s.c_str());
  }

  /**
   * see: https://en.cppreference.com/w/cpp/numeric/math
   * like: math::sin(3.14)
   */
  void script_math_module() {
    Namespace ns("math");

    typeDiv<std::div_t>("div_t", "int");
    typeDiv<std::ldiv_t>("ldiv_t", "int64");

    il1s(abs);
    dtlt2(div);

    df1s(abs);
    df1s(fabs);
    df2s(fmod);
    df2s(remainder);
    df3dfio(remquo);
    df3df(fma);
    df2(fmax);
    df2(fmin);
    df2(fdim);
    df1st(nan);

    df1s(exp);
    df1s(exp2);
    df1s(expm1);
    df1s(log);
    df1s(log10);
    df1s(log2);
    df1s(log1p);

    df1(sin);
    df1(cos);
    df1(tan);
    df1(asin);
    df1(acos);
    df1(atan);
    df2(atan2);

    df1(sinh);
    df1(cosh);
    df1(tanh);
    df1(asinh);
    df1(acosh);
    df1(atanh);

    df1(erf);
    df1(erfc);
    df1(tgamma);
    df1(lgamma);

    df1(ceil);
    df1(floor);
    df1(trunc);
    df1(round);
    df1(nearbyint);
    df1(rint);

    df2io(frexp);
    df2i(ldexp);
    df2dfo(modf);
    df2i(scalbn);
    i1df(ilogb);
    df1(logb);
    df2(nextafter);
    df2(copysign);

    i1dfs(fpclassify);
    b1dfs(isfinite);
    b1dfs(isinf);
    b1dfs(isnan);
    b1dfs(isnormal);
    b1dfs(signbit);
    b2dfs(isgreater);
    b2dfs(isgreaterequal);
    b2dfs(isless);
    b2dfs(islessequal);
    b2dfs(islessgreater);
    b2dfs(isunordered);
  }

}