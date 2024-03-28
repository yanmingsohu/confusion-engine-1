@echo off
prompt confusion-engine$S]

set VS_BUILD=%ProgramFiles%\Microsoft Visual Studio\2022\Community
set build=%~dp0\_build

IF NOT DEFINED VSCMD_VER (
  call "%VS_BUILD%\VC\Auxiliary\Build\vcvars64.bat"
)

rem Defualt configuration is DEBUG/RelWithDebInfo
if /I "%1"=="release" (
  set TC=Release
) Else (
  set TC=RelWithDebInfo
)
set CMOPT=-G "Visual Studio 17 2022" -DCMAKE_BUILD_TYPE=%TC%


@echo Filament ===================================================
rem Bulid filament, Because there is a dependency conflict
set Filib=%build%/filament.%TC%
set Fitmp=%build%/filament.tmp
if not exist "%Filib%" (
  cmake filament/. -B %Fitmp% %CMOPT% ^
    -DFILAMENT_SKIP_SAMPLES=ON -DFILAMENT_SUPPORTS_VULKAN=ON ^
    -DFILAMENT_SKIP_SDL2=ON 
  cmake --build %Fitmp% --config %TC% -- -maxCpuCount
  cmake --install %Fitmp% --config %TC% --prefix %Filib%
  rm -rf %Fitmp%
)


@echo Configuration ==============================================
cmake -B %build%/ %CMOPT% -DCMAKE_PREFIX_PATH=%Filib%/
IF ERRORLEVEL 1 goto EXIT


@echo Build ======================================================
cmake --build  %build%/ --config %TC% -- -maxCpuCount


mv  %build%\%TC%\confusion-engine.exe %build%\
IF ERRORLEVEL 1 (
  echo ----- Got Error -----
  goto EXIT
)


cd %~dp0
echo .
echo <Build> %TC% Done.

:EXIT