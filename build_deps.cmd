@echo off
prompt confusion-engine$S]

set VS_BUILD=%ProgramFiles%\Microsoft Visual Studio\2022\Community
set VC=%VS_BUILD%\VC\Tools\MSVC\14.36.32532
set CCC=%VC%\bin\Hostx64\x64
set build=%~dp0\_build
set root=%~dp0
set CMOPT=-G "Visual Studio 17 2022" -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded
set MSBOPT=-maxCpuCount -p:Configuration=Release
set LIB=%build%\libs

IF NOT DEFINED VSCMD_VER (
  call "%VS_BUILD%\VC\Auxiliary\Build\vcvars64.bat"
)
mkdir %LIB%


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
cmake daScript/. -B %build%/daScript %CMOPT%
msbuild %build%/daScript/DAS.sln %MSBOPT%
mv %build%/daScript/Release/* %LIB%


:allclean
goto exit
msbuild %AngelBuildFile% -t:Clean
msbuild %build%/physfs/PhysicsFS.sln -t:Clean
msbuild %build%/spdlog/spdlog.sln -t:Clean
msbuild %build%/daScript/DAS.sln -t:Clean


:exit
cd %root%