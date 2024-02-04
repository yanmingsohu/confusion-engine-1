@echo off
prompt confusion-engine$S]

set VS_BUILD=%ProgramFiles%\Microsoft Visual Studio\2022\Community
set VC=%VS_BUILD%\VC\Tools\MSVC\14.36.32532
set CCC=%VC%\bin\Hostx64\x64

IF NOT DEFINED VSCMD_VER (
  call "%VS_BUILD%\VC\Auxiliary\Build\vcvars64.bat"
)

rem Defualt configuration is DEBUG/RelWithDebInfo
if /I "%1"=="release" (
  set TC=Release
) Else (
  set TC=RelWithDebInfo
)

cmake -B _build/ -G "Visual Studio 17 2022" -DCMAKE_BUILD_TYPE=%TC%

rem cd _build/
rem nmake

msbuild /p:OutDir=./ _build/confusion-engine.sln ^
  -maxCpuCount -p:Configuration=%TC%


cd %~dp0

echo .
echo %TC% Done.