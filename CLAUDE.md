# OpenTyrian Modernization Project

## Project Overview

This is a comprehensive modernization of OpenTyrian (Tyrian 2000 source port) to leverage modern hardware while preserving the original gameplay experience. The goal is to bring 1995 game technology into 2025 without sacrificing what made Tyrian special.

**Development Environment:**
- IDE: Visual Studio 2022 (17.8+)
- Platform: Windows 11 (primary target)
- Toolchain: MSVC v143 with C++20

**Target Hardware:**
- CPU: AMD Ryzen 9950X (16-core Zen 5, AVX-512 support)
- GPU: NVIDIA RTX 4080
- Display: 144Hz (1440p or higher)
- RAM: Modern system (16GB+)

**Core Principles:**
1. **Gameplay preservation**: Original 70Hz game logic is SACRED — never modify
2. **Visual enhancement**: Modernize graphics while respecting pixel art aesthetic
3. **Audio enhancement**: Improve OPL synthesis while preserving musical intent
4. **Performance**: Target <5% CPU usage, locked 144 FPS
5. **Compatibility**: All features optional via feature flags
6. **Testability**: Every change must be validated against regression tests

---

## Architecture Overview

### Current Architecture (Before Refactor)

```
┌─────────────────────────────────────────┐
│         SDL2 Main Loop (70Hz)           │
├─────────────────────────────────────────┤
│  Input → Logic → Render → Present       │
│  (Sequential, single-threaded)          │
├─────────────────────────────────────────┤
│  Graphics: SDL2 Software Rendering      │
│  Resolution: 320x200 (fixed)            │
│  Scaler: xBRZ 2x-6x                     │
├─────────────────────────────────────────┤
│  Audio: OPL3 Emulation                  │
│  Sample Rate: 44.1kHz                   │
│  Mixing: Software, 8 channels           │
└─────────────────────────────────────────┘
```

### Target Architecture (After Refactor)

```
┌────────────────────────────────────────────────────────────────────┐
│                        Main Coordinator                            │
├────────────────────────────────────────────────────────────────────┤
│                                                                    │
│  ┌─────────────────┐  ┌───────────────────┐  ┌──────────────────┐ │
│  │  Logic Thread   │  │  Render Thread    │  │   Audio Thread   │ │
│  │  (70Hz fixed)   │  │  (144Hz variable) │  │   (real-time)    │ │
│  │                 │  │                   │  │                  │ │
│  │  - Input        │  │  - Interpolation  │  │  - Synthesis     │ │
│  │  - Physics      │  │  - Vulkan draw    │  │  - Effects       │ │
│  │  - AI           │  │  - Post-FX        │  │  - Spatial       │ │
│  │  - Collisions   │  │  - Present        │  │  - Mixing        │ │
│  └─────────────────┘  └───────────────────┘  └──────────────────┘ │
│                                                                    │
├────────────────────────────────────────────────────────────────────┤
│  ┌────────────────────────────────────────────────────────────┐   │
│  │                Rendering Pipeline (Vulkan)                 │   │
│  │                                                            │   │
│  │  Native Resolution (1440p+) ← Upscaled Sprites ← Logic     │   │
│  │       ↓                                                    │   │
│  │  Post-Processing Effects (lighting, particles, trails)     │   │
│  │       ↓                                                    │   │
│  │  Presentation (144Hz VSync)                                │   │
│  └────────────────────────────────────────────────────────────┘   │
│                                                                    │
├────────────────────────────────────────────────────────────────────┤
│  ┌────────────────────────────────────────────────────────────┐   │
│  │                  Audio Pipeline (96kHz)                    │   │
│  │                                                            │   │
│  │  OPL3 Base ← Enhanced FM ← Reverb/Delay ← Compressor       │   │
│  │      ↓            ↓             ↓              ↓           │   │
│  │  Samples → Spatial 3D → Stereo Width → Limiter → Out       │   │
│  └────────────────────────────────────────────────────────────┘   │
│                                                                    │
└────────────────────────────────────────────────────────────────────┘
```

---

## Technology Stack

### Graphics

**Rendering:**
- **Vulkan 1.3**: Modern GPU API for maximum performance
- **vk-bootstrap**: Simplified Vulkan initialization
- **VMA (Vulkan Memory Allocator)**: Efficient GPU memory management
- **SPIRV-Cross**: Shader compilation

**Image Processing:**
- **Real-ESRGAN**: AI sprite upscaling (preprocessing)
- **stb_image**: Texture loading
- **Signed Distance Fields**: Resolution-independent text/UI

**Math:**
- **GLM**: Vector/matrix math
- **AVX-512**: SIMD operations where applicable

### Audio

**Synthesis:**
- **Nuked OPL3**: Cycle-accurate OPL emulation (baseline)
- **Surge XT**: Modern synthesis engine (enhancement)
- **CLAP/VST3**: Plugin hosting for effects

**Processing:**
- **libsamplerate**: High-quality resampling
- **Freeverb**: Reverb implementation
- **Compressor/Limiter**: Custom implementations with AVX

**Spatial Audio:**
- **OpenAL Soft**: 3D audio positioning
- **HRTF**: Binaural audio for headphones

### Threading

**Core:**
- **C++20 std::thread**: Thread management
- **C++20 std::jthread**: Auto-joining threads
- **std::atomic**: Lock-free primitives
- **moodycamel::ConcurrentQueue**: Lock-free MPMC queue

**Synchronization:**
- **std::condition_variable**: Thread coordination
- **std::barrier**: Multi-thread synchronization (C++20)

### Build System

**Visual Studio 2022 Solution:**
- CMake 3.25+ generates .sln file
- MSVC v143 toolset
- C++20 language standard (`/std:c++20`)
- AVX-512 intrinsics support (`/arch:AVX512`)
- Multi-processor compilation (`/MP`)
- Windows 10 SDK (10.0.22621.0+)

### Testing

**Frameworks:**
- **Catch2**: Unit testing
- **Google Benchmark**: Performance testing

**Visual/Audio:**
- Custom regression testing framework (see `test/regression/`)

---

## Project Structure

```
OpenTyrianModern.sln                    # Main solution file
├── OpenTyrian/                         # Main game project (EXE)
│   ├── OpenTyrian.vcxproj
│   └── src/...
├── OpenTyrianCore/                     # Core library (LIB)
│   ├── OpenTyrianCore.vcxproj
│   └── src/core/...
├── GraphicsEngine/                     # Graphics library (LIB)
│   ├── GraphicsEngine.vcxproj
│   └── src/graphics/...
├── AudioEngine/                        # Audio library (LIB)
│   ├── AudioEngine.vcxproj
│   └── src/audio/...
├── Threading/                          # Threading library (LIB)
│   ├── Threading.vcxproj
│   └── src/threading/...
├── Tests/                              # Test projects
│   ├── UnitTests/
│   ├── VisualRegression/
│   ├── AudioRegression/
│   └── Benchmarks/
└── Tools/                              # Utility projects
    ├── SpriteUpscaler/
    ├── AssetPacker/
    └── ShaderCompiler/
```

### Detailed Source Layout

```
src/
├── core/
│   ├── game_loop.cpp/.h          # Main coordinator
│   ├── feature_flags.cpp/.h      # Runtime configuration
│   └── platform_win32.cpp/.h     # Windows-specific code
├── logic/
│   ├── physics.cpp/.h            # Game physics (70Hz)
│   ├── ai.cpp/.h                 # Enemy AI
│   ├── collision.cpp/.h          # Collision detection
│   └── entities.cpp/.h           # Game objects
├── graphics/
│   ├── vulkan/
│   │   ├── renderer.cpp/.h       # Vulkan renderer
│   │   ├── pipeline.cpp/.h       # Graphics pipeline
│   │   ├── texture.cpp/.h        # Texture management
│   │   └── command_buffer.cpp/.h # Command recording
│   ├── legacy/
│   │   └── sdl_renderer.cpp/.h   # Original SDL2 path
│   ├── sprites/
│   │   ├── sprite_manager.cpp/.h # Sprite loading/caching
│   │   ├── upscaler.cpp/.h       # Runtime upscaling
│   │   └── atlas.cpp/.h          # Texture atlas
│   └── effects/
│       ├── particles.cpp/.h      # Particle systems
│       ├── lighting.cpp/.h       # Dynamic lighting
│       └── post_process.cpp/.h   # Post-processing
├── audio/
│   ├── engine/
│   │   ├── opl_emulator.cpp/.h   # OPL3 emulation
│   │   ├── modern_synth.cpp/.h   # Enhanced synthesis
│   │   └── sampler.cpp/.h        # Sample playback
│   ├── effects/
│   │   ├── reverb.cpp/.h         # Reverb processor
│   │   ├── delay.cpp/.h          # Delay/echo
│   │   ├── compressor.cpp/.h     # Dynamics
│   │   └── spatial.cpp/.h        # 3D positioning
│   ├── mixer/
│   │   ├── mixer_avx512.cpp      # AVX-512 mixing
│   │   ├── mixer_avx2.cpp        # AVX2 fallback
│   │   ├── mixer_sse2.cpp        # SSE2 fallback
│   │   ├── mixer_scalar.cpp      # Scalar fallback
│   │   └── mixer.h
│   └── legacy/
│       └── loudness.cpp/.h       # Original audio system
├── threading/
│   ├── thread_pool.cpp/.h        # Worker pool
│   ├── job_system.cpp/.h         # Task scheduling
│   └── sync_primitives.cpp/.h    # Lock-free structures
└── legacy/
    ├── video.cpp/.h              # Original rendering (preserved)
    ├── xbrz.cpp/.h               # xBRZ scaler (preserved)
    └── lds_play.cpp/.h           # Original audio (preserved)
```

---

## Critical Constraints

### 1. Game Logic Timing (SACRED — NEVER MODIFY)

```cpp
// Game logic MUST run at exactly 70Hz
constexpr int LOGIC_HZ = 70;
constexpr double LOGIC_TIMESTEP = 1.0 / 70.0;  // 14.285714ms

// This timing is hardcoded into:
// - Physics calculations
// - Collision detection  
// - AI behavior
// - Weapon fire rates
// - Enemy spawn timing
// - Replay system

// NEVER CHANGE THIS OR REPLAYS BREAK
```

### 2. Determinism Requirements

```cpp
// All gameplay code must be deterministic:
// - Same inputs → same outputs (bit-exact)
// - No floating point where it affects gameplay
// - No random() without seeded RNG
// - No thread timing dependencies in logic

// Graphics/audio can be non-deterministic
// Logic thread MUST be deterministic
```

### 3. Backward Compatibility

```cpp
// Must support:
// - Original save files
// - Original config files  
// - Original replays
// - Original asset formats

// New features add data, never change existing formats
```

### 4. Performance Budget

| Resource | Budget |
|----------|--------|
| CPU | <5% average (800MHz / 16000MHz) |
| GPU | <10% average (RTX 4080) |
| RAM | <500MB total |
| VRAM | <1GB total |
| Latency | <10ms input to display |

---

## Feature Flag System

All new features MUST be behind feature flags with safe defaults (OFF for new features).

```cpp
// src/core/feature_flags.h
struct FeatureFlags {
    // Graphics
    bool useVulkanRenderer = false;      // Default: SDL2
    bool useEnhancedSprites = false;     // Default: Original
    bool useFrameInterpolation = false;  // Default: 70Hz fixed
    bool useParticleEffects = false;     // Default: Original particles
    bool useDynamicLighting = false;     // Default: No lighting
    bool usePostProcessing = false;      // Default: No post-FX
    
    // Audio
    bool useModernAudio = false;         // Default: OPL only
    bool useSpatialAudio = false;        // Default: Mono/stereo
    bool useAudioEffects = false;        // Default: No reverb/etc
    bool useHighSampleRate = false;      // Default: 44.1kHz
    
    // Threading
    bool useMultithreading = false;      // Default: Single-threaded
    bool useJobSystem = false;           // Default: Sequential
    
    // Performance
    bool useSIMD = true;                 // Default: ON (safe)
    bool useGPUCompute = false;          // Default: CPU particles
    
    // Debug
    bool enableProfiling = false;
    bool enableValidation = false;
    bool showDebugOverlay = false;
    
    // Blend factors (0.0-1.0)
    float graphicsModernization = 0.0f;  // 0=classic, 1=modern
    float audioModernization = 0.0f;
};

extern FeatureFlags g_features;
```

---

## Coding Standards

### C++ Style

```cpp
// Use C++20 features
// - Concepts for constraints
// - Ranges for algorithms
// - Coroutines for async (optional)
// - std::span for array views
// - Three-way comparison

// Naming conventions:
class MyClass {};           // PascalCase for types
void myFunction() {}        // camelCase for functions
int myVariable = 0;         // camelCase for variables
const int MY_CONSTANT = 42; // UPPER_SNAKE_CASE for constants

// File naming: snake_case (my_class.h, my_class.cpp)

// Namespaces:
namespace tyrian::graphics::vulkan {
    // Implementation
}
```

### Error Handling

```cpp
// Use exceptions for exceptional conditions
// Use expected<T, E> for expected errors
// Use assertions for logic errors (debug only)

#include <expected>

std::expected<Texture*, LoadError> loadTexture(const char* path) {
    if (!fileExists(path)) {
        return std::unexpected(LoadError::FileNotFound);
    }
    // ... load texture
    return texture;
}
```

### SIMD Guidelines

```cpp
// Always provide scalar fallback
// Detect CPU features at runtime
// Use compiler intrinsics, not inline assembly

void processAudio(float* samples, int count) {
    if (CPU_hasAVX512) {
        processAudio_AVX512(samples, count);
    } else if (CPU_hasAVX2) {
        processAudio_AVX2(samples, count);
    } else if (CPU_hasSSE2) {
        processAudio_SSE2(samples, count);
    } else {
        processAudio_Scalar(samples, count);
    }
}
```

### Threading Guidelines

```cpp
// Logic thread is single-threaded (determinism)
// Rendering thread owns GPU
// Audio thread owns audio device
// Worker threads for async tasks

// Data ownership model:
// - Logic thread writes game state
// - Render thread reads game state (copy, don't share)
// - Never share mutable state between threads
```

---

## Testing Requirements

### Every Feature Must Have:

1. **Unit Tests**: Isolated function testing
2. **Integration Tests**: Feature working with system
3. **Regression Tests**: Visual/audio/gameplay validation
4. **Performance Tests**: Benchmark against baseline

### Test Coverage Target: 80%

### Acceptance Criteria for Merge

- [ ] All tests pass
- [ ] No visual regressions detected
- [ ] No audio regressions detected
- [ ] Gameplay determinism preserved
- [ ] Performance meets budget
- [ ] Code coverage ≥80%
- [ ] Documentation updated
- [ ] Feature flag defaults to OFF

---

## Build Instructions

### Prerequisites

**Required Software:**
1. Visual Studio 2022 (17.8 or later)
   - Workload: "Desktop development with C++"
   - Component: "C++ CMake tools for Windows"
   - Component: "Windows 10 SDK (10.0.22621.0)"
2. Vulkan SDK 1.3.268.0 or later
3. Python 3.10+ (64-bit)
4. Git for Windows

### Quick Start

```powershell
# Clone repository
git clone https://github.com/KScl/opentyrian2000 C:\Dev\opentyrian-modern
cd C:\Dev\opentyrian-modern

# Install vcpkg dependencies
vcpkg install --triplet x64-windows

# Configure CMake
cmake -B build -G "Visual Studio 17 2022" -A x64

# Build
cmake --build build --config Release

# Run tests
ctest --test-dir build -C Release
```

---

## Design Philosophy

- Preserve what makes Tyrian great
- Modernize what hardware allows
- Never break backward compatibility
- Make all features optional
- Test everything exhaustively

---

## Next Steps

See **TODO.md** for detailed task breakdown and implementation order.
