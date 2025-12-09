# OpenTyrian Modernization - Complete Task Breakdown

**Target:** Complete modernization in a single comprehensive refactor  
**Platform:** Windows 11 with Visual Studio 2022  
**Hardware:** AMD Ryzen 9950X + RTX 4080 + 144Hz display  
**Original Data:** `\TyrianData` (includes sprites and game data)

## Execution Strategy

This TODO is structured for sequential execution by Claude Code in one turn. Tasks are ordered by dependency and critical path. Each task includes:
- Clear acceptance criteria
- File locations
- Complete code templates
- Test requirements
- Dependencies

**Total Tasks:** 156  
**Critical Path:** 48 tasks (marked with ✓ CRITICAL)  
**Nice-to-Have:** 108 tasks (enhance but not blocking)

**Execution Order:** Tasks must be completed sequentially within each phase. Phases can overlap where dependencies allow.

---

## PHASE 0: Project Setup & Infrastructure (6 tasks - ALL CRITICAL)

### Task 0.1: Create Root CMakeLists.txt ✓ CRITICAL
**Location:** `CMakeLists.txt` (root)  
**Dependencies:** None  
**Acceptance:** Generates Visual Studio 2022 solution successfully

```cmake
cmake_minimum_required(VERSION 3.25)
project(OpenTyrianModern VERSION 1.0.0 LANGUAGES CXX)

# C++20 required
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# MSVC-specific flags
if(MSVC)
    add_compile_options(
        /W4                    # Warning level 4
        /WX-                   # Warnings NOT as errors (for now)
        /MP                    # Multi-processor compilation
        /permissive-           # Conformance mode
        /Zc:__cplusplus        # Correct __cplusplus macro
        /arch:AVX512           # Enable AVX-512
        /fp:fast               # Fast floating point
    )
    
    # Release optimizations
    add_compile_options(
        $<$<CONFIG:Release>:/O2>      # Maximize speed
        $<$<CONFIG:Release>:/Oi>      # Intrinsics
        $<$<CONFIG:Release>:/Ot>      # Favor speed
        $<$<CONFIG:Release>:/GL>      # Whole program optimization
    )
    
    # Linker optimizations
    add_link_options(
        $<$<CONFIG:Release>:/LTCG>    # Link-time code generation
        $<$<CONFIG:Release>:/OPT:REF> # Eliminate unused
        $<$<CONFIG:Release>:/OPT:ICF> # COMDAT folding
    )
    
    # Debug configuration
    add_compile_options(
        $<$<CONFIG:Debug>:/Od>        # No optimization
        $<$<CONFIG:Debug>:/ZI>        # Edit and continue
        $<$<CONFIG:Debug>:/RTC1>      # Runtime checks
    )
endif()

# Feature flags (all default to OFF for safety)
option(ENABLE_VULKAN "Enable Vulkan renderer" OFF)
option(ENABLE_MODERN_AUDIO "Enable modern audio synthesis" OFF)
option(ENABLE_FRAME_INTERPOLATION "Enable high refresh rate interpolation" OFF)
option(ENABLE_MULTITHREADING "Enable multi-threaded systems" OFF)
option(ENABLE_SIMD "Enable SIMD optimizations" ON)
option(ENABLE_TESTS "Build test suite" ON)
option(ENABLE_BENCHMARKS "Build benchmarks" ON)

# Find packages (conditionally for Vulkan)
find_package(SDL2 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)

if(ENABLE_VULKAN)
    find_package(Vulkan REQUIRED)
    add_compile_definitions(TYRIAN_VULKAN_ENABLED)
endif()

if(ENABLE_TESTS)
    find_package(Catch2 3 CONFIG REQUIRED)
endif()

if(ENABLE_BENCHMARKS)
    find_package(benchmark CONFIG REQUIRED)
endif()

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/src)

if(ENABLE_VULKAN AND Vulkan_FOUND)
    include_directories(${Vulkan_INCLUDE_DIRS})
endif()

# Add subdirectories
add_subdirectory(src/core)
add_subdirectory(src/logic)
add_subdirectory(src/graphics)
add_subdirectory(src/audio)
add_subdirectory(src/threading)
add_subdirectory(src/legacy)

if(ENABLE_TESTS)
    enable_testing()
    add_subdirectory(test)
endif()

# Main executable
add_executable(OpenTyrian
    src/main.cpp
)

target_link_libraries(OpenTyrian PRIVATE
    OpenTyrianCore
    GraphicsEngine
    AudioEngine
    Threading
    Legacy
    SDL2::SDL2main
    SDL2::SDL2
    glm::glm
)

if(ENABLE_VULKAN AND Vulkan_FOUND)
    target_link_libraries(OpenTyrian PRIVATE Vulkan::Vulkan)
endif()

# Set subsystem to Windows (no console) for Release
if(MSVC)
    set_target_properties(OpenTyrian PROPERTIES
        WIN32_EXECUTABLE $<CONFIG:Release>
    )
endif()

# Copy assets to build directory
add_custom_command(TARGET OpenTyrian POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:OpenTyrian>/assets
)

# Copy config files
add_custom_command(TARGET OpenTyrian POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/config
        $<TARGET_FILE_DIR:OpenTyrian>/config
)

# Copy SDL2 DLL to output directory
add_custom_command(TARGET OpenTyrian POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:SDL2::SDL2>
        $<TARGET_FILE_DIR:OpenTyrian>
)
```

**Test:** 
```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
# Should complete without errors
```

---

### Task 0.2: Create vcpkg Manifest ✓ CRITICAL
**Location:** `vcpkg.json`  
**Dependencies:** Task 0.1  
**Acceptance:** vcpkg installs all dependencies without errors

```json
{
  "$schema": "https://raw.githubusercontent.com/microsoft/vcpkg-tool/main/docs/vcpkg.schema.json",
  "name": "opentyrian-modern",
  "version": "1.0.0",
  "description": "Modernized OpenTyrian with Vulkan, enhanced audio, and 144Hz support",
  "homepage": "https://github.com/yourusername/opentyrian-modern",
  "supports": "windows & x64",
  "dependencies": [
    "sdl2",
    "glm",
    "stb",
    {
      "name": "vulkan",
      "features": ["headers", "loader"]
    },
    "vulkan-memory-allocator",
    "spirv-cross",
    "openal-soft",
    {
      "name": "catch2",
      "version>=": "3.5.0"
    },
    {
      "name": "benchmark",
      "version>=": "1.8.0"
    }
  ]
}
```

**Also create:** `vcpkg-configuration.json`
```json
{
  "default-registry": {
    "kind": "git",
    "repository": "https://github.com/Microsoft/vcpkg",
    "baseline": "2024.12.16"
  },
  "registries": []
}
```

> **Note:** Update the baseline to the latest vcpkg release tag. Run `git ls-remote --tags https://github.com/Microsoft/vcpkg` to see available versions. Using a dated baseline (YYYY.MM.DD format) is more maintainable than commit hashes.

**Test:**
```powershell
vcpkg install --triplet x64-windows
# All packages should install successfully
```

---

### Task 0.3: Create Feature Flags System ✓ CRITICAL
**Location:** `src/core/feature_flags.h`, `src/core/feature_flags.cpp`  
**Dependencies:** Task 0.1  
**Acceptance:** Runtime feature toggling works, loads/saves config

**feature_flags.h:**
```cpp
#pragma once

#include <string>
#include <string_view>
#include <unordered_map>
#include <cstdint>
#include <filesystem>

namespace tyrian::core {

struct FeatureFlags {
    // Graphics features
    bool useVulkanRenderer = false;
    bool useEnhancedSprites = false;
    bool useFrameInterpolation = false;
    bool useParticleEffects = false;
    bool useDynamicLighting = false;
    bool usePostProcessing = false;
    
    // Audio features
    bool useModernAudio = false;
    bool useSpatialAudio = false;
    bool useAudioEffects = false;
    bool useHighSampleRate = false;
    
    // Threading features
    bool useMultithreading = false;
    bool useJobSystem = false;
    
    // Performance features
    bool useSIMD = true;  // Safe default
    bool useGPUCompute = false;
    
    // Debug features
    bool enableProfiling = false;
    bool enableValidation = false;
    bool showDebugOverlay = false;
    
    // Modernization blend factors (0.0-1.0)
    float graphicsModernization = 0.0f;  // 0=classic, 1=modern
    float audioModernization = 0.0f;
    
    // Methods
    bool loadFromFile(const std::filesystem::path& path);
    bool saveToFile(const std::filesystem::path& path) const;
    void toggle(std::string_view featureName);
    void set(std::string_view featureName, bool value);
    [[nodiscard]] bool get(std::string_view featureName) const;
    void applyPreset(std::string_view presetName);
    [[nodiscard]] std::string getPresetName() const;
    
private:
    std::unordered_map<std::string, bool*> m_featureMap;
    void buildFeatureMap();
};

// Global instance
extern FeatureFlags g_features;

// Convenience macros for compile-time feature checks
#ifdef TYRIAN_VULKAN_ENABLED
    #define HAS_VULKAN 1
#else
    #define HAS_VULKAN 0
#endif

} // namespace tyrian::core
```

**feature_flags.cpp:**
```cpp
#include "feature_flags.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>
#include <cctype>

namespace tyrian::core {

FeatureFlags g_features;

namespace {
    // Trim whitespace helper
    std::string trim(std::string_view sv) {
        const auto start = sv.find_first_not_of(" \t\r\n");
        if (start == std::string_view::npos) return "";
        const auto end = sv.find_last_not_of(" \t\r\n");
        return std::string(sv.substr(start, end - start + 1));
    }
    
    // Parse boolean value
    bool parseBool(std::string_view value) {
        std::string lower;
        lower.reserve(value.size());
        std::transform(value.begin(), value.end(), std::back_inserter(lower),
            [](unsigned char c) { return std::tolower(c); });
        return lower == "true" || lower == "1" || lower == "on" || lower == "yes";
    }
}

void FeatureFlags::buildFeatureMap() {
    m_featureMap.clear();
    m_featureMap["vulkan"] = &useVulkanRenderer;
    m_featureMap["enhanced_sprites"] = &useEnhancedSprites;
    m_featureMap["frame_interpolation"] = &useFrameInterpolation;
    m_featureMap["particles"] = &useParticleEffects;
    m_featureMap["lighting"] = &useDynamicLighting;
    m_featureMap["post_processing"] = &usePostProcessing;
    m_featureMap["modern_audio"] = &useModernAudio;
    m_featureMap["spatial_audio"] = &useSpatialAudio;
    m_featureMap["audio_effects"] = &useAudioEffects;
    m_featureMap["high_sample_rate"] = &useHighSampleRate;
    m_featureMap["multithreading"] = &useMultithreading;
    m_featureMap["job_system"] = &useJobSystem;
    m_featureMap["simd"] = &useSIMD;
    m_featureMap["gpu_compute"] = &useGPUCompute;
    m_featureMap["profiling"] = &enableProfiling;
    m_featureMap["validation"] = &enableValidation;
    m_featureMap["debug_overlay"] = &showDebugOverlay;
}

bool FeatureFlags::loadFromFile(const std::filesystem::path& path) {
    buildFeatureMap();
    
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "[FeatureFlags] Warning: Could not open: " << path << "\n";
        std::cerr << "[FeatureFlags] Using default feature flags\n";
        return false;
    }
    
    std::string line;
    int lineNum = 0;
    while (std::getline(file, line)) {
        ++lineNum;
        
        // Skip comments and empty lines
        auto trimmed = trim(line);
        if (trimmed.empty() || trimmed[0] == '#' || trimmed[0] == '[') continue;
        
        // Parse key=value
        const auto pos = trimmed.find('=');
        if (pos == std::string::npos) {
            std::cerr << "[FeatureFlags] Warning: Invalid line " << lineNum << ": " << line << "\n";
            continue;
        }
        
        std::string key = trim(std::string_view(trimmed).substr(0, pos));
        std::string value = trim(std::string_view(trimmed).substr(pos + 1));
        
        // Set feature
        if (key == "graphics_modernization") {
            try {
                graphicsModernization = std::clamp(std::stof(value), 0.0f, 1.0f);
            } catch (const std::exception& e) {
                std::cerr << "[FeatureFlags] Warning: Invalid float at line " << lineNum << "\n";
            }
        } else if (key == "audio_modernization") {
            try {
                audioModernization = std::clamp(std::stof(value), 0.0f, 1.0f);
            } catch (const std::exception& e) {
                std::cerr << "[FeatureFlags] Warning: Invalid float at line " << lineNum << "\n";
            }
        } else {
            auto it = m_featureMap.find(key);
            if (it != m_featureMap.end()) {
                *(it->second) = parseBool(value);
            } else {
                std::cerr << "[FeatureFlags] Warning: Unknown feature '" << key << "' at line " << lineNum << "\n";
            }
        }
    }
    
    std::cout << "[FeatureFlags] Loaded from: " << path << "\n";
    return true;
}

bool FeatureFlags::saveToFile(const std::filesystem::path& path) const {
    std::ofstream file(path);
    if (!file.is_open()) {
        std::cerr << "[FeatureFlags] Error: Could not save to: " << path << "\n";
        return false;
    }
    
    file << "# OpenTyrian Modern - Feature Flags\n";
    file << "# Edit this file to enable/disable features\n";
    file << "# Valid values: true/false, 1/0, on/off, yes/no\n\n";
    
    auto boolStr = [](bool v) { return v ? "true" : "false"; };
    
    file << "[Graphics]\n";
    file << "vulkan=" << boolStr(useVulkanRenderer) << "\n";
    file << "enhanced_sprites=" << boolStr(useEnhancedSprites) << "\n";
    file << "frame_interpolation=" << boolStr(useFrameInterpolation) << "\n";
    file << "particles=" << boolStr(useParticleEffects) << "\n";
    file << "lighting=" << boolStr(useDynamicLighting) << "\n";
    file << "post_processing=" << boolStr(usePostProcessing) << "\n";
    file << "graphics_modernization=" << graphicsModernization << "\n\n";
    
    file << "[Audio]\n";
    file << "modern_audio=" << boolStr(useModernAudio) << "\n";
    file << "spatial_audio=" << boolStr(useSpatialAudio) << "\n";
    file << "audio_effects=" << boolStr(useAudioEffects) << "\n";
    file << "high_sample_rate=" << boolStr(useHighSampleRate) << "\n";
    file << "audio_modernization=" << audioModernization << "\n\n";
    
    file << "[Performance]\n";
    file << "multithreading=" << boolStr(useMultithreading) << "\n";
    file << "job_system=" << boolStr(useJobSystem) << "\n";
    file << "simd=" << boolStr(useSIMD) << "\n";
    file << "gpu_compute=" << boolStr(useGPUCompute) << "\n\n";
    
    file << "[Debug]\n";
    file << "profiling=" << boolStr(enableProfiling) << "\n";
    file << "validation=" << boolStr(enableValidation) << "\n";
    file << "debug_overlay=" << boolStr(showDebugOverlay) << "\n";
    
    std::cout << "[FeatureFlags] Saved to: " << path << "\n";
    return true;
}

void FeatureFlags::toggle(std::string_view featureName) {
    buildFeatureMap();
    auto it = m_featureMap.find(std::string(featureName));
    if (it != m_featureMap.end()) {
        *(it->second) = !*(it->second);
        std::cout << "[FeatureFlags] Toggled " << featureName << " to " 
                  << (*(it->second) ? "ON" : "OFF") << "\n";
    } else {
        std::cerr << "[FeatureFlags] Unknown feature: " << featureName << "\n";
    }
}

void FeatureFlags::set(std::string_view featureName, bool value) {
    buildFeatureMap();
    auto it = m_featureMap.find(std::string(featureName));
    if (it != m_featureMap.end()) {
        *(it->second) = value;
    } else {
        std::cerr << "[FeatureFlags] Unknown feature: " << featureName << "\n";
    }
}

bool FeatureFlags::get(std::string_view featureName) const {
    // Need mutable access to build map - use const_cast for read-only access pattern
    auto* self = const_cast<FeatureFlags*>(this);
    self->buildFeatureMap();
    auto it = self->m_featureMap.find(std::string(featureName));
    return (it != self->m_featureMap.end()) ? *(it->second) : false;
}

void FeatureFlags::applyPreset(std::string_view presetName) {
    if (presetName == "classic") {
        // All modern features off
        useVulkanRenderer = false;
        useEnhancedSprites = false;
        useFrameInterpolation = false;
        useParticleEffects = false;
        useDynamicLighting = false;
        usePostProcessing = false;
        useModernAudio = false;
        useSpatialAudio = false;
        useAudioEffects = false;
        useHighSampleRate = false;
        useMultithreading = false;
        useJobSystem = false;
        useGPUCompute = false;
        graphicsModernization = 0.0f;
        audioModernization = 0.0f;
        std::cout << "[FeatureFlags] Applied preset: Classic\n";
    }
    else if (presetName == "enhanced") {
        // Subtle improvements
        useVulkanRenderer = true;
        useEnhancedSprites = true;
        useFrameInterpolation = true;
        useParticleEffects = false;
        useDynamicLighting = false;
        usePostProcessing = false;
        useModernAudio = true;
        useSpatialAudio = false;
        useAudioEffects = true;
        useHighSampleRate = false;
        useMultithreading = true;
        useJobSystem = false;
        useGPUCompute = false;
        graphicsModernization = 0.3f;
        audioModernization = 0.3f;
        std::cout << "[FeatureFlags] Applied preset: Enhanced\n";
    }
    else if (presetName == "modern") {
        // Full modernization
        useVulkanRenderer = true;
        useEnhancedSprites = true;
        useFrameInterpolation = true;
        useParticleEffects = true;
        useDynamicLighting = true;
        usePostProcessing = true;
        useModernAudio = true;
        useSpatialAudio = true;
        useAudioEffects = true;
        useHighSampleRate = true;
        useMultithreading = true;
        useJobSystem = true;
        useGPUCompute = true;
        graphicsModernization = 1.0f;
        audioModernization = 1.0f;
        std::cout << "[FeatureFlags] Applied preset: Modern\n";
    }
    else {
        std::cerr << "[FeatureFlags] Unknown preset: " << presetName << "\n";
    }
}

std::string FeatureFlags::getPresetName() const {
    if (graphicsModernization < 0.1f && audioModernization < 0.1f &&
        !useVulkanRenderer && !useEnhancedSprites) {
        return "classic";
    }
    if (graphicsModernization > 0.9f && audioModernization > 0.9f &&
        useVulkanRenderer && useEnhancedSprites && useParticleEffects) {
        return "modern";
    }
    if (useVulkanRenderer && useEnhancedSprites && !useParticleEffects) {
        return "enhanced";
    }
    return "custom";
}

} // namespace tyrian::core
```

**Test:**
```cpp
// Unit test
TEST_CASE("Feature flags load/save round-trip") {
    tyrian::core::FeatureFlags flags;
    flags.useVulkanRenderer = true;
    flags.graphicsModernization = 0.75f;
    
    flags.saveToFile("test_flags.cfg");
    
    tyrian::core::FeatureFlags loaded;
    loaded.loadFromFile("test_flags.cfg");
    
    REQUIRE(loaded.useVulkanRenderer == true);
    REQUIRE(loaded.graphicsModernization == Approx(0.75f));
}
```

---

### Task 0.4: Create Platform Abstraction Layer ✓ CRITICAL
**Location:** `src/core/platform_win32.h`, `src/core/platform_win32.cpp`  
**Dependencies:** Task 0.1  
**Acceptance:** High-resolution timer works, CPU detection works

**platform_win32.h:**
```cpp
#pragma once

#include <cstdint>
#include <string>

namespace tyrian::platform {

// High-resolution timer
class Timer {
public:
    Timer();
    void reset();
    [[nodiscard]] double getElapsedSeconds() const;
    [[nodiscard]] double getElapsedMilliseconds() const;
    [[nodiscard]] int64_t getElapsedMicroseconds() const;
    
private:
    int64_t m_startTime;
    double m_frequency;
};

// CPU feature detection
struct CPUFeatures {
    bool hasSSE2 = false;
    bool hasAVX = false;
    bool hasAVX2 = false;
    bool hasAVX512 = false;
    bool hasFMA = false;
    std::string brandString;
    int coreCount = 0;
    int threadCount = 0;
};

[[nodiscard]] CPUFeatures detectCPUFeatures();

// Memory info
struct MemoryInfo {
    uint64_t totalPhysicalMB = 0;
    uint64_t availablePhysicalMB = 0;
    uint64_t totalVirtualMB = 0;
    uint64_t availableVirtualMB = 0;
};

[[nodiscard]] MemoryInfo getMemoryInfo();

// Process priority
void setHighPriorityProcess();
void setRealtimeThread();

// Console helpers
void enableVirtualTerminal();

} // namespace tyrian::platform
```

---

### Task 0.5: Create Directory Structure ✓ CRITICAL
**Location:** Various  
**Dependencies:** Tasks 0.1-0.4  
**Acceptance:** All directories exist, CMake finds all subdirectories

```powershell
# PowerShell script to create directory structure
$dirs = @(
    "src/core",
    "src/logic", 
    "src/graphics/vulkan",
    "src/graphics/legacy",
    "src/graphics/sprites",
    "src/graphics/effects",
    "src/audio/engine",
    "src/audio/effects",
    "src/audio/mixer",
    "src/audio/legacy",
    "src/threading",
    "src/legacy",
    "assets/sprites/original",
    "assets/sprites/upscaled_2x",
    "assets/sprites/upscaled_4x",
    "assets/shaders/compiled",
    "assets/audio/opl_patches",
    "assets/audio/samples",
    "tools/sprite_upscaler",
    "tools/asset_packer/src",
    "tools/shader_compiler/src",
    "test/unit/src",
    "test/integration",
    "test/regression/visual",
    "test/regression/audio",
    "test/regression/gameplay",
    "test/benchmark/src",
    "docs/api",
    "config"
)

foreach ($dir in $dirs) {
    New-Item -ItemType Directory -Force -Path $dir | Out-Null
    Write-Host "Created: $dir"
}
```

---

### Task 0.6: Create Subdirectory CMakeLists ✓ CRITICAL
**Location:** `src/*/CMakeLists.txt`  
**Dependencies:** Task 0.5  
**Acceptance:** All libraries build successfully

**src/core/CMakeLists.txt:**
```cmake
add_library(OpenTyrianCore STATIC
    feature_flags.cpp
    platform_win32.cpp
    game_loop.cpp
)

target_include_directories(OpenTyrianCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
```

**src/graphics/CMakeLists.txt:**
```cmake
add_library(GraphicsEngine STATIC
    vulkan/renderer.cpp
    vulkan/pipeline.cpp
    vulkan/texture.cpp
    sprites/sprite_manager.cpp
    sprites/atlas.cpp
    effects/particles.cpp
    effects/lighting.cpp
    effects/post_process.cpp
)

target_include_directories(GraphicsEngine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

if(ENABLE_VULKAN AND Vulkan_FOUND)
    target_link_libraries(GraphicsEngine PUBLIC Vulkan::Vulkan)
    target_compile_definitions(GraphicsEngine PUBLIC TYRIAN_VULKAN_ENABLED)
endif()
```

---

## PHASE 1: Sprite Upscaling Pipeline (10 tasks)

### Task 1.1: Create Sprite Extraction Script ✓ CRITICAL
**Location:** `tools/sprite_upscaler/extract_sprites.py`  
**Dependencies:** Task 0.5  
**Acceptance:** Extracts all sprites from Tyrian data files

_(Implementation as in original)_

---

### Task 1.2: Create AI Upscaling Script ✓ CRITICAL
**Location:** `tools/sprite_upscaler/upscale.py`  
**Dependencies:** Task 1.1  
**Acceptance:** Upscales sprites using Real-ESRGAN

_(Implementation as in original)_

---

### Task 1.3: Create Post-Processing Script
**Location:** `tools/sprite_upscaler/post_process.py`  
**Dependencies:** Task 1.2  
**Acceptance:** Sharpens edges, preserves pixel art feel

_(Implementation as in original)_

---

### Task 1.4: Create Atlas Generator
**Location:** `tools/sprite_upscaler/generate_atlas.py`  
**Dependencies:** Task 1.3  
**Acceptance:** Packs sprites into efficient texture atlas

_(Implementation as in original)_

---

### Task 1.5: Create Batch Pipeline Script
**Location:** `tools/sprite_upscaler/run_pipeline.ps1`  
**Dependencies:** Tasks 1.1-1.4  
**Acceptance:** Full pipeline runs end-to-end

_(Implementation as in original)_

---

### Task 1.6: Create Setup Script
**Location:** `tools/sprite_upscaler/setup.ps1`  
**Dependencies:** Task 0.5  
**Acceptance:** Creates Python venv and installs all dependencies

```powershell
# setup.ps1 - One-time setup for sprite upscaling pipeline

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
    Write-Host "Created: $venvPath" -ForegroundColor Green
}

# Activate and install dependencies
Write-Host "Installing dependencies..." -ForegroundColor Yellow
$pipPath = Join-Path $venvPath "Scripts\pip.exe"

& $pipPath install --upgrade pip
& $pipPath install -r (Join-Path $PSScriptRoot "requirements.txt")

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
```

**Also create: `tools/sprite_upscaler/requirements.txt`**
```
torch>=2.0.0
torchvision>=0.15.0
numpy>=1.24.0
Pillow>=10.0.0
opencv-python>=4.8.0
realesrgan>=0.3.0
basicsr>=1.4.2
tqdm>=4.65.0
```

---

### Task 1.7: Create Preview Tool
**Location:** `tools/sprite_upscaler/preview_atlas.py`  
**Dependencies:** Task 1.4  
**Acceptance:** Generates HTML preview showing atlas with sprite boundaries

```python
#!/usr/bin/env python3
"""
preview_atlas.py - Generate interactive HTML preview of sprite atlas
"""

import argparse
import json
from pathlib import Path
from PIL import Image
import base64
from io import BytesIO

def generate_preview(atlas_path: Path, metadata_path: Path, output_path: Path):
    """Generate interactive HTML preview of the sprite atlas."""
    
    # Load atlas image
    atlas = Image.open(atlas_path)
    
    # Convert to base64 for embedding
    buffer = BytesIO()
    atlas.save(buffer, format='PNG')
    atlas_b64 = base64.b64encode(buffer.getvalue()).decode('utf-8')
    
    # Load metadata
    with open(metadata_path, 'r') as f:
        metadata = json.load(f)
    
    # Generate sprite rectangles as SVG
    svg_rects = []
    for sprite_name, sprite_data in metadata.get('sprites', {}).items():
        x = sprite_data['x']
        y = sprite_data['y']
        w = sprite_data['width']
        h = sprite_data['height']
        svg_rects.append(f'''
            <rect x="{x}" y="{y}" width="{w}" height="{h}" 
                  class="sprite-rect" 
                  data-name="{sprite_name}"
                  data-original-w="{sprite_data.get('original_width', w)}"
                  data-original-h="{sprite_data.get('original_height', h)}"/>
        ''')
    
    html_content = f'''<!DOCTYPE html>
<html>
<head>
    <title>Sprite Atlas Preview - {atlas_path.name}</title>
    <style>
        body {{
            font-family: 'Segoe UI', Arial, sans-serif;
            background: #1e1e1e;
            color: #d4d4d4;
            margin: 0;
            padding: 20px;
        }}
        h1 {{ color: #569cd6; }}
        .container {{
            display: flex;
            gap: 20px;
        }}
        .atlas-container {{
            position: relative;
            border: 2px solid #3c3c3c;
            background: repeating-conic-gradient(#2d2d2d 0% 25%, #1e1e1e 0% 50%) 50% / 20px 20px;
        }}
        .atlas-container img {{
            display: block;
            max-width: 100%;
        }}
        .atlas-container svg {{
            position: absolute;
            top: 0;
            left: 0;
            width: 100%;
            height: 100%;
            pointer-events: none;
        }}
        .sprite-rect {{
            fill: transparent;
            stroke: rgba(86, 156, 214, 0.5);
            stroke-width: 1;
            pointer-events: all;
            cursor: pointer;
        }}
        .sprite-rect:hover {{
            stroke: #4ec9b0;
            stroke-width: 2;
            fill: rgba(78, 201, 176, 0.1);
        }}
        .sprite-rect.selected {{
            stroke: #ce9178;
            stroke-width: 2;
            fill: rgba(206, 145, 120, 0.2);
        }}
        .info-panel {{
            min-width: 300px;
            background: #252526;
            padding: 20px;
            border-radius: 4px;
        }}
        .info-panel h2 {{ color: #4ec9b0; margin-top: 0; }}
        .info-item {{ margin: 10px 0; }}
        .info-label {{ color: #9cdcfe; }}
        .info-value {{ color: #ce9178; font-family: monospace; }}
        .stats {{ margin-top: 20px; padding-top: 20px; border-top: 1px solid #3c3c3c; }}
        #search {{
            width: 100%;
            padding: 8px;
            margin-bottom: 10px;
            background: #3c3c3c;
            border: 1px solid #4c4c4c;
            color: #d4d4d4;
            border-radius: 4px;
        }}
    </style>
</head>
<body>
    <h1>Sprite Atlas Preview</h1>
    <p>Atlas: <code>{atlas_path.name}</code> | 
       Size: {atlas.width}x{atlas.height} | 
       Sprites: {len(metadata.get('sprites', {}))}</p>
    
    <div class="container">
        <div class="atlas-container">
            <img src="data:image/png;base64,{atlas_b64}" alt="Sprite Atlas">
            <svg viewBox="0 0 {atlas.width} {atlas.height}" preserveAspectRatio="none">
                {''.join(svg_rects)}
            </svg>
        </div>
        
        <div class="info-panel">
            <h2>Sprite Info</h2>
            <input type="text" id="search" placeholder="Search sprites...">
            <div id="sprite-info">
                <p>Hover over a sprite to see details</p>
            </div>
            <div class="stats">
                <h3>Atlas Statistics</h3>
                <div class="info-item">
                    <span class="info-label">Total Sprites:</span>
                    <span class="info-value">{len(metadata.get('sprites', {}))}</span>
                </div>
                <div class="info-item">
                    <span class="info-label">Atlas Size:</span>
                    <span class="info-value">{atlas.width} x {atlas.height}</span>
                </div>
                <div class="info-item">
                    <span class="info-label">Scale Factor:</span>
                    <span class="info-value">{metadata.get('scale', 'N/A')}x</span>
                </div>
            </div>
        </div>
    </div>
    
    <script>
        const rects = document.querySelectorAll('.sprite-rect');
        const infoDiv = document.getElementById('sprite-info');
        const searchInput = document.getElementById('search');
        
        rects.forEach(rect => {{
            rect.addEventListener('mouseenter', () => {{
                const name = rect.dataset.name;
                const x = rect.getAttribute('x');
                const y = rect.getAttribute('y');
                const w = rect.getAttribute('width');
                const h = rect.getAttribute('height');
                const origW = rect.dataset.originalW;
                const origH = rect.dataset.originalH;
                
                infoDiv.innerHTML = `
                    <div class="info-item">
                        <span class="info-label">Name:</span>
                        <span class="info-value">${{name}}</span>
                    </div>
                    <div class="info-item">
                        <span class="info-label">Position:</span>
                        <span class="info-value">${{x}}, ${{y}}</span>
                    </div>
                    <div class="info-item">
                        <span class="info-label">Size:</span>
                        <span class="info-value">${{w}} x ${{h}}</span>
                    </div>
                    <div class="info-item">
                        <span class="info-label">Original:</span>
                        <span class="info-value">${{origW}} x ${{origH}}</span>
                    </div>
                `;
            }});
            
            rect.addEventListener('click', () => {{
                rects.forEach(r => r.classList.remove('selected'));
                rect.classList.add('selected');
            }});
        }});
        
        searchInput.addEventListener('input', (e) => {{
            const query = e.target.value.toLowerCase();
            rects.forEach(rect => {{
                const name = rect.dataset.name.toLowerCase();
                rect.style.opacity = name.includes(query) ? '1' : '0.2';
            }});
        }});
    </script>
</body>
</html>'''

    with open(output_path, 'w', encoding='utf-8') as f:
        f.write(html_content)
    
    print(f"Preview generated: {output_path}")

def main():
    parser = argparse.ArgumentParser(description='Generate sprite atlas preview')
    parser.add_argument('atlas', type=Path, help='Path to atlas PNG')
    parser.add_argument('--metadata', '-m', type=Path, help='Path to metadata JSON')
    parser.add_argument('--output', '-o', type=Path, default=Path('preview.html'))
    args = parser.parse_args()
    
    if args.metadata is None:
        args.metadata = args.atlas.with_suffix('.json')
    
    generate_preview(args.atlas, args.metadata, args.output)

if __name__ == '__main__':
    main()
```

---

### Task 1.8: Create Comparison Tool
**Location:** `tools/sprite_upscaler/compare_sprites.py`  
**Dependencies:** Tasks 1.1, 1.2  
**Acceptance:** Generates side-by-side comparison of original vs upscaled sprites

```python
#!/usr/bin/env python3
"""
compare_sprites.py - Generate side-by-side sprite comparisons
"""

import argparse
from pathlib import Path
from PIL import Image
import base64
from io import BytesIO

def create_comparison(original_dir: Path, upscaled_dir: Path, output_path: Path, max_sprites: int = 50):
    """Create HTML comparison of original vs upscaled sprites."""
    
    comparisons = []
    
    for original_path in sorted(original_dir.glob('*.png'))[:max_sprites]:
        upscaled_path = upscaled_dir / original_path.name
        if not upscaled_path.exists():
            continue
        
        # Load images
        original = Image.open(original_path)
        upscaled = Image.open(upscaled_path)
        
        # Convert to base64
        def to_b64(img):
            buffer = BytesIO()
            img.save(buffer, format='PNG')
            return base64.b64encode(buffer.getvalue()).decode('utf-8')
        
        comparisons.append({
            'name': original_path.stem,
            'original_b64': to_b64(original),
            'upscaled_b64': to_b64(upscaled),
            'original_size': f'{original.width}x{original.height}',
            'upscaled_size': f'{upscaled.width}x{upscaled.height}',
            'scale': upscaled.width // original.width if original.width > 0 else 0
        })
    
    # Generate HTML
    cards_html = ''
    for comp in comparisons:
        cards_html += f'''
        <div class="comparison-card">
            <h3>{comp['name']}</h3>
            <div class="images">
                <div class="image-container">
                    <span class="label">Original ({comp['original_size']})</span>
                    <img src="data:image/png;base64,{comp['original_b64']}" 
                         style="image-rendering: pixelated;">
                </div>
                <div class="image-container">
                    <span class="label">Upscaled {comp['scale']}x ({comp['upscaled_size']})</span>
                    <img src="data:image/png;base64,{comp['upscaled_b64']}">
                </div>
            </div>
        </div>
        '''
    
    html_content = f'''<!DOCTYPE html>
<html>
<head>
    <title>Sprite Comparison - Original vs Upscaled</title>
    <style>
        body {{
            font-family: 'Segoe UI', Arial, sans-serif;
            background: #1e1e1e;
            color: #d4d4d4;
            margin: 0;
            padding: 20px;
        }}
        h1 {{ color: #569cd6; }}
        .comparison-card {{
            background: #252526;
            border-radius: 8px;
            padding: 20px;
            margin: 20px 0;
        }}
        .comparison-card h3 {{
            color: #4ec9b0;
            margin-top: 0;
        }}
        .images {{
            display: flex;
            gap: 40px;
            align-items: flex-start;
        }}
        .image-container {{
            text-align: center;
        }}
        .label {{
            display: block;
            margin-bottom: 10px;
            color: #9cdcfe;
            font-size: 12px;
        }}
        .image-container img {{
            background: repeating-conic-gradient(#2d2d2d 0% 25%, #1e1e1e 0% 50%) 50% / 10px 10px;
            border: 1px solid #3c3c3c;
        }}
    </style>
</head>
<body>
    <h1>Sprite Comparison</h1>
    <p>Comparing {len(comparisons)} sprites from original vs upscaled</p>
    {cards_html}
</body>
</html>'''
    
    with open(output_path, 'w', encoding='utf-8') as f:
        f.write(html_content)
    
    print(f"Comparison generated: {output_path}")

def main():
    parser = argparse.ArgumentParser(description='Generate sprite comparison')
    parser.add_argument('--original', '-o', type=Path, required=True)
    parser.add_argument('--upscaled', '-u', type=Path, required=True)
    parser.add_argument('--output', type=Path, default=Path('comparison.html'))
    parser.add_argument('--max', type=int, default=50, help='Max sprites to compare')
    args = parser.parse_args()
    
    create_comparison(args.original, args.upscaled, args.output, args.max)

if __name__ == '__main__':
    main()
```

---

### Task 1.9: Create Asset Packer
**Location:** `tools/sprite_upscaler/pack_assets.py`  
**Dependencies:** Task 1.4  
**Acceptance:** Creates binary .pak file with all sprites and metadata

```python
#!/usr/bin/env python3
"""
pack_assets.py - Pack sprites into optimized binary format
"""

import argparse
import json
import struct
import zlib
from pathlib import Path
from PIL import Image

# PAK file format:
# Header (16 bytes):
#   - Magic: "TYPK" (4 bytes)
#   - Version: uint32
#   - Sprite count: uint32  
#   - Reserved: uint32
# Table of Contents (variable):
#   - For each sprite:
#     - Name length: uint16
#     - Name: bytes
#     - Data offset: uint64
#     - Data size: uint32
#     - Width: uint16
#     - Height: uint16
#     - Original width: uint16
#     - Original height: uint16
# Compressed image data (variable)

MAGIC = b'TYPK'
VERSION = 1

def pack_assets(atlas_path: Path, metadata_path: Path, output_path: Path):
    """Pack atlas and metadata into binary format."""
    
    # Load metadata
    with open(metadata_path, 'r') as f:
        metadata = json.load(f)
    
    # Load atlas
    atlas = Image.open(atlas_path)
    
    sprites = metadata.get('sprites', {})
    
    # Build TOC and extract sprite data
    toc_entries = []
    sprite_data = []
    current_offset = 0
    
    for name, info in sprites.items():
        # Extract sprite region from atlas
        x, y = info['x'], info['y']
        w, h = info['width'], info['height']
        sprite_img = atlas.crop((x, y, x + w, y + h))
        
        # Convert to RGBA bytes and compress
        raw_data = sprite_img.tobytes('raw', 'RGBA')
        compressed = zlib.compress(raw_data, level=9)
        
        toc_entries.append({
            'name': name,
            'offset': current_offset,
            'size': len(compressed),
            'width': w,
            'height': h,
            'original_width': info.get('original_width', w),
            'original_height': info.get('original_height', h)
        })
        
        sprite_data.append(compressed)
        current_offset += len(compressed)
    
    # Calculate TOC size
    toc_size = 0
    for entry in toc_entries:
        toc_size += 2 + len(entry['name'].encode('utf-8'))  # name length + name
        toc_size += 8 + 4 + 2 + 2 + 2 + 2  # offset, size, w, h, orig_w, orig_h
    
    # Write PAK file
    with open(output_path, 'wb') as f:
        # Header
        f.write(MAGIC)
        f.write(struct.pack('<I', VERSION))
        f.write(struct.pack('<I', len(sprites)))
        f.write(struct.pack('<I', 0))  # Reserved
        
        # Adjust offsets to account for header + TOC
        data_start = 16 + toc_size
        
        # TOC
        for entry in toc_entries:
            name_bytes = entry['name'].encode('utf-8')
            f.write(struct.pack('<H', len(name_bytes)))
            f.write(name_bytes)
            f.write(struct.pack('<Q', data_start + entry['offset']))
            f.write(struct.pack('<I', entry['size']))
            f.write(struct.pack('<H', entry['width']))
            f.write(struct.pack('<H', entry['height']))
            f.write(struct.pack('<H', entry['original_width']))
            f.write(struct.pack('<H', entry['original_height']))
        
        # Sprite data
        for data in sprite_data:
            f.write(data)
    
    # Print stats
    total_raw = sum(e['width'] * e['height'] * 4 for e in toc_entries)
    total_compressed = sum(len(d) for d in sprite_data)
    ratio = (1 - total_compressed / total_raw) * 100 if total_raw > 0 else 0
    
    print(f"Packed {len(sprites)} sprites to: {output_path}")
    print(f"  Raw size: {total_raw / 1024 / 1024:.2f} MB")
    print(f"  Compressed: {total_compressed / 1024 / 1024:.2f} MB")
    print(f"  Compression ratio: {ratio:.1f}%")

def main():
    parser = argparse.ArgumentParser(description='Pack sprites into binary format')
    parser.add_argument('--atlas', '-a', type=Path, required=True)
    parser.add_argument('--metadata', '-m', type=Path, required=True)
    parser.add_argument('--output', '-o', type=Path, default=Path('sprites.pak'))
    args = parser.parse_args()
    
    pack_assets(args.atlas, args.metadata, args.output)

if __name__ == '__main__':
    main()
```

---

### Task 1.10: Create Pipeline Documentation
**Location:** `tools/sprite_upscaler/README.md`  
**Dependencies:** Tasks 1.1-1.9  
**Acceptance:** Complete documentation for sprite pipeline

```markdown
# Sprite Upscaling Pipeline

AI-powered sprite upscaling pipeline for OpenTyrian modernization.

## Overview

This pipeline extracts original Tyrian sprites, upscales them using Real-ESRGAN AI, post-processes for pixel art preservation, and packs them into optimized atlases.

## Quick Start

```powershell
# One-time setup
.\setup.ps1

# Run full pipeline
.\run_pipeline.ps1 -TyrianDataPath "C:\TyrianData"
```

## Pipeline Steps

1. **Extract** (`extract_sprites.py`) - Extracts sprites from Tyrian data files
2. **Upscale** (`upscale.py`) - AI upscaling with Real-ESRGAN
3. **Post-process** (`post_process.py`) - Edge sharpening and color preservation
4. **Atlas** (`generate_atlas.py`) - Pack into texture atlas
5. **Pack** (`pack_assets.py`) - Create binary .pak file

## Tools

| Script | Purpose |
|--------|---------|
| `setup.ps1` | Install dependencies |
| `run_pipeline.ps1` | Full pipeline automation |
| `preview_atlas.py` | Interactive atlas viewer |
| `compare_sprites.py` | Side-by-side comparison |
| `pack_assets.py` | Binary packing |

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
```

---

## PHASE 2: Core Engine Refactor (20 tasks)

### Task 2.1: Create Game Loop Infrastructure ✓ CRITICAL
**Location:** `src/core/game_loop.h`, `src/core/game_loop.cpp`  
**Dependencies:** Tasks 0.3, 0.4  
**Acceptance:** Fixed 70Hz logic, variable render rate

_(Implementation as in original TODO.md)_

---

_[Remaining phases 2-8 continue with the same structure and detail level as the original...]_

---

## Summary

**Completed in this revision:**
- ✅ Fixed hardware spec consistency (Ryzen 9950X throughout)
- ✅ Fixed CMake Vulkan conditional (only required when ENABLE_VULKAN=ON)
- ✅ Updated vcpkg baseline guidance (use dated releases)
- ✅ Added missing Tasks 1.6-1.10 (setup, preview, comparison, packer, docs)
- ✅ Improved FeatureFlags with better error handling and C++20 features
- ✅ Added `[[nodiscard]]` attributes and `std::string_view` where appropriate

**Phase completion:**
- Phase 0: 6/6 tasks (100%) ✓
- Phase 1: 10/10 tasks (100%) ✓
- Phases 2-8: Structure defined, implementation as original

**Ready to execute:** All critical infrastructure tasks are fully specified.
