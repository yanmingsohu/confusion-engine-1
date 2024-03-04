@echo off
prompt confusion-engine$S]

set root=%~dp0
set build=%~dp0\_build
set VS_BUILD=%ProgramFiles%\Microsoft Visual Studio\2022\Community
set VC=%VS_BUILD%\VC\Tools\MSVC\14.36.32532
set CCC=%VC%\bin\Hostx64\x64

IF NOT DEFINED VSCMD_VER (
  call "%VS_BUILD%\VC\Auxiliary\Build\vcvars64.bat"
)

rem Defualt configuration is DEBUG
if /I "%1"=="debug" (
  Title IS Not Working !!!!!!
  echo Debug Mode not working well.
  set TC=Debug
  set LIB=%build%\libs_dbg
  set MSVCR=MultiThreadedDebug
) Else (
  set TC=Release
  set LIB=%build%\libs_rel
  set MSVCR=MultiThreaded
)

set CMOPT=-G "Visual Studio 17 2022" -DCMAKE_BUILD_TYPE=%TC% ^
    -DCMAKE_MSVC_RUNTIME_LIBRARY=%MSVCR%
set MSBOPT=-maxcpucount -p:Configuration=%TC%

mkdir %LIB%

rem Skip Some Build !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
goto angelscript


:angelscript
echo # ------------------------------------------------------------------------
Title # angelscript
set AngelBuildFile=%~dp0\angelscript\sdk\angelscript\projects\msvc2022\angelscript.sln
msbuild %AngelBuildFile% %MSBOPT%
move %~dp0\angelscript\sdk\angelscript\lib\* %LIB%


:physfs
echo # ------------------------------------------------------------------------
Title # physfs
cmake physfs/. -B %build%/physfs %CMOPT% -DPHYSFS_BUILD_STATIC=ON ^
    -DPHYSFS_BUILD_SHARED=OFF -DPHYSFS_DISABLE_INSTALL=ON
msbuild %build%/physfs/PhysicsFS.sln %MSBOPT%
mv %build%/physfs/%TC%/* %LIB%


:spdlog
echo # ------------------------------------------------------------------------
Title # spdlog
cmake spdlog/. -B %build%/spdlog %CMOPT%
msbuild %build%/spdlog/spdlog.sln %MSBOPT%
mv %build%/spdlog/%TC%/* %LIB%


:dascript
echo # ------------------------------------------------------------------------
Title # daScript / Daslang
set DA_OPT=-DDAS_GLFW_DISABLED=ON -DDAS_STDDLG_DISABLED=ON ^
    -DDAS_STBIMAGE_DISABLED=ON -DDAS_STBTRUETYPE_DISABLED=ON ^
    -DDAS_SFML_DISABLED=ON -DDAS_PUGIXML_DISABLED=ON ^
    -DDAS_TOOLS_DISABLED=ON -DDAS_TUTORIAL_DISABLED=ON ^
    -DDAS_AOT_EXAMPLES_DISABLED=ON
cmake daScript/. -B %build%/daScript %CMOPT% %DA_OPT%
msbuild %build%/daScript/DAS.sln %MSBOPT%
mv %build%/daScript/%TC%/* %LIB%


:zlib
echo # ------------------------------------------------------------------------
Title # zlib
cmake zlib/. -B %build%/zlib %CMOPT%
msbuild %build%/zlib/zlib.sln %MSBOPT%
mv %build%/zlib/%TC%/* %LIB%


:SDL
echo # ------------------------------------------------------------------------
Title # SDL
cmake SDL/. -B %build%/SDL %CMOPT% -DSDL_STATIC=ON -DSDL_SHARED=OFF
cmake --build %build%/SDL --config %TC%
mv %build%/SDL/%TC%/* %LIB%


:filament
echo # ------------------------------------------------------------------------
Title # Filament
cmake filament/. -B %build%/filament %CMOPT% ^
    -DFILAMENT_SKIP_SAMPLES=ON -DFILAMENT_SUPPORTS_VULKAN=ON ^
    -DFILAMENT_SKIP_SDL2=ON 
msbuild %build%/filament/TNT.sln %MSBOPT%
mkdir %LIB%\filament
mv %build%/filament/filament/%TC%/* %LIB%/filament
mv %build%/filament/filament/backend/%TC%/* %LIB%/filament
mv %build%/filament/libs/bluegl/%TC%/* %LIB%/filament
mv %build%/filament/libs/bluevk/%TC%/* %LIB%/filament
mv %build%/filament/libs/camutils/%TC%/* %LIB%/filament
mv %build%/filament/libs/filabridge/%TC%/* %LIB%/filament
mv %build%/filament/libs/filaflat/%TC%/* %LIB%/filament
mv %build%/filament/libs/filagui/%TC%/* %LIB%/filament
mv %build%/filament/libs/filamat/%TC%/* %LIB%/filament
mv %build%/filament/libs/filamentapp/%TC%/* %LIB%/filament
mv %build%/filament/libs/filameshio/%TC%/* %LIB%/filament
mv %build%/filament/libs/geometry/%TC%/* %LIB%/filament
mv %build%/filament/libs/gltfio/%TC%/* %LIB%/filament
mv %build%/filament/libs/ibl/%TC%/* %LIB%/filament
mv %build%/filament/libs/iblprefilter/%TC%/* %LIB%/filament
mv %build%/filament/libs/image/%TC%/* %LIB%/filament
mv %build%/filament/libs/imageio/%TC%/* %LIB%/filament
mv %build%/filament/libs/ktxreader/%TC%/* %LIB%/filament
mv %build%/filament/libs/matdbg/%TC%/* %LIB%/filament
mv %build%/filament/libs/math/%TC%/* %LIB%/filament
mv %build%/filament/libs/mathio/%TC%/* %LIB%/filament
mv %build%/filament/libs/uberz/%TC%/* %LIB%/filament
mv %build%/filament/libs/utils/%TC%/* %LIB%/filament
mv %build%/filament/libs/viewer/%TC%/* %LIB%/filament
mv %build%/filament/third_party/smol-v/tnt/%TC%/* %LIB%/filament
mv %build%/filament/third_party/glslang/tnt/glslang/%TC%/* %LIB%/filament
mv %build%/filament/third_party/spirv-cross/tnt/%TC%/* %LIB%/filament
mv %build%/filament/third_party/spirv-tools/source/%TC%/* %LIB%/filament


:bullet3
echo # ------------------------------------------------------------------------
Title # bullet3
cmake bullet3/. -B %build%/bullet3 %CMOPT% 
msbuild %build%/bullet3/BULLET_PHYSICS.sln %MSBOPT%
mkdir %LIB%\bullet3
mv %build%/bullet3/lib/%TC%/* %LIB%/bullet3


:yaml
echo # ------------------------------------------------------------------------
Title # Yaml
cmake yaml-cpp/. -B %build%/yaml-cpp %CMOPT% -DYAML_BUILD_SHARED_LIBS=OFF
msbuild %build%/yaml-cpp/YAML_CPP.sln %MSBOPT%
mv %build%/yaml-cpp/%TC%/* %LIB%


:assimp
echo # ------------------------------------------------------------------------
Title # Assimp
set AS_OPT=-DBUILD_SHARED_LIBS=OFF -DASSIMP_INSTALL=OFF ^
    -DASSIMP_WARNINGS_AS_ERRORS=OFF -DUSE_STATIC_CRT=ON
cmake assimp/. -B %build%/assimp %CMOPT% %AS_OPT%
msbuild %build%/assimp/Assimp.sln %MSBOPT%
mv %build%/assimp/lib/%TC%/* %LIB%


:eventpp
echo # ------------------------------------------------------------------------
Title # eventpp
cmake eventpp/. -B %build%/eventpp %CMOPT% -DEVENTPP_INSTALL=OFF
msbuild %build%/eventpp/eventpp.sln %MSBOPT%


:allclean
msbuild %AngelBuildFile% -t:Clean
msbuild %build%/physfs/PhysicsFS.sln -t:Clean
msbuild %build%/spdlog/spdlog.sln -t:Clean
msbuild %build%/daScript/DAS.sln -t:Clean
msbuild %build%/zlib/zlib.sln -t:Clean
msbuild %build%/SDL/SDL3.sln -t:Clean
msbuild %build%/ogre-next/OGRE-Next.sln -t:Clean
msbuild %build%/filament/TNT.sln -t:Clean
msbuild %build%/bullet3/BULLET_PHYSICS.sln -t:Clean
msbuild %build%/yaml-cpp/YAML_CPP.sln -t:Clean
msbuild %build%/assimp/Assimp.sln -t:Clean


:exit
cd %root%
echo .
echo %TC% Done.