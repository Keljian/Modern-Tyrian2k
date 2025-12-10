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
    // Build feature map if needed (thread-safe lazy initialization)
    std::call_once(m_featureMapBuilt, [this]() {
        const_cast<FeatureFlags*>(this)->buildFeatureMap();
    });
    auto it = m_featureMap.find(std::string(featureName));
    return (it != m_featureMap.end()) ? *(it->second) : false;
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
