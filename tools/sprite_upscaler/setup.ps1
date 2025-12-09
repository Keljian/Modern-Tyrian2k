# setup.ps1 - One-time setup for sprite upscaling pipeline
#
# Usage: .\setup.ps1

param(
    [string]$PythonPath = "python"
)

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Sprite Upscaler Setup" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# Check Python
Write-Host "Checking Python installation..." -ForegroundColor Yellow
try {
    $pythonVersion = & $PythonPath --version 2>&1
    Write-Host "Found: $pythonVersion" -ForegroundColor Green

    # Check version (need 3.10+)
    $versionMatch = $pythonVersion -match 'Python (\d+)\.(\d+)'
    if ($versionMatch) {
        $major = [int]$Matches[1]
        $minor = [int]$Matches[2]

        if ($major -lt 3 -or ($major -eq 3 -and $minor -lt 10)) {
            Write-Host "Error: Python 3.10+ required (found $major.$minor)" -ForegroundColor Red
            exit 1
        }
    }
} catch {
    Write-Host "Error: Python not found at '$PythonPath'" -ForegroundColor Red
    Write-Host "Please install Python 3.10+ and add to PATH" -ForegroundColor Red
    exit 1
}

# Create virtual environment
$venvPath = Join-Path $PSScriptRoot "venv"
if (Test-Path $venvPath) {
    Write-Host "Virtual environment already exists at: $venvPath" -ForegroundColor Yellow
    $response = Read-Host "Recreate? (y/N)"
    if ($response -eq "y" -or $response -eq "Y") {
        Remove-Item -Recurse -Force $venvPath
    } else {
        Write-Host "Skipping venv creation" -ForegroundColor Yellow
    }
}

if (-not (Test-Path $venvPath)) {
    Write-Host "Creating virtual environment..." -ForegroundColor Yellow
    & $PythonPath -m venv $venvPath
    if ($LASTEXITCODE -ne 0) {
        Write-Host "Error: Failed to create virtual environment" -ForegroundColor Red
        exit 1
    }
    Write-Host "Created: $venvPath" -ForegroundColor Green
}

# Activate and install dependencies
Write-Host "Installing dependencies..." -ForegroundColor Yellow
$pipPath = Join-Path $venvPath "Scripts\pip.exe"

Write-Host "  Upgrading pip..." -ForegroundColor Gray
& $pipPath install --upgrade pip --quiet
if ($LASTEXITCODE -ne 0) {
    Write-Host "Warning: pip upgrade failed (continuing anyway)" -ForegroundColor Yellow
}

Write-Host "  Installing packages from requirements.txt..." -ForegroundColor Gray
& $pipPath install -r (Join-Path $PSScriptRoot "requirements.txt")
if ($LASTEXITCODE -ne 0) {
    Write-Host "Error: Package installation failed" -ForegroundColor Red
    exit 1
}

# Verify Real-ESRGAN
Write-Host "Verifying Real-ESRGAN installation..." -ForegroundColor Yellow
$pythonExe = Join-Path $venvPath "Scripts\python.exe"
$testScript = @"
try:
    from realesrgan import RealESRGANer
    print('Real-ESRGAN: OK')
except ImportError as e:
    print(f'Real-ESRGAN: FAILED - {e}')
    exit(1)

try:
    from PIL import Image
    print('Pillow: OK')
except ImportError as e:
    print(f'Pillow: FAILED - {e}')
    exit(1)

try:
    import numpy
    print('NumPy: OK')
except ImportError as e:
    print(f'NumPy: FAILED - {e}')
    exit(1)

try:
    import torch
    print(f'PyTorch: OK (CUDA available: {torch.cuda.is_available()})')
except ImportError as e:
    print(f'PyTorch: FAILED - {e}')
    exit(1)

print('All dependencies verified!')
"@

& $pythonExe -c $testScript
if ($LASTEXITCODE -ne 0) {
    Write-Host "Dependency verification failed!" -ForegroundColor Red
    exit 1
}

Write-Host ""
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Setup Complete!" -ForegroundColor Green
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""
Write-Host "To run the pipeline:" -ForegroundColor White
Write-Host "  .\run_pipeline.ps1 -TyrianDataPath 'C:\TyrianData'" -ForegroundColor Cyan
Write-Host ""
Write-Host "Individual scripts:" -ForegroundColor White
Write-Host "  .\venv\Scripts\python.exe extract_sprites.py --help" -ForegroundColor Gray
Write-Host "  .\venv\Scripts\python.exe upscale.py --help" -ForegroundColor Gray
Write-Host "  .\venv\Scripts\python.exe post_process.py --help" -ForegroundColor Gray
Write-Host "  .\venv\Scripts\python.exe generate_atlas.py --help" -ForegroundColor Gray
Write-Host ""
