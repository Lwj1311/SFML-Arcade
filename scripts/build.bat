@echo off
setlocal

rem Build both games with Ninja. Usage: build.bat [debug|release] [target]
rem   build.bat debug            -> NeonSnake + ZombieShooter
rem   build.bat debug NeonSnake  -> only NeonSnake
set "CONFIG=%~1"
if "%CONFIG%"=="" set "CONFIG=debug"
set "TARGET=%~2"

set "VCVARS=D:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
if not exist "%VCVARS%" (
    echo [build.bat] vcvars64.bat not found: "%VCVARS%"
    exit /b 1
)

call "%VCVARS%" >nul
if errorlevel 1 (
    echo [build.bat] failed to initialise MSVC environment
    exit /b 1
)

cmake --preset %CONFIG%
if errorlevel 1 exit /b 1

if "%TARGET%"=="" (
    cmake --build --preset %CONFIG%
) else (
    cmake --build --preset %CONFIG% --target %TARGET%
)
if errorlevel 1 exit /b 1

exit /b 0