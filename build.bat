@echo off
setlocal
cd /d "%~dp0"

set BUILD_DIR=build/windows-x64
set CONFIG=%1
if "%CONFIG%"=="" set CONFIG=Release

echo ========================================
echo  Retris - Build Script
echo ========================================
echo Configuration: %CONFIG%
echo.

:: Configure CMake
echo [1/3] Configuring CMake...
cmake -B "%BUILD_DIR%" -S . -A x64 -DCMAKE_POLICY_VERSION_MINIMUM=3.5
if %ERRORLEVEL% neq 0 (
    echo ERROR: CMake configuration failed.
    exit /b %ERRORLEVEL%
)
echo.

:: Build
echo [2/3] Building Retris (%CONFIG%)...
cmake --build "%BUILD_DIR%" --config %CONFIG%
if %ERRORLEVEL% neq 0 (
    echo ERROR: Build failed.
    exit /b %ERRORLEVEL%
)
echo.

echo [3/3] Packaging Retris...
powershell -NoProfile -ExecutionPolicy Bypass -File tools/package.ps1 -Binary "%BUILD_DIR%\%CONFIG%\retris.exe"
exit /b %ERRORLEVEL%
