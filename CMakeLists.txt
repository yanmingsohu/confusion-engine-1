cmake_minimum_required(VERSION 3.15.0)

project (confusion-engine)

# add_compile_options("/MT")
# add_compile_options("/LTCG")
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded") 
set(bdp _build)
link_directories(${bdp}/libs)
include_directories(.)
add_compile_options("/std:c++20")

# Angel Script
set(asAddon angelscript/sdk/add_on)
include_directories(
    angelscript/sdk/angelscript/include
    ${asAddon})
link_libraries(angelscript64.lib)
set(asExt 
    ${asAddon}/scriptstdstring/scriptstdstring.cpp)


# Physfs
include_directories(physfs/src)
link_libraries(physfs-static.lib)


# Spdlog
include_directories(spdlog/include)
link_libraries(spdlog.lib)


# daScript
include_directories(daScript/include)
link_libraries(libDaScript.lib)


# zlib
include_directories(zlib)
link_libraries(zlibstatic.lib) 


# SDL
include_directories(SDL/include)
link_libraries(SDL3-static.lib)


# filament
include_directories(filament/filament/include
    filament/filament/backend/include
    filament/libs/utils/include
    filament/libs/math/include
    filament/libs/filabridge/include)
link_libraries(filament/filament 
    filament/backend 
    filament/utils
    filament/math
    filament/bluegl
    filament/ibl
    filament/filamat
    filament/filabridge
    filament/filaflat)


# ogre-next
include_directories(ogre-next/OgreMain/include
    ${bdp}/ogre-next/include
    ogre-next/RenderSystems/Direct3D11/include
    ogre-next/RenderSystems/GL3Plus/include
    ogre-next/RenderSystems/GL3Plus/include/GLSL
    ogre-next/PlugIns/ParticleFX/include)
link_libraries(OgreMainStatic.lib 
    OgreMeshLodGeneratorStatic.lib 
    OgreAtmosphereStatic.lib
    OgreHlmsPbsStatic.lib 
    OgreHlmsUnlitStatic.lib 
    RenderSystem_Direct3D11Static.lib
    RenderSystem_GL3PlusStatic.lib
    Plugin_ParticleFXStatic.lib
    dxgi.lib
    dxguid.lib
    opengl32.lib
    d3d11.lib)
set(ogreExt ogre-next/OgreMain/src/WIN32/OgreWin32Resources.rc)


# imgui
include_directories(imgui)
set(imguiExt imgui/imgui.cpp 
    imgui/imgui_draw.cpp 
    imgui/imgui_tables.cpp
    imgui/imgui_widgets.cpp)


# Core
set(extAll ${asExt} ${ogreExt} ${imguiExt})
set(coreSrc 
    core/fs.cc
    core/screen.cc
    core/guio.cc)
add_executable(confusion-engine core/main.cc ${extAll} ${coreSrc})

# Tests
add_executable(testAngel test/angel.cc ${extAll} ${coreSrc})
add_executable(testDa test/da.cc ${extAll} ${coreSrc})
# add_executable(ogredemo test/ogredemo.cc ${extAll} ${coreSrc})
add_executable(filament test/filamentdemo.cc ${extAll} ${coreSrc})