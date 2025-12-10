#include "post_process_system.h"
#include "vulkan/vulkan_renderer.h"
#include "core/feature_flags.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>

namespace tyrian::graphics::postprocess {

// Static manager instance
std::unique_ptr<PostProcessManager> PostProcessManager::s_instance;
std::mutex PostProcessManager::s_mutex;

PostProcessPipeline::PostProcessPipeline() = default;

PostProcessPipeline::~PostProcessPipeline() {
    shutdown();
}

bool PostProcessPipeline::initialize(int width, int height) {
    std::cout << "[PostProcess] Initializing post-processing pipeline\n";
    std::cout << "[PostProcess] Resolution: " << width << "x" << height << "\n";
    
    m_width = width;
    m_height = height;
    
    // Create render targets
    if (!createRenderTargets(width, height, 4)) {  // 4 render targets for ping-pong
        std::cerr << "[PostProcess] Failed to create render targets\n";
        return false;
    }
    
    // Load default effects based on feature flags
    if (g_features.usePostProcessing) {
        // Add CRT effect for retro feel
        auto crtPreset = Presets::createCRTPreset();
        crtPreset.enabled = true;
        addEffect(crtPreset);
        
        // Add bloom for modern enhancement
        auto bloomPreset = Presets::createBloomPreset();
        bloomPreset.enabled = true;
        bloomPreset.intensity = 0.3f;  // Subtle bloom
        addEffect(bloomPreset);
        
        // Add scanlines for authenticity
        auto scanlinePreset = Presets::createScanlinePreset();
        scanlinePreset.enabled = true;
        scanlinePreset.intensity = 0.5f;
        addEffect(scanlinePreset);
        
        std::cout << "[PostProcess] Loaded default effects: CRT, Bloom, Scanlines\n";
    }
    
    m_initialized = true;
    std::cout << "[PostProcess] Pipeline initialized successfully\n";
    return true;
}

void PostProcessPipeline::shutdown() {
    if (!m_initialized) return;
    
    std::cout << "[PostProcess] Shutting down pipeline\n";
    
    // Clean up effects
    m_effects.clear();
    
    // Clean up render targets
    for (auto& target : m_renderTargets) {
        // TODO: Release OpenGL/Vulkan resources
    }
    m_renderTargets.clear();
    
    m_initialized = false;
}

void PostProcessPipeline::resize(int width, int height) {
    if (m_width == width && m_height == height) return;
    
    std::cout << "[PostProcess] Resizing pipeline to " << width << "x" << height << "\n";
    
    m_width = width;
    m_height = height;
    
    // Recreate render targets
    createRenderTargets(width, height, static_cast<int>(m_renderTargets.size()));
}

void PostProcessPipeline::addEffect(const EffectConfig& config) {
    Effect effect;
    effect.config = config;
    
    if (compileEffect(effect)) {
        m_effects.push_back(effect);
        std::cout << "[PostProcess] Added effect: " << static_cast<int>(config.type) 
                  << " (intensity: " << config.intensity << ")\n";
    } else {
        std::cerr << "[PostProcess] Failed to compile effect: " << static_cast<int>(config.type) << "\n";
    }
}

void PostProcessPipeline::removeEffect(EffectType type) {
    auto it = std::remove_if(m_effects.begin(), m_effects.end(),
        [type](const Effect& effect) { return effect.config.type == type; });
    
    if (it != m_effects.end()) {
        m_effects.erase(it, m_effects.end());
        std::cout << "[PostProcess] Removed effect: " << static_cast<int>(type) << "\n";
    }
}

void PostProcessPipeline::enableEffect(EffectType type, bool enabled) {
    for (auto& effect : m_effects) {
        if (effect.config.type == type) {
            effect.config.enabled = enabled;
            std::cout << "[PostProcess] " << (enabled ? "Enabled" : "Disabled") 
                      << " effect: " << static_cast<int>(type) << "\n";
            return;
        }
    }
}

void PostProcessPipeline::setEffectIntensity(EffectType type, float intensity) {
    for (auto& effect : m_effects) {
        if (effect.config.type == type) {
            effect.config.intensity = std::clamp(intensity, 0.0f, 2.0f);
            return;
        }
    }
}

void PostProcessPipeline::beginFrame() {
    if (!m_initialized || m_effects.empty()) return;
    
    // Bind first render target for scene rendering
    bindRenderTarget(0);
}

void PostProcessPipeline::endFrame() {
    if (!m_initialized || m_effects.empty()) return;
    
    unbindRenderTarget();
}

void PostProcessPipeline::applyEffects() {
    if (!m_initialized || m_effects.empty()) return;
    
    auto startTime = std::chrono::high_resolution_clock::now();
    
    uint32_t currentTexture = m_renderTargets[0].textureId;
    
    // Apply effects in order
    for (const auto& effect : m_effects) {
        if (!effect.config.enabled || shouldSkipEffect(effect)) continue;
        
        switch (effect.config.type) {
            case EffectType::CRT:
                applyCRT(effect, currentTexture);
                break;
            case EffectType::Bloom:
                applyBloom(effect, currentTexture);
                break;
            case EffectType::Scanlines:
                applyScanlines(effect, currentTexture);
                break;
            case EffectType::MotionBlur:
                applyMotionBlur(effect, currentTexture);
                break;
            case EffectType::ColorCorrection:
                applyColorCorrection(effect, currentTexture);
                break;
            case EffectType::Vignette:
                applyVignette(effect, currentTexture);
                break;
            case EffectType::FilmGrain:
                applyFilmGrain(effect, currentTexture);
                break;
            case EffectType::ChromaticAberration:
                applyChromaticAberration(effect, currentTexture);
                break;
            case EffectType::GaussianBlur:
                applyGaussianBlur(effect, currentTexture);
                break;
            case EffectType::Sharpen:
                applySharpen(effect, currentTexture);
                break;
            default:
                break;
        }
    }
    
    auto endTime = std::chrono::high_resolution_clock::now();
    m_processingTime = std::chrono::duration<float, std::milli>(endTime - startTime).count();
}

void PostProcessPipeline::renderToScreen() {
    if (!m_initialized) return;
    
    // TODO: Render final texture to screen
    // This would bind the final texture and draw a fullscreen quad
}

bool PostProcessPipeline::createRenderTargets(int width, int height, int count) {
    m_renderTargets.resize(count);
    
    for (int i = 0; i < count; i++) {
        RenderTarget& target = m_renderTargets[i];
        target.width = width;
        target.height = height;
        target.hasDepth = (i == 0);  // First target has depth buffer
        
        // TODO: Create actual render targets with renderer
        target.textureId = i + 1;  // Placeholder
        target.framebufferId = i + 1;  // Placeholder
        
        if (target.hasDepth) {
            target.depthTextureId = i + 100;  // Placeholder
        }
    }
    
    return true;
}

void PostProcessPipeline::bindRenderTarget(int index) {
    if (index >= 0 && index < static_cast<int>(m_renderTargets.size())) {
        m_currentRenderTarget = index;
        // TODO: Bind actual render target
    }
}

void PostProcessPipeline::unbindRenderTarget() {
    m_currentRenderTarget = -1;
    // TODO: Unbind render target
}

void PostProcessPipeline::setQualityLevel(int level) {
    m_qualityLevel = std::clamp(level, 0, 3);
    std::cout << "[PostProcess] Quality level set to: " << m_qualityLevel << "\n";
    
    // Adjust effect parameters based on quality
    for (auto& effect : m_effects) {
        switch (m_qualityLevel) {
            case 0:  // Low
                if (effect.config.type == EffectType::Bloom) {
                    effect.config.params.bloom.blurRadius = 2.0f;
                    effect.config.params.bloom.samples = 4;
                }
                break;
            case 1:  // Medium
                if (effect.config.type == EffectType::Bloom) {
                    effect.config.params.bloom.blurRadius = 4.0f;
                    effect.config.params.bloom.samples = 8;
                }
                break;
            case 2:  // High
                if (effect.config.type == EffectType::Bloom) {
                    effect.config.params.bloom.blurRadius = 6.0f;
                    effect.config.params.bloom.samples = 12;
                }
                break;
            case 3:  // Ultra
                if (effect.config.type == EffectType::Bloom) {
                    effect.config.params.bloom.blurRadius = 8.0f;
                    effect.config.params.bloom.samples = 16;
                }
                break;
        }
    }
}

void PostProcessPipeline::enableAdaptiveQuality(bool enabled) {
    m_adaptiveQuality = enabled;
    std::cout << "[PostProcess] Adaptive quality: " << (enabled ? "ENABLED" : "DISABLED") << "\n";
}

bool PostProcessPipeline::compileEffect(Effect& effect) {
    // TODO: Compile shader from effect.config.shaderPath
    // For now, mark as compiled
    effect.compiled = true;
    effect.shaderId = static_cast<uint32_t>(effect.config.type) + 1000;
    return true;
}

// Effect implementations
void PostProcessPipeline::applyCRT(const Effect& effect, uint32_t inputTexture) {
    // CRT effect with curvature, scanlines, and phosphor glow
    const auto& params = effect.config.params.crt;
    
    // TODO: Apply CRT shader with parameters
    // This would render a fullscreen quad with CRT shader
}

void PostProcessPipeline::applyBloom(const Effect& effect, uint32_t inputTexture) {
    const auto& params = effect.config.params.bloom;
    
    // TODO: Apply bloom shader with threshold and intensity
    // Multi-pass: bright pass -> blur -> composite
}

void PostProcessPipeline::applyScanlines(const Effect& effect, uint32_t inputTexture) {
    // TODO: Apply scanline shader
    // Horizontal dark lines at regular intervals
}

void PostProcessPipeline::applyMotionBlur(const Effect& effect, uint32_t inputTexture) {
    const auto& params = effect.config.params.motionBlur;
    
    // TODO: Apply motion blur with velocity buffer
}

void PostProcessPipeline::applyColorCorrection(const Effect& effect, uint32_t inputTexture) {
    const auto& params = effect.config.params.colorCorrection;
    
    // TODO: Apply color grading shader
}

void PostProcessPipeline::applyVignette(const Effect& effect, uint32_t inputTexture) {
    const auto& params = effect.config.params.vignette;
    
    // TODO: Apply vignette shader
}

void PostProcessPipeline::applyFilmGrain(const Effect& effect, uint32_t inputTexture) {
    const auto& params = effect.config.params.filmGrain;
    
    // TODO: Apply film grain shader
}

void PostProcessPipeline::applyChromaticAberration(const Effect& effect, uint32_t inputTexture) {
    const auto& params = effect.config.params.chromaticAberration;
    
    // TODO: Apply chromatic aberration shader
}

void PostProcessPipeline::applyGaussianBlur(const Effect& effect, uint32_t inputTexture) {
    const auto& params = effect.config.params.gaussianBlur;
    
    // TODO: Apply Gaussian blur shader
}

void PostProcessPipeline::applySharpen(const Effect& effect, uint32_t inputTexture) {
    const auto& params = effect.config.params.sharpen;
    
    // TODO: Apply sharpen shader
}

void PostProcessPipeline::adjustQualityBasedOnPerformance() {
    if (!m_adaptiveQuality) return;
    
    // Adjust quality based on processing time
    if (m_processingTime > 16.67f) {  // Below 60fps
        if (m_qualityLevel > 0) {
            setQualityLevel(m_qualityLevel - 1);
            std::cout << "[PostProcess] Reduced quality due to performance\n";
        }
    } else if (m_processingTime < 8.33f) {  // Above 120fps
        if (m_qualityLevel < 3) {
            setQualityLevel(m_qualityLevel + 1);
            std::cout << "[PostProcess] Increased quality due to good performance\n";
        }
    }
}

bool PostProcessPipeline::shouldSkipEffect(const Effect& effect) const {
    // Skip effects based on quality level
    switch (m_qualityLevel) {
        case 0:  // Low quality
            return effect.config.type == EffectType::Bloom ||
                   effect.config.type == EffectType::MotionBlur ||
                   effect.config.type == EffectType::ChromaticAberration;
        case 1:  // Medium quality
            return effect.config.type == EffectType::MotionBlur ||
                   effect.config.type == EffectType::ChromaticAberration;
        default:
            return false;
    }
}

// Preset implementations
namespace Presets {

EffectConfig createCRTPreset() {
    EffectConfig config;
    config.type = EffectType::CRT;
    config.intensity = 1.0f;
    config.enabled = true;
    
    auto& crt = config.params.crt;
    crt.curvature = 0.1f;
    crt.scanlineIntensity = 0.5f;
    crt.phosphorGlow = 0.2f;
    crt.vignetteStrength = 0.3f;
    
    return config;
}

EffectConfig createScanlinePreset() {
    EffectConfig config;
    config.type = EffectType::Scanlines;
    config.intensity = 0.5f;
    config.enabled = true;
    
    return config;
}

EffectConfig createBloomPreset() {
    EffectConfig config;
    config.type = EffectType::Bloom;
    config.intensity = 0.3f;
    config.enabled = true;
    
    auto& bloom = config.params.bloom;
    bloom.threshold = 0.8f;
    bloom.intensity = 0.5f;
    bloom.blurRadius = 4.0f;
    bloom.tint = glm::vec3(1.0f, 1.0f, 1.0f);
    
    return config;
}

EffectConfig createRetroArcadePreset() {
    EffectConfig config;
    config.type = EffectType::CRT;
    config.intensity = 1.2f;
    config.enabled = true;
    
    auto& crt = config.params.crt;
    crt.curvature = 0.15f;
    crt.scanlineIntensity = 0.8f;
    crt.phosphorGlow = 0.4f;
    crt.vignetteStrength = 0.5f;
    
    return config;
}

EffectConfig createEnhancedPreset() {
    EffectConfig config;
    config.type = EffectType::Bloom;
    config.intensity = 0.5f;
    config.enabled = true;
    
    auto& bloom = config.params.bloom;
    bloom.threshold = 0.7f;
    bloom.intensity = 0.8f;
    bloom.blurRadius = 6.0f;
    bloom.tint = glm::vec3(1.0f, 0.95f, 0.9f);
    
    return config;
}

} // namespace Presets

// Manager implementation
PostProcessManager& PostProcessManager::getInstance() {
    std::lock_guard<std::mutex> lock(s_mutex);
    
    if (!s_instance) {
        s_instance = std::make_unique<PostProcessManager>();
    }
    
    return *s_instance;
}

bool PostProcessManager::initialize(int width, int height) {
    if (m_initialized) return true;
    
    m_pipeline = std::make_unique<PostProcessPipeline>();
    bool result = m_pipeline->initialize(width, height);
    
    if (result) {
        m_initialized = true;
        setQualityFromFeatureFlags();
    }
    
    return result;
}

void PostProcessManager::shutdown() {
    if (m_pipeline) {
        m_pipeline->shutdown();
        m_pipeline.reset();
    }
    m_initialized = false;
}

void PostProcessManager::loadPreset(const std::string& presetName) {
    // TODO: Load preset from file
    std::cout << "[PostProcess] Loading preset: " << presetName << "\n";
}

void PostProcessManager::savePreset(const std::string& presetName) {
    // TODO: Save current configuration to file
    std::cout << "[PostProcess] Saving preset: " << presetName << "\n";
}

std::vector<std::string> PostProcessManager::getAvailablePresets() const {
    return {
        "CRT",
        "Scanlines",
        "Retro Arcade",
        "Enhanced",
        "Cinematic",
        "Performance"
    };
}

void PostProcessManager::updateFromGameState() {
    // TODO: Update effects based on game state
    // e.g., more intense effects during explosions
}

void PostProcessManager::setQualityFromFeatureFlags() {
    if (m_pipeline) {
        int quality = 2;  // Default to high
        
        if (g_features.enableProfiling) {
            quality = 3;  // Ultra quality when profiling
        }
        
        m_pipeline->setQualityLevel(quality);
        m_pipeline->enableAdaptiveQuality(true);
    }
}

// Convenience functions
void initializePostProcessing(int width, int height) {
    PostProcessManager::getInstance().initialize(width, height);
}

void shutdownPostProcessing() {
    PostProcessManager::getInstance().shutdown();
}

void addPostEffect(const EffectConfig& config) {
    PostProcessManager::getInstance().getPipeline().addEffect(config);
}

void enablePostEffect(EffectType type, bool enabled) {
    PostProcessManager::getInstance().getPipeline().enableEffect(type, enabled);
}

void setPostEffectIntensity(EffectType type, float intensity) {
    PostProcessManager::getInstance().getPipeline().setEffectIntensity(type, intensity);
}

void applyPostProcessingEffects() {
    PostProcessManager::getInstance().getPipeline().applyEffects();
}

} // namespace tyrian::graphics::postprocess