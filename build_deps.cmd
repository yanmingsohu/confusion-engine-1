@echo off

set VS_BUILD=%ProgramFiles%\Microsoft Visual Studio\2022\Community
set VC=%VS_BUILD%\VC\Tools\MSVC\14.36.32532
set CCC=%VC%\bin\Hostx64\x64
set build=%~dp0\_build

IF NOT DEFINED VSCMD_VER (
  call "%VS_BUILD%\VC\Auxiliary\Build\vcvars64.bat"
)

:angelscript
set AngelBuildFile=%~dp0\angelscript\sdk\angelscript\projects\msvc2022\angelscript.sln

mkdir %build%\angelscript\release
msbuild %AngelBuildFile% -maxCpuCount -p:Configuration=Release
move %~dp0\angelscript\sdk\angelscript\lib\* %build%\angelscript\release\

mkdir %build%\angelscript\debug
msbuild %AngelBuildFile% -maxCpuCount -p:Configuration=Debug
move %~dp0\angelscript\sdk\angelscript\lib\* %build%\angelscript\debug\

rem msbuild %AngelBuildFile% -t:Clean