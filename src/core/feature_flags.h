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
    
    // Game logic features
    bool useAuthenticLogic = false;  // Use exact OpenTyrian logic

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
    mutable std::once_flag m_featureMapBuilt;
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
