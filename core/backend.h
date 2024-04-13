#pragma once

// #include "filament/Engine.h"
// #include "SDL3/SDL.h"

// Select one:
#define __OPEN_GL_DRV   1
#define __VULKAN_DRV    2
#define __METAL_DRV     3

#define BACKEND_DRV   __METAL_DRV


#if (BACKEND_DRV == __VULKAN_DRV)
  #define SDL_DRIVER_N        SDL_WINDOW_VULKAN
  #define FILAMENT_DRIVER_N   filament::Engine::Backend::VULKAN
#elif (BACKEND_DRV == __OPEN_GL_DRV)
  #define SDL_DRIVER_N        SDL_WINDOW_OPENGL
  #define FILAMENT_DRIVER_N   filament::Engine::Backend::OPENGL
#elif (BACKEND_DRV == __METAL_DRV)
  #define SDL_DRIVER_N        SDL_WINDOW_METAL
  #define FILAMENT_DRIVER_N   filament::Engine::Backend::METAL
#else
  #error Must define BACKEND_DRV
#endif


// see: SDL_GetWindowProperties()
#ifdef _WIN32
  #define HWND_PROP SDL_PROP_WINDOW_WIN32_HWND_POINTER
#elif defined(TARGET_OS_MAC)
  #define HWND_PROP SDL_PROP_WINDOW_COCOA_WINDOW_POINTER
#endif