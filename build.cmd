@echo off
prompt confusion-engine$S]

set VS_BUILD=%ProgramFiles%\Microsoft Visual Studio\2022\Community
set VC=%VS_BUILD%\VC\Tools\MSVC\14.36.32532
set CCC=%VC%\bin\Hostx64\x64

IF NOT DEFINED VSCMD_VER (
  call "%VS_BUILD%\VC\Auxiliary\Build\vcvars64.bat"
)

cmake -B _build/ -G "Visual Studio 17 2022"

rem cd _build/
rem nmake

if /I "%1"=="debug" (
  set conf=Debug
) Else (
  set conf=Release
)

msbuild /p:OutDir=./ _build/confusion-engine.sln -maxCpuCount -p:Configuration=%conf%


cd %~dp0
