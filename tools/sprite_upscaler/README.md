# Sprite Upscaling Pipeline

True AI-powered sprite upscaling with Real-ESRGAN and CUDA acceleration.

## Overview

This pipeline extracts original Tyrian sprites, upscales them using **Real-ESRGAN AI** with CUDA acceleration, applies smart edge smoothing and gradient blending, and packs them into optimized atlases.

## ✨ New: Enhanced AI Upscaling

The enhanced AI upscaling system provides:
- **Real-ESRGAN** neural network upscaling (true AI, not just bicubic)
- **CUDA acceleration** for 10-50x faster processing (GPU)
- **Smart edge detection** and preservation
- **Gradient blending** for smooth transitions
- **3 quality modes**: smooth, balanced, pixel-art

See [AI_UPSCALING_GUIDE.md](AI_UPSCALING_GUIDE.md) for detailed documentation.

## Quick Start

### Enhanced AI Pipeline (Recommended)
```powershell
# One-time setup
.\setup.ps1

# Run AI upscaling pipeline (smooth, 4x)
.\run_ai_pipeline.ps1 -TyrianDataPath "C:\TyrianData" -Scale 4 -Mode smooth

# Quick test with 5 sprites
.\test_ai_upscale.ps1 -Scale 2 -Mode smooth
```

### Legacy Pipeline (Basic Bicubic)
```powershell
# Run basic pipeline (no AI)
.\run_pipeline.ps1 -TyrianDataPath "C:\TyrianData"
```

## Pipeline Steps

1. **Extract** (`extract_sprites.py`) - Extracts sprites from Tyrian data files
2. **Upscale** (`upscale.py`) - AI upscaling with Real-ESRGAN
3. **Post-process** (`post_process.py`) - Edge sharpening and color preservation
4. **Atlas** (`generate_atlas.py`) - Pack into texture atlas
5. **Pack** (`pack_assets.py`) - Create binary .pak file

## Tools

### Core Pipeline Scripts
| Script | Purpose |
|--------|---------|
| `setup.ps1` | Install dependencies (one-time) |
| `run_ai_pipeline.ps1` | **Enhanced AI pipeline** (Real-ESRGAN + CUDA) |
| `run_pipeline.ps1` | Legacy pipeline (basic bicubic) |
| `test_ai_upscale.ps1` | Quick test with sample sprites |

### Processing Tools
| Script | Purpose |
|--------|---------|
| `extract_sprites_fixed.py` | Extract sprites from .shp files |
| `upscale_ai_enhanced.py` | **AI upscaling** (Real-ESRGAN) |
| `upscale_fixed.py` | Basic upscaling (bicubic fallback) |
| `generate_atlas.py` | Pack sprites into texture atlas |
| `post_process.py` | Edge sharpening and color correction |

### Utility Tools
| Script | Purpose |
|--------|---------|
| `preview_atlas.py` | Interactive HTML atlas viewer |
| `compare_sprites.py` | Side-by-side quality comparison |
| `pack_assets.py` | Binary .pak file packing |

## Output Files

| File | Description |
|------|-------------|
| `atlas_4x.png` | 4x upscaled sprite atlas |
| `atlas_2x.png` | 2x upscaled sprite atlas |
| `metadata_*.json` | Sprite coordinates and metadata |
| `sprites.pak` | Compressed binary package |
| `preview.html` | Interactive atlas viewer |

## Requirements

- Python 3.10+
- NVIDIA GPU with CUDA (recommended)
- 8GB+ VRAM for 4x upscaling
- Tyrian 2000 data files

## Configuration

Edit `config.json` to customize:

```json
{
  "scale_factors": [2, 4],
  "model": "realesrgan-x4plus",
  "edge_sharpening": 0.3,
  "atlas_max_size": 8192,
  "compression_level": 9
}
```

## Usage Examples

### Basic Pipeline
```powershell
.\run_pipeline.ps1 -TyrianDataPath "C:\TyrianData" -ScaleFactor 4
```

### Generate Preview
```bash
python preview_atlas.py atlas_4x.png --metadata atlas_4x.json
```

### Compare Original vs Upscaled
```bash
python compare_sprites.py --original extracted/ --upscaled upscaled_4x/
```

### Pack Assets
```bash
python pack_assets.py --atlas atlas_4x.png --metadata atlas_4x.json
```

## Integration with Main Project

The pipeline generates assets that are loaded by the main OpenTyrian executable:

1. **Feature Flag**: Set `useEnhancedSprites=true` in `config/features.cfg`
2. **Atlas Loading**: `src/graphics/sprites/sprite_manager.cpp` loads `atlas_4x.png`
3. **Metadata**: `src/graphics/sprites/atlas.cpp` reads `atlas_4x.json`
4. **Binary Format**: Runtime can load either PNG+JSON or compressed `.pak` files

## File Structure

```
assets/sprites/
├── original/              # Extracted originals
│   ├── sprite_tyrian_0001.png
│   ├── sprite_tyrian_0002.png
│   └── metadata.json
├── upscaled_2x/           # 2x upscaled
│   ├── atlas_2x.png
│   ├── atlas_2x.json
│   └── sprites.pak
└── upscaled_4x/           # 4x upscaled
    ├── atlas_4x.png
    ├── atlas_4x.json
    └── sprites.pak
```

## Troubleshooting

### Common Issues

1. **CUDA out of memory**: Use smaller scale factor or CPU mode
2. **Missing sprites**: Check TyrianData path and file permissions
3. **Poor quality**: Adjust post-processing parameters

### Debug Mode

```powershell
.\run_pipeline.ps1 -TyrianDataPath "C:\TyrianData" -ScaleFactor 2 -SkipExtract
```

## Performance

| Scale Factor | VRAM Usage | Time (1000 sprites) |
|--------------|------------|---------------------|
| 2x           | 2GB        | ~5 minutes          |
| 4x           | 8GB        | ~15 minutes         |

## License

This pipeline is part of the OpenTyrian Modern project. See main project LICENSE for details.