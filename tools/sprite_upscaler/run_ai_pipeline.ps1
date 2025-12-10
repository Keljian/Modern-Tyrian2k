#!/usr/bin/env pwsh
<#
.SYNOPSIS
    Enhanced AI sprite upscaling pipeline with Real-ESRGAN and CUDA

.DESCRIPTION
    Complete pipeline for extracting, AI upscaling, and packing Tyrian sprites.
    Uses Real-ESRGAN for true AI upscaling with smooth edges and gradient blending.

.PARAMETER TyrianDataPath
    Path to Tyrian data directory containing .shp files

.PARAMETER OutputDir
    Base output directory (default: pipeline_ai_output)

.PARAMETER Scale
    Upscaling factor: 2 or 4 (default: 4)

.PARAMETER Mode
    Quality mode: smooth, balanced, or pixel-art (default: smooth)

.PARAMETER SpriteFile
    Specific .shp file to process (default: newsh0.shp)

.PARAMETER SkipExtract
    Skip extraction step (use existing sprites)

.PARAMETER SkipUpscale
    Skip upscaling step

.PARAMETER SkipAtlas
    Skip atlas generation

.PARAMETER NoCuda
    Disable CUDA, use CPU only

.EXAMPLE
    .\run_ai_pipeline.ps1 -TyrianDataPath "C:\TyrianData" -Scale 4 -Mode smooth

.EXAMPLE
    .\run_ai_pipeline.ps1 -TyrianDataPath "C:\TyrianData" -Scale 2 -Mode pixel-art -NoCuda
#>

param(
    [Parameter(Mandatory=$true)]
    [string]$TyrianDataPath,

    [string]$OutputDir = "pipeline_ai_output",

    [ValidateSet(2, 4)]
    [int]$Scale = 4,

    [ValidateSet("smooth", "balanced", "pixel-art")]
    [string]$Mode = "smooth",

    [string]$SpriteFile = "newsh0.shp",

    [switch]$SkipExtract,
    [switch]$SkipUpscale,
    [switch]$SkipAtlas,
    [switch]$NoCuda
)

$ErrorActionPreference = "Stop"

# Colors
function Write-Step {
    param([string]$Message)
    Write-Host "`n========================================" -ForegroundColor Cyan
    Write-Host $Message -ForegroundColor Cyan
    Write-Host "========================================" -ForegroundColor Cyan
}

function Write-Success {
    param([string]$Message)
    Write-Host "[OK] $Message" -ForegroundColor Green
}

function Write-Info {
    param([string]$Message)
    Write-Host "[INFO] $Message" -ForegroundColor Yellow
}

function Write-Error-Custom {
    param([string]$Message)
    Write-Host "[ERROR] $Message" -ForegroundColor Red
}

# Start
Write-Step "AI Sprite Upscaling Pipeline"
Write-Info "Output directory: $OutputDir"
Write-Info "Scale: ${Scale}x"
Write-Info "Mode: $Mode"
Write-Info "CUDA: $(if ($NoCuda) { 'Disabled' } else { 'Enabled' })"

# Verify TyrianData path
if (-not (Test-Path $TyrianDataPath)) {
    Write-Error-Custom "TyrianData path does not exist: $TyrianDataPath"
    exit 1
}

$shpPath = Join-Path $TyrianDataPath $SpriteFile
if (-not (Test-Path $shpPath)) {
    Write-Error-Custom "Sprite file not found: $shpPath"
    exit 1
}

$palettePath = Join-Path $TyrianDataPath "palette.dat"
if (-not (Test-Path $palettePath)) {
    Write-Error-Custom "Palette file not found: $palettePath"
    exit 1
}

# Verify Python environment
Write-Step "Verifying Python Environment"

$pythonCmd = if (Get-Command python -ErrorAction SilentlyContinue) { "python" } else { "python3" }
$pythonPath = Join-Path $PSScriptRoot "venv\Scripts\python.exe"

if (Test-Path $pythonPath) {
    $pythonCmd = $pythonPath
    Write-Success "Using virtual environment"
} else {
    Write-Info "Virtual environment not found, using system Python"
    Write-Info "Run .\setup.ps1 to create virtual environment"
}

# Check Python version
$pythonVersion = & $pythonCmd --version 2>&1
Write-Info "Python: $pythonVersion"

# Create output directories
$extractedDir = Join-Path $OutputDir "extracted"
$upscaledDir = Join-Path $OutputDir "upscaled_${Scale}x_${Mode}"
$atlasDir = Join-Path $OutputDir "atlas_${Scale}x_${Mode}"

New-Item -ItemType Directory -Force -Path $extractedDir | Out-Null
New-Item -ItemType Directory -Force -Path $upscaledDir | Out-Null
New-Item -ItemType Directory -Force -Path $atlasDir | Out-Null

# Timing
$totalStart = Get-Date

# Step 1: Extract sprites
if (-not $SkipExtract) {
    Write-Step "Step 1: Extracting Sprites"

    $extractStart = Get-Date

    & $pythonCmd (Join-Path $PSScriptRoot "extract_sprites_fixed.py") `
        $shpPath `
        -p $palettePath `
        -o $extractedDir

    if ($LASTEXITCODE -ne 0) {
        Write-Error-Custom "Extraction failed"
        exit 1
    }

    $extractTime = (Get-Date) - $extractStart
    Write-Success "Extraction complete in $($extractTime.TotalSeconds) seconds"

    $spriteCount = (Get-ChildItem -Path $extractedDir -Filter "*.png").Count
    Write-Info "Extracted $spriteCount sprites"
} else {
    Write-Info "Skipping extraction (using existing sprites)"
    $spriteCount = (Get-ChildItem -Path $extractedDir -Filter "*.png").Count
    Write-Info "Found $spriteCount sprites in $extractedDir"
}

# Step 2: AI Upscaling
if (-not $SkipUpscale) {
    Write-Step "Step 2: AI Upscaling (Real-ESRGAN)"
    Write-Info "This may take several minutes depending on GPU and sprite count..."

    $upscaleStart = Get-Date

    $cudaFlag = if ($NoCuda) { "--no-cuda" } else { "" }

    & $pythonCmd (Join-Path $PSScriptRoot "upscale_ai_enhanced.py") `
        -i $extractedDir `
        -o $upscaledDir `
        -s $Scale `
        -m $Mode `
        $cudaFlag

    if ($LASTEXITCODE -ne 0) {
        Write-Error-Custom "Upscaling failed"
        exit 1
    }

    $upscaleTime = (Get-Date) - $upscaleStart
    Write-Success "Upscaling complete in $($upscaleTime.TotalSeconds) seconds"

    $upscaledCount = (Get-ChildItem -Path $upscaledDir -Filter "*.png").Count
    Write-Info "Upscaled $upscaledCount sprites"

    $spritesPerSec = $upscaledCount / $upscaleTime.TotalSeconds
    Write-Info "Performance: $([math]::Round($spritesPerSec, 1)) sprites/second"
} else {
    Write-Info "Skipping upscaling (using existing sprites)"
}

# Step 3: Generate Atlas
if (-not $SkipAtlas) {
    Write-Step "Step 3: Generating Texture Atlas"

    $atlasStart = Get-Date

    $atlasPath = Join-Path $atlasDir "atlas"

    & $pythonCmd (Join-Path $PSScriptRoot "generate_atlas.py") `
        --input $upscaledDir `
        --output $atlasPath `
        --max-size 4096 `
        --padding 2

    if ($LASTEXITCODE -ne 0) {
        Write-Error-Custom "Atlas generation failed"
        exit 1
    }

    $atlasTime = (Get-Date) - $atlasStart
    Write-Success "Atlas generation complete in $($atlasTime.TotalSeconds) seconds"

    # Check atlas file
    $atlasPng = "$atlasPath.png"
    $atlasJson = "$atlasPath.json"

    if (Test-Path $atlasPng) {
        $atlasSize = (Get-Item $atlasPng).Length
        Write-Info "Atlas PNG: $([math]::Round($atlasSize / 1KB, 1)) KB"
    }

    # Generate preview
    Write-Info "Generating interactive preview..."

    & $pythonCmd (Join-Path $PSScriptRoot "preview_atlas.py") `
        $atlasPng `
        -m $atlasJson `
        -o (Join-Path $atlasDir "preview.html")

    if ($LASTEXITCODE -eq 0) {
        Write-Success "Preview generated: $(Join-Path $atlasDir 'preview.html')"
    }
} else {
    Write-Info "Skipping atlas generation"
}

# Generate comparison if original exists
Write-Step "Step 4: Generating Quality Comparison"

$comparisonPath = Join-Path $OutputDir "comparison_${Scale}x_${Mode}.html"

& $pythonCmd (Join-Path $PSScriptRoot "compare_sprites.py") `
    --original $extractedDir `
    --upscaled $upscaledDir `
    --output $comparisonPath `
    --max 20

if ($LASTEXITCODE -eq 0) {
    Write-Success "Comparison generated: $comparisonPath"
}

# Summary
$totalTime = (Get-Date) - $totalStart

Write-Step "Pipeline Complete!"
Write-Success "Total time: $($totalTime.TotalSeconds) seconds"
Write-Info "Output directory: $OutputDir"
Write-Info ""
Write-Info "Generated files:"
Write-Info "  - Extracted sprites: $extractedDir"
Write-Info "  - Upscaled sprites: $upscaledDir"
Write-Info "  - Atlas: $(Join-Path $atlasDir 'atlas.png')"
Write-Info "  - Preview: $(Join-Path $atlasDir 'preview.html')"
Write-Info "  - Comparison: $comparisonPath"
Write-Info ""
Write-Host "Open the preview and comparison HTML files in a web browser to view results!" -ForegroundColor Green
