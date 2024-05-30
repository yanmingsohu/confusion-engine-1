#include <Cocoa/Cocoa.h>
#include <QuartzCore/QuartzCore.h>

#include "SDL3/SDL.h"
#include "core/backend.h"
// #include "SDL3/SDL_syswm.h" not exists


// see: filament/libs/filamentapp/src/NativeWindowHelperCocoa.mm
void* setUpMetalLayer(NSView* view) {
    [view setWantsLayer:YES];
    CAMetalLayer* metalLayer = [CAMetalLayer layer];
    metalLayer.bounds = view.bounds;
    metalLayer.drawableSize = [view convertSizeToBacking:view.bounds.size];
    metalLayer.contentsScale = view.window.backingScaleFactor;
    metalLayer.opaque = YES;
    [view setLayer:metalLayer];
    return metalLayer;
}


void* getNativeWindow(SDL_Window* sdlWindow) {
    auto native_win = SDL_GetProperty(
        SDL_GetWindowProperties(sdlWindow), HWND_PROP, NULL);
    NSWindow* win = (NSWindow*) native_win;
    NSView* view = [win contentView];
    [win setColorSpace:[NSColorSpace sRGBColorSpace]];
    
  #if (BACKEND_DRV == __OPEN_GL_DRV)
    [view setWantsBestResolutionOpenGLSurface:YES];
    // [view NSHighResolutionCapable:NO];
    return view;

  #elif (BACKEND_DRV == __METAL_DRV)
    // SDL_MetalView view = SDL_Metal_CreateView(sdlWindow);
    // return SDL_Metal_GetLayer(view);
    return setUpMetalLayer(view);

  #else
    #error Cannot support backend.
  #endif
}


void* resizeMetalLayer(void* nativeView) {
    NSView* view = (NSView*) nativeView;
    CAMetalLayer* metalLayer = (CAMetalLayer*) view.layer;
    CGSize viewSize = view.bounds.size;
    NSSize newDrawableSize = [view convertSizeToBacking:view.bounds.size];
    metalLayer.drawableSize = newDrawableSize;
    metalLayer.contentsScale = view.window.backingScaleFactor;
    return metalLayer;
}