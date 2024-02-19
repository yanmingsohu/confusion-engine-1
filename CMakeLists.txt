cmake_minimum_required(VERSION 3.15.0)

project (confusion-engine)

# add_compile_options("/MT")
# add_compile_options("/LTCG")
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>") 
set(bdp _build)
link_directories(${bdp}/$<IF:$<CONFIG:Debug>,libs_dbg,libs_rel>)
include_directories(.)
add_compile_options("/std:c++20")
# add_compile_definitions(_ITERATOR_DEBUG_LEVEL=0)
message(STATUS "build dir: ${bdp}")

if (CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    string( REPLACE "-DNDEBUG" "" CMAKE_CXX_FLAGS_RELWITHDEBINFO 
        "${CMAKE_CXX_FLAGS_RELWITHDEBINFO}")
else()
    string( REPLACE "/DNDEBUG" "" CMAKE_CXX_FLAGS_RELWITHDEBINFO 
        "${CMAKE_CXX_FLAGS_RELWITHDEBINFO}")
endif()


# Angel Script (Not use)
# set(asAddon angelscript/sdk/add_on)
# include_directories(
#     angelscript/sdk/angelscript/include
#     ${asAddon})
# link_libraries(angelscript64)
# set(asAddonSrc
#     ${asAddon}/scriptstdstring/scriptstdstring.cpp)
# add_library(asAddonLib OBJECT ${asAddonSrc})


# Physfs
# set(PHYSFS_BUILD_STATIC ON)
# set(PHYSFS_BUILD_SHARED OFF)
# add_subdirectory(physfs)
include_directories(physfs/src)
link_libraries(physfs-static)



# Spdlog
# set(SPDLOG_BUILD_SHARED OFF)
# add_subdirectory(spdlog)
include_directories(spdlog/include)
link_libraries(spdlog$<$<CONFIG:Debug>:d>)


# daScript
include_directories(daScript/include)
link_libraries(libDaScript)


# zlib
include_directories(zlib)
link_libraries(zlibstatic$<$<CONFIG:Debug>:d>) 


# SDL
include_directories(SDL/include)
link_libraries(SDL3-static
    opengl32
    dxgi
    dxguid
    d3d11
    winmm
    version
    cfgmgr32)


# filament - a real-time physically based rendering engine for ...
include_directories(filament/filament/include
    filament/filament/backend/include
    filament/libs/utils/include
    filament/libs/math/include
    filament/libs/camutils/include
    filament/libs/filamentapp/include
    filament/libs/iblprefilter/include
    filament/libs/filabridge/include)
link_libraries(filament/filament 
    filament/backend 
    filament/utils
    filament/math
    filament/bluegl
    filament/ibl
    filament/filamat
    filament/filabridge
    filament/filaflat
    filament/bluevk
    filament/smol-v)
if (CMAKE_BUILD_TYPE STREQUAL "Debug")
    link_libraries(filament/matdbg 
        filament/matdbg_resources
        filament/glslangd
        filament/spirv-cross-core
        filament/spirv-cross-glsl
        filament/spirv-cross-msl
        filament/SPIRV-Tools)
endif()
# Just enabled filament samples.
# add_library(filamentRs OBJECT
#     ${bdp}/filament/samples/generated/resources/resources.c
#     ${bdp}/filament/libs/filamentapp/generated/resources/filamentapp.c)


# imgui
include_directories(imgui)
set(imguiSrc 
    imgui/imgui.cpp 
    imgui/imgui_draw.cpp 
    imgui/imgui_tables.cpp
    imgui/imgui_widgets.cpp)
add_library(imguiLib OBJECT ${imguiSrc})


# bullet3
include_directories(bullet3/src)
link_libraries(bullet3/BulletRobotics$<$<CONFIG:Debug>:_Debug>
    bullet3/Bullet3Collision$<$<CONFIG:Debug>:_Debug>
    bullet3/Bullet3Common$<$<CONFIG:Debug>:_Debug>
    bullet3/Bullet3Collision$<$<CONFIG:Debug>:_Debug>
    bullet3/Bullet3Dynamics$<$<CONFIG:Debug>:_Debug>
    bullet3/Bullet3Geometry$<$<CONFIG:Debug>:_Debug>
    bullet3/Bullet3OpenCL_clew$<$<CONFIG:Debug>:_Debug>)


# Yaml-cpp - A YAML parser and emitter in C++
include_directories(yaml-cpp/include)
link_libraries(yaml-cpp$<$<CONFIG:Debug>:d>)


# assimp - Loads 40+ 3D-file-formats into one unified and clean data structure.
include_directories(assimp/include)
include_directories(${bdp}/assimp/include)
link_libraries(assimp-vc143-mt$<$<CONFIG:Debug>:d>)


# eventtpp - C++ library for event dispatcher and callback list
include_directories(eventpp/include)


# Core
set(coreSrc 
    core/fs.cc
    core/screen.cc
    core/guio.cc
    core/game.cc
    core/script.cc
    core/script-libcommon.cc
    core/bus.cc
    core/resource.cc
    core/res_build_model.cc)
add_library(coreLib OBJECT ${coreSrc} 
    $<TARGET_OBJECTS:imguiLib>)
set(allLib
    $<TARGET_OBJECTS:coreLib>
    $<TARGET_OBJECTS:imguiLib>)


# Main Executable
add_executable(confusion-engine core/main.cc ${allLib})

# Tests
# add_executable(tAngel test/angel.cc ${allLib} $<TARGET_OBJECTS:asAddonLib>)
add_executable(tDa test/da.cc ${allLib})
# add_executable(tfilament test/filamentdemo.cc ${allLib} $<TARGET_OBJECTS:filamentRs>)
# add_executable(tScreen test/screen.cc ${allLib})
# add_executable(tfs test/fs.cc ${allLib})
add_executable(tres test/res.cc ${allLib})