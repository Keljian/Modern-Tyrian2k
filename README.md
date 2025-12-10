# OpenTyrian Modern

A comprehensive modernization of OpenTyrian (Tyrian 2000) bringing 1995 game technology to 2025 while preserving the original gameplay experience.

## Features

- **Graphics**: Vulkan renderer, AI-upscaled sprites, 144Hz interpolation, particle effects
- **Audio**: Modern synthesis, spatial audio, reverb/effects, 96kHz output
- **Performance**: Multi-threaded architecture, SIMD optimizations, <5% CPU usage
- **Compatibility**: All features optional via feature flags, backward compatible with original saves/replays

## Requirements

- Windows 11 (primary target)
- Visual Studio 2022 (17.8+)
- Vulkan SDK 1.3.268.0+ (optional, for Vulkan renderer)
- Python 3.10+ (for sprite upscaling pipeline)
- Original Tyrian 2000 data files

## Quick Start

### 1. Clone Repository

```powershell
git clone https://github.com/Keljian/Modern-Tyrian2k.git
cd Modern-Tyrian2k
```

### 2. Install Dependencies

```powershell
# Install vcpkg dependencies
vcpkg install --triplet x64-windows
```

### 3. Configure and Build

```powershell
# Configure CMake
cmake -B build -G "Visual Studio 17 2022" -A x64

# Build
cmake --build build --config Release
```

### 4. Run

```powershell
cd build/Release
.\OpenTyrian.exe
```

## Configuration

Edit `config/features.cfg` to enable/disable features:

```ini
[Graphics]
vulkan=false              # Use Vulkan renderer (requires Vulkan SDK)
enhanced_sprites=false    # Use AI-upscaled sprites
frame_interpolation=false # Enable 144Hz interpolation
graphics_modernization=0  # Blend factor 0.0-1.0

[Audio]
modern_audio=false        # Enhanced synthesis
spatial_audio=false       # 3D audio positioning
audio_modernization=0     # Blend factor 0.0-1.0
```

## Project Structure

```
Modern-Tyrian2k/
├── src/
│   ├── core/           # Core systems (feature flags, platform)
│   ├── logic/          # Game logic (70Hz, deterministic)
│   ├── graphics/       # Rendering (Vulkan, SDL2, effects)
│   ├── audio/          # Audio (synthesis, mixing, effects)
│   ├── threading/      # Thread management
│   └── legacy/         # Original OpenTyrian code
├── assets/
│   ├── sprites/        # Sprite atlases
│   ├── shaders/        # Vulkan shaders
│   └── audio/          # Audio patches and samples
├── tools/
│   ├── sprite_upscaler/  # AI upscaling pipeline
│   ├── asset_packer/     # Asset packaging
│   └── shader_compiler/  # Shader compilation
├── test/               # Tests and benchmarks
├── config/             # Configuration files
└── docs/               # Documentation

```

## Development

See [CLAUDE.md](CLAUDE.md) for architecture and coding standards.
See [TODO.md](TODO.md) for task breakdown.

### Project Status

**Phase 0:** ✅ Complete (Project Setup & Infrastructure)  
**Phase 1:** ✅ Complete (Sprite Upscaling Pipeline)  
**Phase 2:** ⏳ Next (Core Engine Refactor)

The sprite upscaling pipeline is fully operational with AI-powered upscaling, atlas generation, and comprehensive tooling.

## License

OpenTyrian Modern is based on OpenTyrian 2000 by KScl.
Original Tyrian by Eclipse Software.

## Credits

- **Base Source**: [OpenTyrian 2000](https://github.com/KScl/opentyrian2000) by KScl
- **Original Game**: Tyrian 2000 by Eclipse Software
- **Modernization**: Modern-Tyrian2k Team
