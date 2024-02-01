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
set(asAddonSrc
    ${asAddon}/scriptstdstring/scriptstdstring.cpp)
add_library(asAddonLib OBJECT ${asAddonSrc})


# Physfs
# set(PHYSFS_BUILD_STATIC ON)
# set(PHYSFS_BUILD_SHARED OFF)
# add_subdirectory(physfs)
include_directories(physfs/src)
link_libraries(physfs-static.lib)



# Spdlog
# set(SPDLOG_BUILD_SHARED OFF)
# add_subdirectory(spdlog)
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
link_libraries(SDL3-static.lib
    opengl32.lib
    dxgi.lib
    dxguid.lib
    d3d11.lib
    winmm.lib
    version.lib
    cfgmgr32.lib)


# filament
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
    filament/smol-v
    filament/filamentapp)
# add_library(filamentRs OBJECT
#     ${bdp}/filament/samples/generated/resources/resources.c
#     ${bdp}/filament/libs/filamentapp/generated/resources/filamentapp.c
#     ${bdp}/filament/generated/resources/materials.c)


# imgui
include_directories(imgui)
set(imguiSrc 
    imgui/imgui.cpp 
    imgui/imgui_draw.cpp 
    imgui/imgui_tables.cpp
    imgui/imgui_widgets.cpp)
add_library(imguiLib OBJECT ${imguiSrc})


# Core
set(coreSrc 
    core/fs.cc
    core/screen.cc
    core/guio.cc)
add_library(coreLib OBJECT ${coreSrc} 
    $<TARGET_OBJECTS:imguiLib>)
set(allLib
    $<TARGET_OBJECTS:coreLib>
    $<TARGET_OBJECTS:imguiLib>)


# Core Executable
add_executable(confusion-engine core/main.cc ${allLib})

# Tests
# add_executable(testAngel test/angel.cc ${allLib} $<TARGET_OBJECTS:asAddonLib>)
add_executable(testDa test/da.cc ${allLib})
add_executable(filament test/filamentdemo.cc ${allLib}
    ${bdp}/filament/samples/generated/resources/resources.c
    ${bdp}/filament/libs/filamentapp/generated/resources/filamentapp.c)
add_executable(testScreen test/screen.cc ${allLib})