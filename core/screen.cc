#include "core/screen.h"
#include "spdlog/spdlog.h"

#include "Compositor/OgreCompositorManager2.h"
#include "OgreCamera.h"
#include "OgreConfigFile.h"
#include "OgreRoot.h"
#include "OgreSceneManager.h"
#include "OgreWindow.h"
#include "OgreWindowEventUtilities.h"
#include "Ogre.h"

#include "OgreD3D11Plugin.h"
#include "OgreGL3PlusPlugin.h"
#include "OgreParticleFXPlugin.h"

namespace cfeg {


  Screen::Screen() {
  }


  Screen::~Screen() {
  }


  bool Screen::init() {
    return false;
  }


  bool Screen::oneFrame() {
    return false;
  }
  
} // namespace cfeg
