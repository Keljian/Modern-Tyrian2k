@echo off
REM Build OpenTyrian Modern using Visual Studio 2022 Developer Command Prompt
REM This script finds and uses VS2022's environment

echo ========================================
echo OpenTyrian Modern - VS2022 Build
echo ========================================
echo.

REM Find Visual Studio 2022
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"

if not exist "%VSWHERE%" (
    echo ERROR: vswhere.exe not found!
    echo Please install Visual Studio 2022
    exit /b 1
)

REM Get VS2022 installation path
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -property installationPath`) do (
    set "VS_PATH=%%i"
)

if not defined VS_PATH (
    echo ERROR: Visual Studio 2022 not found!
    exit /b 1
)

echo Visual Studio 2022: %VS_PATH%
echo.

REM Setup VS environment
set "VCVARSALL=%VS_PATH%\VC\Auxiliary\Build\vcvarsall.bat"
if not exist "%VCVARSALL%" (
    echo ERROR: vcvarsall.bat not found!
    exit /b 1
)

echo Setting up VS2022 environment...
call "%VCVARSALL%" x64
echo.

REM Verify CMake is available
where cmake >nul 2>&1
if %errorlevel% neq 0 (
    echo ERROR: CMake not found in VS2022 environment!
    exit /b 1
)

echo CMake:
cmake --version | findstr /C:"version"
echo.

REM Configure and build
echo Configuring with SDL3 x64...
if not exist build mkdir build
cd build

cmake .. ^
    -G "Visual Studio 17 2022" ^
    -A x64 ^
    -DSDL3_DIR="%~dp0SDL3\cmake" ^
    -DCMAKE_PREFIX_PATH="%~dp0SDL3" ^
    -DENABLE_MULTITHREADING=ON ^
    -DENABLE_SIMD=ON ^
    -DENABLE_TESTS=OFF ^
    -DENABLE_BENCHMARKS=OFF

if %errorlevel% neq 0 (
    echo.
    echo ERROR: CMake configuration failed!
    cd ..
    exit /b 1
)

echo.
echo Configuration successful!
echo.

echo Building Release...
cmake --build . --config Release --parallel

if %errorlevel% neq 0 (
    echo.
    echo ERROR: Build failed!
    cd ..
    exit /b 1
)

cd ..

echo.
echo ========================================
echo BUILD SUCCESSFUL!
echo ========================================
echo.
echo Output: build\Release\OpenTyrian.exe
echo SDL3.dll: Copied to build\Release\
echo.
echo To run:
echo   cd build\Release
echo   OpenTyrian.exe
echo.

exit /b 0
