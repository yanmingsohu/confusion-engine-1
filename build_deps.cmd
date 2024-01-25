@echo off

set VS_BUILD=%ProgramFiles%\Microsoft Visual Studio\2022\Community
set VC=%VS_BUILD%\VC\Tools\MSVC\14.36.32532
set CCC=%VC%\bin\Hostx64\x64
set build=%~dp0\_build
set root=%~dp0
set CMOPT=-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded

IF NOT DEFINED VSCMD_VER (
  call "%VS_BUILD%\VC\Auxiliary\Build\vcvars64.bat"
)
goto physfs


:angelscript
echo # angelscript ----------------------------------------
set AngelBuildFile=%~dp0\angelscript\sdk\angelscript\projects\msvc2022\angelscript.sln

mkdir %build%\angelscript\release
msbuild %AngelBuildFile% -maxCpuCount -p:Configuration=Release
move %~dp0\angelscript\sdk\angelscript\lib\* %build%\angelscript\release\

@REM mkdir %build%\angelscript\debug
@REM msbuild %AngelBuildFile% -maxCpuCount -p:Configuration=Debug
@REM move %~dp0\angelscript\sdk\angelscript\lib\* %build%\angelscript\debug\

@REM rem msbuild %AngelBuildFile% -t:Clean
cd %root%


:physfs
echo # physfs ---------------------------------------------
cmake physfs/. -B %build%/physfs %CMOPT%
cd %build%/physfs
msbuild PhysicsFS.sln -maxCpuCount -p:Configuration=Release
cd %root%


:spdlog
echo # spdlog ---------------------------------------------
cmake spdlog/. -B %build%/spdlog %CMOPT%
cd %build%/spdlog
msbuild spdlog.sln -maxCpuCount -p:Configuration=Release
cd %root%


:allclean