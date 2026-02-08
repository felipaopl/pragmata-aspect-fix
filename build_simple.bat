@echo off
REM Simple build script for Visual Studio

echo Building simple aspect fix DLL...
echo.

REM Try to find Visual Studio
if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" (
    call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
) else if exist "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvars64.bat" (
    call "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvars64.bat"
) else (
    echo ERROR: Visual Studio not found!
    echo Please install Visual Studio 2019 or 2022 with C++ tools
    pause
    exit /b 1
)

REM Compile
cl /LD /O2 simple_aspect_fix.cpp /Fe:dinput8.dll psapi.lib /link /DEF:dinput8.def

if %errorlevel% equ 0 (
    echo.
    echo ===================================
    echo SUCCESS! dinput8.dll created
    echo ===================================
    echo.
    echo Copy dinput8.dll to your game folder
) else (
    echo.
    echo Build failed!
)

pause
