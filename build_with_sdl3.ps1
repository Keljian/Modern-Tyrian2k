# Build OpenTyrian Modern with SDL3 x64 Dependencies
# This script ensures CMake uses the local SDL3 installation

param(
    [string]$BuildType = "Release",
    [switch]$Clean = $false,
    [switch]$Rebuild = $false
)

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "OpenTyrian Modern - SDL3 Build Script" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

$ScriptDir = $PSScriptRoot
$BuildDir = Join-Path $ScriptDir "build"
$SDL3Dir = Join-Path $ScriptDir "SDL3"

# Find CMake from Visual Studio 2022
$CMakePaths = @(
    "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe",
    "C:\Program Files\Microsoft Visual Studio\2022\Professional\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe",
    "C:\Program Files\Microsoft Visual Studio\2022\Enterprise\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe",
    "C:\Program Files\CMake\bin\cmake.exe"
)

$CMake = $null
foreach ($path in $CMakePaths) {
    if (Test-Path $path) {
        $CMake = $path
        break
    }
}

# Try to find cmake in PATH if not found in VS
if (-not $CMake) {
    try {
        $CMake = (Get-Command cmake -ErrorAction Stop).Source
    } catch {
        Write-Host "ERROR: CMake not found!" -ForegroundColor Red
        Write-Host ""
        Write-Host "Please install CMake or Visual Studio 2022 with CMake tools" -ForegroundColor Yellow
        Write-Host ""
        Write-Host "Searched locations:" -ForegroundColor Gray
        foreach ($path in $CMakePaths) {
            Write-Host "  - $path" -ForegroundColor Gray
        }
        exit 1
    }
}

Write-Host "CMake Found: $CMake" -ForegroundColor Green
Write-Host ""

# Verify SDL3 installation
if (-not (Test-Path $SDL3Dir)) {
    Write-Host "ERROR: SDL3 directory not found at: $SDL3Dir" -ForegroundColor Red
    Write-Host "Please ensure SDL3 is installed in C:\dev\SDL3" -ForegroundColor Red
    exit 1
}

if (-not (Test-Path "$SDL3Dir\lib\x64\SDL3.dll")) {
    Write-Host "ERROR: SDL3 x64 libraries not found!" -ForegroundColor Red
    Write-Host "Expected: $SDL3Dir\lib\x64\SDL3.dll" -ForegroundColor Red
    exit 1
}

Write-Host "SDL3 Installation: OK" -ForegroundColor Green
Write-Host "  Location: $SDL3Dir" -ForegroundColor Gray
Write-Host "  x64 DLL: Found" -ForegroundColor Gray
Write-Host ""

# Clean build directory if requested
if ($Clean -or $Rebuild) {
    if (Test-Path $BuildDir) {
        Write-Host "Cleaning build directory..." -ForegroundColor Yellow
        Remove-Item -Recurse -Force $BuildDir
        Write-Host "Build directory cleaned" -ForegroundColor Green
        Write-Host ""
    }
}

# Create build directory
if (-not (Test-Path $BuildDir)) {
    Write-Host "Creating build directory..." -ForegroundColor Yellow
    New-Item -ItemType Directory -Path $BuildDir | Out-Null
}

# Check for vcpkg toolchain (optional dependencies)
$VcpkgToolchain = $null
$VcpkgPaths = @(
    "C:\vcpkg\scripts\buildsystems\vcpkg.cmake",
    "C:\dev\vcpkg\scripts\buildsystems\vcpkg.cmake",
    "$env:VCPKG_ROOT\scripts\buildsystems\vcpkg.cmake"
)

foreach ($path in $VcpkgPaths) {
    if (Test-Path $path) {
        $VcpkgToolchain = $path
        Write-Host "Found vcpkg: $path" -ForegroundColor Green
        break
    }
}

if (-not $VcpkgToolchain) {
    Write-Host "WARNING: vcpkg not found - optional dependencies may be missing" -ForegroundColor Yellow
    Write-Host "  Some features may be disabled (glm, zlib, etc.)" -ForegroundColor Gray
    Write-Host "  To install vcpkg: git clone https://github.com/Microsoft/vcpkg.git C:\vcpkg" -ForegroundColor Gray
    Write-Host ""
}

# Configure CMake
Write-Host "Configuring CMake with SDL3 x64..." -ForegroundColor Yellow
Write-Host "  Build Type: $BuildType" -ForegroundColor Gray
Write-Host "  SDL3_DIR: $SDL3Dir\cmake" -ForegroundColor Gray
Write-Host ""

Push-Location $BuildDir

$CMakeArgs = @(
    "..",
    "-G", "Visual Studio 17 2022",
    "-A", "x64",
    "-DSDL3_DIR=$SDL3Dir\cmake",
    "-DCMAKE_PREFIX_PATH=$SDL3Dir",
    "-DENABLE_MULTITHREADING=ON",
    "-DENABLE_SIMD=ON",
    "-DENABLE_TESTS=OFF",
    "-DENABLE_BENCHMARKS=OFF",
    "-DENABLE_VULKAN=OFF",
    "-DENABLE_MODERN_AUDIO=OFF"
)

if ($VcpkgToolchain) {
    $CMakeArgs += "-DCMAKE_TOOLCHAIN_FILE=$VcpkgToolchain"
}

& $CMake $CMakeArgs

if ($LASTEXITCODE -ne 0) {
    Write-Host ""
    Write-Host "ERROR: CMake configuration failed!" -ForegroundColor Red
    Pop-Location
    exit 1
}

Write-Host ""
Write-Host "Configuration successful!" -ForegroundColor Green
Write-Host ""

# Build project
Write-Host "Building OpenTyrian Modern ($BuildType)..." -ForegroundColor Yellow
& $CMake --build . --config $BuildType --parallel

if ($LASTEXITCODE -ne 0) {
    Write-Host ""
    Write-Host "ERROR: Build failed!" -ForegroundColor Red
    Pop-Location
    exit 1
}

Pop-Location

Write-Host ""
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "BUILD SUCCESSFUL!" -ForegroundColor Green
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""
Write-Host "Output directory: $BuildDir\$BuildType" -ForegroundColor White
Write-Host "Executable: $BuildDir\$BuildType\OpenTyrian.exe" -ForegroundColor White
Write-Host "SDL3.dll: Copied to output directory" -ForegroundColor White
Write-Host ""
Write-Host "To run the application:" -ForegroundColor Yellow
Write-Host "  cd build\$BuildType" -ForegroundColor Cyan
Write-Host "  .\OpenTyrian.exe" -ForegroundColor Cyan
Write-Host ""
