#include "core/config.h"
#include "core/script/script_import.h"
#include "core/screen.h"

namespace cfeg {

  // only test
  static void set_skybox(Skybox::Inf &i) {
    singleton::getScreen().setSkybox(i);
  }


  static void texture_inf() {
    ClassInfo<Texture::Inf> t("TextureInf");
    t.objValue();
    t.prop("uint width", asOFFSET(Texture::Inf, width));
    t.prop("uint height", asOFFSET(Texture::Inf, height));
    t.prop("uint depth", asOFFSET(Texture::Inf, depth));
    t.prop("uint8 levels", asOFFSET(Texture::Inf, levels));
    t.prop("uint8 samplerType", asOFFSET(Texture::Inf, samplerType));
    t.prop("uint8 format", asOFFSET(Texture::Inf, format));
    t.prop("uint8 usage", asOFFSET(Texture::Inf, usage));
    t.prop("uint8 sr", asOFFSET(Texture::Inf, sr));
    t.prop("uint8 sg", asOFFSET(Texture::Inf, sg));
    t.prop("uint8 sb", asOFFSET(Texture::Inf, sb));
    t.prop("uint8 sa", asOFFSET(Texture::Inf, sa));
  }


  /**
   * Vec4f c;
   * c.set(0.1, 0.123, 0.25, 1.0);
   * SkyboxInf sk;
   * sk.color = c;
   */
  static void skeybox_inf() {
    ClassInfo<Skybox::Inf> s("SkyboxInf");
    s.objValue();
    s.prop("Vec4f color", asOFFSET(Skybox::Inf, color));
    s.prop("float intensity", asOFFSET(Skybox::Inf, intensity));
    s.prop("bool sun", asOFFSET(Skybox::Inf, sun));
    s.prop("TextureInf tex", asOFFSET(Skybox::Inf, tex));
  }


  /**
   * CameraInf ci;
   * ci.fov = 60;
   * s.setCamera(ci);
   */
  static void camera_inf() {
    ClassInfo<CameraInf> c("CameraInf");
    c.objValue();
    c.prop("double fov", asOFFSET(CameraInf, fov));
    c.prop("double aspect", asOFFSET(CameraInf, aspect));
    c.prop("double near", asOFFSET(CameraInf, near));
    c.prop("double far", asOFFSET(CameraInf, far));
    c.prop("bool useVertical", asOFFSET(CameraInf, useVertical));
  }


  /**
   * Screen@ s = getScreen();
   * s.setSkybox(sk);
   * s.updateCamera(...)
   */
  static void screen_inf() {
    ClassInfo<Screen> sc("Screen");
    sc.objGlobalRef();
    sc.method("void setSkybox(SkyboxInf &in)", asMETHOD(Screen, setSkybox));
    sc.method("void setCamera(CameraInf &in)", asMETHOD(Screen, setCamera));
    sc.method("void updateCamera(Vec3f &in, Vec3f &in, Vec3f &in)",
      asMETHOD(Screen, updateCamera));

    glb_func("Screen& getScreen()", singleton::getScreen);
  }


  void script_screen() {
    texture_inf();
    skeybox_inf();
    camera_inf();
    screen_inf();
  }

}