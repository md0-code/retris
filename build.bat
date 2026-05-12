@echo off
setlocal enabledelayedexpansion

set BUILD_DIR=build
set CONFIG=%1
if "%CONFIG%"=="" set CONFIG=Release

echo ========================================
echo  Retris - Build Script
echo ========================================
echo Configuration: %CONFIG%
echo.

:: Configure CMake
echo [1/2] Configuring CMake...
cmake -B "%BUILD_DIR%" -S . -A x64 -DCMAKE_POLICY_VERSION_MINIMUM=3.5
if %ERRORLEVEL% neq 0 (
    echo ERROR: CMake configuration failed.
    exit /b %ERRORLEVEL%
)
echo.

:: Build
echo [2/2] Building Retris (%CONFIG%)...
cmake --build "%BUILD_DIR%" --config %CONFIG%
if %ERRORLEVEL% neq 0 (
    echo ERROR: Build failed.
    exit /b %ERRORLEVEL%
)
echo.

:: Copy to dist folder
echo [3/3] Copying to dist folder...
set DIST_DIR=dist
if not exist "%DIST_DIR%" mkdir "%DIST_DIR%"
copy /Y "%BUILD_DIR%\%CONFIG%\retris.exe" "%DIST_DIR%\retris.exe"
if %ERRORLEVEL% neq 0 (
    echo ERROR: Failed to copy executable.
    exit /b %ERRORLEVEL%
)
echo.
echo ========================================
echo  Build succeeded!
echo  Output: %DIST_DIR%\retris.exe
echo ========================================
if %ERRORLEVEL% neq 0 (
    echo ERROR: Failed to copy executable.
    exit /b %ERRORLEVEL%
)
echo.
echo ========================================
echo  Build succeeded!
echo  Output: %DIST_DIR%\retris.exe
echo ========================================
echo  Build succeeded!
echo  Output: %DIST_DIR%\retris.exe
echo ========================================
echo.
echo ========================================
echo  Build succeeded!
echo  Output: %DIST_DIR%\retris.exe
echo ========================================
