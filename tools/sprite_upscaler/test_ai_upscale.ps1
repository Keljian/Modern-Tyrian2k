#!/usr/bin/env pwsh
<#
.SYNOPSIS
    Quick test of AI upscaling with a small sample

.DESCRIPTION
    Tests the AI upscaling system with a few sprites to verify functionality
#>

param(
    [int]$Scale = 2,
    [ValidateSet("smooth", "balanced", "pixel-art")]
    [string]$Mode = "smooth",
    [switch]$NoCuda
)

$ErrorActionPreference = "Stop"

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "AI Upscaling Quick Test" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan

# Check if we have test sprites
$testInputDir = Join-Path $PSScriptRoot "extracted_newsh0"
if (-not (Test-Path $testInputDir)) {
    Write-Host "Error: Test sprites not found at $testInputDir" -ForegroundColor Red
    Write-Host "Run extraction first to create test sprites" -ForegroundColor Yellow
    exit 1
}

$testSprites = Get-ChildItem -Path $testInputDir -Filter "*.png" | Select-Object -First 5

if ($testSprites.Count -eq 0) {
    Write-Host "Error: No PNG files found in $testInputDir" -ForegroundColor Red
    exit 1
}

Write-Host "Found $($testSprites.Count) test sprites" -ForegroundColor Green

# Create test output directory
$testOutputDir = Join-Path $PSScriptRoot "test_ai_output_${Scale}x_${Mode}"
New-Item -ItemType Directory -Force -Path $testOutputDir | Out-Null

Write-Host "Output directory: $testOutputDir" -ForegroundColor Yellow

# Get Python
$pythonCmd = if (Test-Path (Join-Path $PSScriptRoot "venv\Scripts\python.exe")) {
    Join-Path $PSScriptRoot "venv\Scripts\python.exe"
} else {
    "python"
}

Write-Host "Python: $pythonCmd" -ForegroundColor Yellow

# Run upscaling
Write-Host "`nStarting AI upscaling..." -ForegroundColor Cyan

$cudaFlag = if ($NoCuda) { "--no-cuda" } else { "" }

& $pythonCmd (Join-Path $PSScriptRoot "upscale_ai_enhanced.py") `
    -i $testInputDir `
    -o $testOutputDir `
    -s $Scale `
    -m $Mode `
    $cudaFlag

if ($LASTEXITCODE -eq 0) {
    Write-Host "`n========================================" -ForegroundColor Green
    Write-Host "Test Complete!" -ForegroundColor Green
    Write-Host "========================================" -ForegroundColor Green
    Write-Host "Check output: $testOutputDir" -ForegroundColor Yellow

    # Generate comparison
    Write-Host "`nGenerating comparison..." -ForegroundColor Cyan
    $comparisonPath = Join-Path $PSScriptRoot "test_comparison_${Scale}x_${Mode}.html"

    & $pythonCmd (Join-Path $PSScriptRoot "compare_sprites.py") `
        --original $testInputDir `
        --upscaled $testOutputDir `
        --output $comparisonPath `
        --max 5

    if ($LASTEXITCODE -eq 0) {
        Write-Host "Comparison: $comparisonPath" -ForegroundColor Green
        Write-Host "`nOpen $comparisonPath in a web browser to view results!" -ForegroundColor Green
    }
} else {
    Write-Host "`nTest failed!" -ForegroundColor Red
    exit 1
}
