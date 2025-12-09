# run_pipeline.ps1 - Full sprite upscaling pipeline automation
#
# Usage: .\run_pipeline.ps1 -TyrianDataPath "C:\TyrianData"

param(
    [Parameter(Mandatory=$true)]
    [string]$TyrianDataPath,

    [string]$OutputRoot = "..\..\assets\sprites",
    [int]$ScaleFactor = 4,
    [switch]$SkipExtraction,
    [switch]$SkipUpscaling,
    [switch]$SkipPostProcess,
    [switch]$SkipAtlas,
    [switch]$GeneratePreview
)

$ErrorActionPreference = "Stop"

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "OpenTyrian Sprite Upscaling Pipeline" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# Verify Python environment
$pythonExe = Join-Path $PSScriptRoot "venv\Scripts\python.exe"
if (-not (Test-Path $pythonExe)) {
    Write-Host "Error: Python virtual environment not found!" -ForegroundColor Red
    Write-Host "Please run setup.ps1 first" -ForegroundColor Red
    exit 1
}

# Verify Tyrian data path
if (-not (Test-Path $TyrianDataPath)) {
    Write-Host "Error: Tyrian data path not found: $TyrianDataPath" -ForegroundColor Red
    exit 1
}

# Create output directories
$extractedDir = Join-Path $PSScriptRoot "output\extracted"
$upscaledDir = Join-Path $PSScriptRoot "output\upscaled_${ScaleFactor}x"
$processedDir = Join-Path $PSScriptRoot "output\processed_${ScaleFactor}x"
$atlasPath = Join-Path $OutputRoot "upscaled_${ScaleFactor}x\atlas_${ScaleFactor}x.png"

New-Item -ItemType Directory -Force -Path (Split-Path $atlasPath) | Out-Null

# Track timing
$totalTimer = [Diagnostics.Stopwatch]::StartNew()

# Step 1: Extract sprites
if (-not $SkipExtraction) {
    Write-Host "[1/5] Extracting sprites from Tyrian data..." -ForegroundColor Yellow
    $stepTimer = [Diagnostics.Stopwatch]::StartNew()

    & $pythonExe (Join-Path $PSScriptRoot "extract_sprites.py") `
        --input $TyrianDataPath `
        --output $extractedDir

    if ($LASTEXITCODE -ne 0) {
        Write-Host "Extraction failed!" -ForegroundColor Red
        exit 1
    }

    $stepTimer.Stop()
    Write-Host "  Completed in $($stepTimer.Elapsed.TotalSeconds.ToString('F1'))s" -ForegroundColor Green
    Write-Host ""
} else {
    Write-Host "[1/5] Skipping extraction (using existing sprites)" -ForegroundColor Gray
    Write-Host ""
}

# Step 2: AI Upscaling
if (-not $SkipUpscaling) {
    Write-Host "[2/5] AI upscaling to ${ScaleFactor}x..." -ForegroundColor Yellow
    $stepTimer = [Diagnostics.Stopwatch]::StartNew()

    $model = if ($ScaleFactor -eq 2) { "RealESRGAN_x2plus" } else { "RealESRGAN_x4plus" }

    & $pythonExe (Join-Path $PSScriptRoot "upscale.py") `
        --input $extractedDir `
        --output $upscaledDir `
        --scale $ScaleFactor `
        --model $model

    if ($LASTEXITCODE -ne 0) {
        Write-Host "Upscaling failed!" -ForegroundColor Red
        exit 1
    }

    $stepTimer.Stop()
    Write-Host "  Completed in $($stepTimer.Elapsed.TotalSeconds.ToString('F1'))s" -ForegroundColor Green
    Write-Host ""
} else {
    Write-Host "[2/5] Skipping upscaling (using existing upscaled sprites)" -ForegroundColor Gray
    Write-Host ""
}

# Step 3: Post-processing
if (-not $SkipPostProcess) {
    Write-Host "[3/5] Post-processing (sharpening, edge preservation)..." -ForegroundColor Yellow
    $stepTimer = [Diagnostics.Stopwatch]::StartNew()

    & $pythonExe (Join-Path $PSScriptRoot "post_process.py") `
        --input $upscaledDir `
        --output $processedDir `
        --sharpen 0.3 `
        --contrast 1.1

    if ($LASTEXITCODE -ne 0) {
        Write-Host "Post-processing failed!" -ForegroundColor Red
        exit 1
    }

    $stepTimer.Stop()
    Write-Host "  Completed in $($stepTimer.Elapsed.TotalSeconds.ToString('F1'))s" -ForegroundColor Green
    Write-Host ""
} else {
    Write-Host "[3/5] Skipping post-processing" -ForegroundColor Gray
    Write-Host ""
}

# Step 4: Generate atlas
if (-not $SkipAtlas) {
    Write-Host "[4/5] Generating texture atlas..." -ForegroundColor Yellow
    $stepTimer = [Diagnostics.Stopwatch]::StartNew()

    & $pythonExe (Join-Path $PSScriptRoot "generate_atlas.py") `
        --input $processedDir `
        --output $atlasPath `
        --max-size 8192 `
        --padding 2

    if ($LASTEXITCODE -ne 0) {
        Write-Host "Atlas generation failed!" -ForegroundColor Red
        exit 1
    }

    $stepTimer.Stop()
    Write-Host "  Completed in $($stepTimer.Elapsed.TotalSeconds.ToString('F1'))s" -ForegroundColor Green
    Write-Host ""
} else {
    Write-Host "[4/5] Skipping atlas generation" -ForegroundColor Gray
    Write-Host ""
}

# Step 5: Optional preview generation
if ($GeneratePreview) {
    Write-Host "[5/5] Generating preview..." -ForegroundColor Yellow
    $stepTimer = [Diagnostics.Stopwatch]::StartNew()

    $previewPath = Join-Path $PSScriptRoot "output\preview_${ScaleFactor}x.html"

    & $pythonExe (Join-Path $PSScriptRoot "preview_atlas.py") `
        $atlasPath `
        --metadata ($atlasPath -replace '\.png$', '.json') `
        --output $previewPath

    if ($LASTEXITCODE -ne 0) {
        Write-Host "Preview generation failed!" -ForegroundColor Red
        exit 1
    }

    $stepTimer.Stop()
    Write-Host "  Completed in $($stepTimer.Elapsed.TotalSeconds.ToString('F1'))s" -ForegroundColor Green
    Write-Host ""
    Write-Host "  Preview: $previewPath" -ForegroundColor Cyan
} else {
    Write-Host "[5/5] Skipping preview generation (use -GeneratePreview to enable)" -ForegroundColor Gray
    Write-Host ""
}

# Summary
$totalTimer.Stop()
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Pipeline Complete!" -ForegroundColor Green
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""
Write-Host "Total time: $($totalTimer.Elapsed.TotalMinutes.ToString('F1')) minutes" -ForegroundColor White
Write-Host ""
Write-Host "Output files:" -ForegroundColor White
Write-Host "  Atlas: $atlasPath" -ForegroundColor Cyan
Write-Host "  Metadata: $($atlasPath -replace '\.png$', '.json')" -ForegroundColor Cyan
Write-Host ""
Write-Host "To view the atlas, run:" -ForegroundColor White
Write-Host "  .\venv\Scripts\python.exe preview_atlas.py `"$atlasPath`"" -ForegroundColor Cyan
Write-Host ""
