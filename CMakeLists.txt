cmake_minimum_required(VERSION 3.17.0)

project (confusion-engine)


# set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>") 
set(bdp _build)
set(CMAKE_CXX_STANDARD 20)
include_directories(.)
# add_compile_definitions(_ITERATOR_DEBUG_LEVEL=0)
add_compile_options("$<$<C_COMPILER_ID:MSVC>:/utf-8>")
add_compile_options("$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")
message(STATUS "build dir: ${bdp}")
find_package(OpenGL REQUIRED)

if(APPLE)
  enable_language(OBJC)
  enable_language(ASM)
  set(RES_ext ".apple.S")
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/${CMAKE_BUILD_TYPE}) 
  find_package(Vulkan REQUIRED)
else()
  set(RES_ext ".c")
endif()


# Core
include(core/CMakeLists.txt)
add_library(coreLib OBJECT ${coreSrc}) 
set(allLib
    coreLib
    imguiLib
    asAddonLib
    OpenGL::GL)

# Main Executable
add_executable(confusion-engine core/main.cc)
target_link_libraries(confusion-engine PRIVATE ${allLib})
# target_link_libraries(coreLib Vulkan::Vulkan)


# Tests
include(test/CMakeLists.txt)


# Angel Script
add_subdirectory(angelscript/sdk/angelscript/projects/cmake)
target_link_libraries(coreLib PUBLIC ${ANGELSCRIPT_LIBRARY_NAME})

set(asAddon angelscript/sdk/add_on)
set(asAddonSrc
    ${asAddon}/scriptstdstring/scriptstdstring.cpp
    )
add_library(asAddonLib OBJECT ${asAddonSrc})
target_link_libraries(asAddonLib PRIVATE ${ANGELSCRIPT_LIBRARY_NAME})
target_include_directories(asAddonLib PUBLIC ${asAddon})
target_link_libraries(coreLib PUBLIC asAddonLib)


# Physfs
set(PHYSFS_BUILD_STATIC ON)
set(PHYSFS_BUILD_SHARED OFF)
set(PHYSFS_BUILD_TEST OFF)
add_subdirectory(physfs)
target_link_libraries(coreLib PUBLIC PhysFS::PhysFS-static)


# eventtpp - C++ library for event dispatcher and callback list
add_subdirectory(eventpp)
target_link_libraries(coreLib PUBLIC eventpp::eventpp)


# Yaml-cpp - A YAML parser and emitter in C++
set(YAML_BUILD_SHARED_LIBS OFF)
set(YAML_CPP_BUILD_TOOLS OFF)
set(YAML_CPP_BUILD_CONTRIB OFF)
set(YAML_CPP_INSTALL OFF)
add_subdirectory(yaml-cpp)
target_link_libraries(coreLib PUBLIC yaml-cpp::yaml-cpp)


# Spdlog
set(SPDLOG_BUILD_SHARED OFF)
set(SPDLOG_BUILD_EXAMPLE OFF)
set(SPDLOG_BUILD_TESTS OFF)
set(SPDLOG_BUILD_BENCH OFF)
set(SPDLOG_INSTALL OFF)
add_subdirectory(spdlog)
target_link_libraries(coreLib PUBLIC spdlog::spdlog)


# imgui
set(imguiDir imgui)
set(imguiSrc 
    ${imguiDir}/imgui.cpp 
    ${imguiDir}/imgui_draw.cpp 
    ${imguiDir}/imgui_tables.cpp
    ${imguiDir}/imgui_widgets.cpp
    ${imguiDir}/backends/imgui_impl_sdl3.cpp
    ${imguiDir}/backends/imgui_impl_sdlrenderer3.cpp
    )
add_library(imguiLib OBJECT ${imguiSrc})
target_link_libraries(imguiLib PUBLIC SDL3::SDL3-static)
target_include_directories(imguiLib PUBLIC ${imguiDir})
target_link_libraries(coreLib PUBLIC imguiLib)


# SDL3
set(SDL_STATIC ON)
set(SDL_SHARED OFF)
set(SDL_TEST_LIBRARY OFF)
add_subdirectory(SDL)
target_link_libraries(coreLib PUBLIC SDL3::SDL3-static)


# bullet3
set(BUILD_UNIT_TESTS OFF)
set(BUILD_OPENGL3_DEMOS OFF)
set(BUILD_CPU_DEMOS OFF)
set(USE_GRAPHICAL_BENCHMARK OFF)
set(BUILD_BULLET2_DEMOS OFF)
add_subdirectory(bullet3)
set(BULLET_LIBRARIES # copy from bullet3/CMakeLists.txt
    LinearMath Bullet3Common BulletInverseDynamics 
    BulletCollision BulletDynamics BulletSoftBody)
target_link_libraries(coreLib PRIVATE ${BULLET_LIBRARIES}) 
target_include_directories(coreLib PUBLIC bullet3/src) 


# filament - a real-time physically based rendering engine for ...
file(GLOB_RECURSE filamentLib 
    "${bdp}/filament.${CMAKE_BUILD_TYPE}/lib/*/*")

add_library(filament STATIC core/filament.cc 
    ${bdp}/filament.conf/libs/filagui/generated/resources/filagui_resources${RES_ext})
target_link_libraries(filament PUBLIC ${filamentLib})
target_include_directories(filament PUBLIC 
    "${bdp}/filament.${CMAKE_BUILD_TYPE}/include")
target_include_directories(filament PRIVATE
    ${bdp}/filament.conf/libs/filagui/generated/resources/)
target_link_libraries(coreLib PRIVATE filament)


function(find_filalib libname) 
    find_library(${libname}_LIB ${libname} 
        PATHS ${bdp}/filament.conf/libs/${libname}/${CMAKE_BUILD_TYPE}/ 
        REQUIRED)
    target_link_libraries(filament PUBLIC ${${libname}_LIB})
    message(Load ${${libname}_LIB})
endfunction()

# Compiled filagui uses inconsistent ImGui context
# target_include_directories(filament PUBLIC filament/libs/filagui/include)
# find_filalib(filagui)
# find_filalib(utils)
# IF (WIN32)
#     target_link_libraries(filament PRIVATE Shlwapi.lib)
# endif()


# daScript [not used]
# DAS_GLFW_DISABLED=ON DAS_STDDLG_DISABLED=ON 
# DAS_STBIMAGE_DISABLED=ON DAS_STBTRUETYPE_DISABLED=ON 
# DAS_SFML_DISABLED=ON DAS_PUGIXML_DISABLED=ON 
# DAS_TOOLS_DISABLED=ON DAS_TUTORIAL_DISABLED=ON 
# DAS_AOT_EXAMPLES_DISABLED=ON
# add_subdirectory(daScript)
# target_include_directories(coreLib PUBLIC libDaScript) 


# zlib [not used]
# set(ZLIB_BUILD_EXAMPLES OFF)
# set(SKIP_INSTALL_ALL ON)
# add_subdirectory(zlib)
# target_link_libraries(coreLib PUBLIC zlibstatic)


# assimp - Loads 40+ 3D-file-formats into one unified and clean data structure.
set(BUILD_SHARED_LIBS OFF)
set(ASSIMP_INSTALL OFF)
set(ASSIMP_WARNINGS_AS_ERRORS OFF)
set(USE_STATIC_CRT ON)
add_subdirectory(assimp)
target_link_libraries(coreLib PUBLIC assimp::assimp)


# STB images loader
set(STB_PATH filament/third_party/stb)
add_library(stb_lib STATIC ${STB_PATH}/stb_image.cpp)
target_include_directories(stb_lib PUBLIC ${STB_PATH})
target_link_libraries(coreLib PRIVATE stb_lib)


# magic_enum
target_include_directories(coreLib PUBLIC magic_enum/include)