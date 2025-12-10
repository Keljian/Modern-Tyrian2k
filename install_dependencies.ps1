# Install Dependencies for OpenTyrian Modern
# This script sets up vcpkg and installs all required packages

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "OpenTyrian Modern - Dependency Installer" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# Check for vcpkg
$VcpkgPaths = @(
    "C:\vcpkg",
    "C:\dev\vcpkg",
    "$env:VCPKG_ROOT"
)

$VcpkgRoot = $null
foreach ($path in $VcpkgPaths) {
    if ($path -and (Test-Path "$path\vcpkg.exe")) {
        $VcpkgRoot = $path
        break
    }
}

if (-not $VcpkgRoot) {
    Write-Host "vcpkg not found. Installing to C:\vcpkg..." -ForegroundColor Yellow
    Write-Host ""

    $InstallPath = "C:\vcpkg"

    if (Test-Path $InstallPath) {
        Write-Host "Directory C:\vcpkg exists but vcpkg.exe not found" -ForegroundColor Yellow
        $response = Read-Host "Delete and reinstall? (y/N)"
        if ($response -eq "y" -or $response -eq "Y") {
            Remove-Item -Recurse -Force $InstallPath
        } else {
            Write-Host "Aborted" -ForegroundColor Red
            exit 1
        }
    }

    # Clone vcpkg
    Write-Host "Cloning vcpkg..." -ForegroundColor Yellow
    git clone https://github.com/Microsoft/vcpkg.git $InstallPath

    if ($LASTEXITCODE -ne 0) {
        Write-Host "ERROR: Failed to clone vcpkg" -ForegroundColor Red
        exit 1
    }

    # Bootstrap vcpkg
    Write-Host "Bootstrapping vcpkg..." -ForegroundColor Yellow
    Push-Location $InstallPath
    .\bootstrap-vcpkg.bat

    if ($LASTEXITCODE -ne 0) {
        Write-Host "ERROR: Failed to bootstrap vcpkg" -ForegroundColor Red
        Pop-Location
        exit 1
    }

    Pop-Location
    $VcpkgRoot = $InstallPath

    Write-Host "vcpkg installed successfully!" -ForegroundColor Green
    Write-Host ""
}

Write-Host "vcpkg found at: $VcpkgRoot" -ForegroundColor Green
Write-Host ""

# Install packages
$Packages = @(
    "glm",
    "zlib",
    "nlohmann-json"
)

Write-Host "Installing packages for x64-windows..." -ForegroundColor Yellow
Write-Host ""

foreach ($pkg in $Packages) {
    Write-Host "Installing $pkg..." -ForegroundColor Cyan
    & "$VcpkgRoot\vcpkg.exe" install $pkg --triplet x64-windows

    if ($LASTEXITCODE -ne 0) {
        Write-Host "WARNING: Failed to install $pkg" -ForegroundColor Yellow
    } else {
        Write-Host "  $pkg installed successfully" -ForegroundColor Green
    }
    Write-Host ""
}

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "INSTALLATION COMPLETE!" -ForegroundColor Green
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""
Write-Host "Installed packages:" -ForegroundColor White
foreach ($pkg in $Packages) {
    Write-Host "  - $pkg" -ForegroundColor Gray
}
Write-Host ""
Write-Host "vcpkg location: $VcpkgRoot" -ForegroundColor White
Write-Host ""
Write-Host "Next steps:" -ForegroundColor Yellow
Write-Host "  1. Run: .\build_with_sdl3.ps1" -ForegroundColor Cyan
Write-Host "  2. Or: .\build_vs2022.bat" -ForegroundColor Cyan
Write-Host ""
