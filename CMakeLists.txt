cmake_minimum_required(VERSION 3.15.0)

project (confusion-engine)

# add_compile_options("/MT")
# add_compile_options("/LTCG")
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded") 
set(bdp _build)
link_directories(${bdp}/libs)
include_directories(.)
add_compile_options("/std:c++17")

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


# Core
set(extAll ${asExt} ${ogreExt})
set(coreSrc 
    core/fs.cc)
add_executable(confusion-engine core/main.cc ${extAll} ${coreSrc})

# Tests
add_executable(testAngel test/angel.cc ${extAll} ${coreSrc})
add_executable(testDa test/da.cc ${extAll} ${coreSrc})
add_executable(testScreen test/screen.cc ${extAll} ${coreSrc})