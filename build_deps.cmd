@echo off
prompt confusion-engine$S]

set VS_BUILD=%ProgramFiles%\Microsoft Visual Studio\2022\Community
set VC=%VS_BUILD%\VC\Tools\MSVC\14.36.32532
set CCC=%VC%\bin\Hostx64\x64

IF NOT DEFINED VSCMD_VER (
  call "%VS_BUILD%\VC\Auxiliary\Build\vcvars64.bat"
)

set build=%~dp0\_build
set root=%~dp0
set CMOPT=-G "Visual Studio 17 2022" -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded -DCMAKE_BUILD_TYPE=Release
set MSBOPT=-maxCpuCount -p:Configuration=Release
set LIB=%build%\libs

mkdir %LIB%

rem Skip Some Build !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
goto dascript


:angelscript
echo # ------------------------------------------------------------------------
echo # angelscript
set AngelBuildFile=%~dp0\angelscript\sdk\angelscript\projects\msvc2022\angelscript.sln
msbuild %AngelBuildFile% %MSBOPT%
move %~dp0\angelscript\sdk\angelscript\lib\* %LIB%


:physfs
echo # ------------------------------------------------------------------------
echo # physfs
cmake physfs/. -B %build%/physfs %CMOPT%
msbuild %build%/physfs/PhysicsFS.sln %MSBOPT%
mv %build%/physfs/Release/* %LIB%


:spdlog
echo # ------------------------------------------------------------------------
echo # spdlog
cmake spdlog/. -B %build%/spdlog %CMOPT%
msbuild %build%/spdlog/spdlog.sln %MSBOPT%
mv %build%/spdlog/Release/* %LIB%


:dascript
echo # ------------------------------------------------------------------------
echo # daScript / Daslang
cmake daScript/. -B %build%/daScript %CMOPT% -DDAS_GLFW_DISABLED=ON -DDAS_STDDLG_DISABLED=ON -DDAS_STBIMAGE_DISABLED=ON -DDAS_STBTRUETYPE_DISABLED=ON -DDAS_FLEX_BISON_DISABLED=ON -DDAS_TUTORIAL_DISABLED=ON
msbuild %build%/daScript/DAS.sln %MSBOPT%
mv %build%/daScript/Release/* %LIB%
goto exit

:zlib
echo # ------------------------------------------------------------------------
echo # zlib
cmake zlib/. -B %build%/zlib %CMOPT%
msbuild %build%/zlib/zlib.sln %MSBOPT%
mv %build%/zlib/Release/* %LIB%


:SDL
echo # ------------------------------------------------------------------------
echo # SDL
cmake SDL/. -B %build%/SDL %CMOPT% -DSDL_STATIC=ON
cmake --build %build%/SDL --config Release
mv %build%/SDL/Release/* %LIB%


:filament
echo # ------------------------------------------------------------------------
echo # Filament
cmake filament/. -B %build%/filament %CMOPT% -DFILAMENT_SKIP_SAMPLES=OFF -DFILAMENT_SUPPORTS_VULKAN=ON
msbuild %build%/filament/TNT.sln %MSBOPT%
mkdir %LIB%\filament
mv %build%/filament/filament/Release/* %LIB%/filament
mv %build%/filament/filament/backend/Release/* %LIB%/filament
mv %build%/filament/libs/bluegl/Release/* %LIB%/filament
mv %build%/filament/libs/bluevk/Release/* %LIB%/filament
mv %build%/filament/libs/camutils/Release/* %LIB%/filament
mv %build%/filament/libs/filabridge/Release/* %LIB%/filament
mv %build%/filament/libs/filaflat/Release/* %LIB%/filament
mv %build%/filament/libs/filagui/Release/* %LIB%/filament
mv %build%/filament/libs/filamat/Release/* %LIB%/filament
mv %build%/filament/libs/filamentapp/Release/* %LIB%/filament
mv %build%/filament/libs/filameshio/Release/* %LIB%/filament
mv %build%/filament/libs/geometry/Release/* %LIB%/filament
mv %build%/filament/libs/gltfio/Release/* %LIB%/filament
mv %build%/filament/libs/ibl/Release/* %LIB%/filament
mv %build%/filament/libs/iblprefilter/Release/* %LIB%/filament
mv %build%/filament/libs/image/Release/* %LIB%/filament
mv %build%/filament/libs/imageio/Release/* %LIB%/filament
mv %build%/filament/libs/ktxreader/Release/* %LIB%/filament
mv %build%/filament/libs/matdbg/Release/* %LIB%/filament
mv %build%/filament/libs/math/Release/* %LIB%/filament
mv %build%/filament/libs/mathio/Release/* %LIB%/filament
mv %build%/filament/libs/uberz/Release/* %LIB%/filament
mv %build%/filament/libs/utils/Release/* %LIB%/filament
mv %build%/filament/libs/viewer/Release/* %LIB%/filament
mv %build%/filament/third_party/smol-v/tnt/Release/* %LIB%/filament


:bullet3
echo # ------------------------------------------------------------------------
echo # bullet3
cmake bullet3/. -B %build%/bullet3 %CMOPT% 
msbuild %build%/bullet3/BULLET_PHYSICS.sln %MSBOPT%
mkdir %LIB%\bullet3
mv %build%/bullet3/lib/Release/* %LIB%/bullet3


:yaml
echo # ------------------------------------------------------------------------
echo # Yaml
cmake yaml-cpp/. -B %build%/yaml-cpp %CMOPT% -DYAML_BUILD_SHARED_LIBS=OFF
msbuild %build%/yaml-cpp/YAML_CPP.sln %MSBOPT%
mv %build%/yaml-cpp/Release/* %LIB%


:assimp
echo # ------------------------------------------------------------------------
echo # Assimp
cmake assimp/. -B %build%/assimp %CMOPT% -DBUILD_SHARED_LIBS=OFF -DASSIMP_INSTALL=OFF -DASSIMP_WARNINGS_AS_ERRORS=OFF -DUSE_STATIC_CRT=ON
msbuild %build%/assimp/Assimp.sln %MSBOPT%
mv %build%/assimp/lib/Release/* %LIB%


:eventpp
echo # ------------------------------------------------------------------------
echo # eventpp
cmake eventpp/. -B %build%/eventpp %CMOPT% -DEVENTPP_INSTALL=OFF
msbuild %build%/eventpp/eventpp.sln %MSBOPT%


:allclean
goto exit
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


:exit
cd %root%
echo .
echo Done.