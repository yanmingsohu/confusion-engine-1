#include "Compositor/OgreCompositorManager2.h"
#include "OgreCamera.h"
#include "OgreConfigFile.h"
#include "OgreRoot.h"
#include "OgreSceneManager.h"
#include "OgreWindow.h"
#include "OgreWindowEventUtilities.h"
#include "spdlog/spdlog.h"

#include "OgreD3D11Plugin.h"
#include "OgreGL3PlusPlugin.h"
#include "OgreParticleFXPlugin.h"

class MyWindowEventListener final : public Ogre::WindowEventListener
{
    bool mQuit;

public:
    MyWindowEventListener() : mQuit( false ) {}
    void windowClosed( Ogre::Window *rw ) override { mQuit = true; }
    bool getQuit() const { return mQuit; }
};


static void screen() {
  Ogre::D3D11Plugin d11;
  Ogre::GL3PlusPlugin gl3;
  Ogre::ParticleFXPlugin fx;

  Ogre::Root root;

  root.installPlugin(&d11, 0);
  root.installPlugin(&gl3, 0);
  root.installPlugin(&fx, 0);

  // if( !root.showConfigDialog() ) {
  //   spdlog::info("config closed");
  //   return;
  // }
  
  auto render = root.getRenderSystemByName(d11.getName());
  root.setRenderSystem(render);
  // root.getRenderSystem()->setConfigOption( "sRGB Gamma Conversion", "Yes" );
  Ogre::Window *window = root.initialise( true, "Tutorial 00: Basic" );
  MyWindowEventListener myWindowEventListener;
  Ogre::WindowEventUtilities::
  addWindowEventListener( window, &myWindowEventListener );
  spdlog::info("init");

  for(int gap = 0;;) {
    if (++gap > 10) {
      Ogre::WindowEventUtilities::messagePump();
      if (myWindowEventListener.getQuit()) {
        break;
      }
      gap = 0;
    }

    if(!root.renderOneFrame()) {
      break;
    }
  }

  Ogre::WindowEventUtilities::
  removeWindowEventListener( window, &myWindowEventListener );
}


int main() {
  spdlog::info("starting");

  try {
    screen();
  } catch (Ogre::Exception &e) {
    spdlog::error("Ogre {} {} {} {}/{}", 
      e.what(), e.getFile(), e.getSource(), 
      e.getLine(), e.getNumber());
  }

  spdlog::info("\n\n bye.\n");
  return 0;
}