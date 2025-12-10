#pragma once

#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include <cstdint>
#include <mutex>
#include <glm/glm.hpp>

namespace tyrian::graphics::postprocess {

// Post-processing effect types
enum class EffectType {
    None = 0,
    CRT,                    // CRT monitor simulation
    Scanlines,              // Horizontal scanlines
    Bloom,                  // Glow effect for bright areas
    MotionBlur,             // Motion trails for fast movement
    ColorCorrection,         // Color grading and contrast
    Vignette,               // Darkened edges
    FilmGrain,              // Random noise for film look
    ChromaticAberration,    // Color separation effect
    GaussianBlur,           // Soft blur effect
    Sharpen,                // Edge enhancement
    Custom                   // User-defined shader
};

// Post-processing configuration
struct EffectConfig {
    EffectType type = EffectType::None;
    float intensity = 1.0f;
    bool enabled = false;
    std::string shaderPath;
    
    // Effect-specific parameters
    union {
        struct {
            float curvature;          // CRT curvature
            float scanlineIntensity;  // Scanline visibility
            float phosphorGlow;      // Phosphor persistence
            float vignetteStrength;   // Edge darkening
        } crt;
        
        struct {
            float threshold;          // Bloom threshold
            float intensity;          // Bloom intensity
            float blurRadius;         // Blur radius
            glm::vec3 tint;        // Color tint
        } bloom;
        
        struct {
            float strength;           // Blur strength
            int samples;             // Sample count
            float decay;             // Decay factor
        } motionBlur;
        
        struct {
            glm::vec3 brightness;    // Brightness adjustment
            glm::vec3 contrast;      // Contrast adjustment
            glm::vec3 saturation;    // Saturation adjustment
            glm::vec3 gamma;         // Gamma correction
        } colorCorrection;
        
        struct {
            float strength;           // Vignette strength
            float radius;            // Vignette radius
            float smoothness;        // Edge smoothness
            glm::vec3 color;        // Vignette color
        } vignette;
        
        struct {
            float strength;           // Grain strength
            float size;              // Grain size
            bool colored;             // Colored grain
        } filmGrain;
        
        struct {
            float strength;           // Aberration strength
            glm::vec3 offset;       // Color channel offset
        } chromaticAberration;
        
        struct {
            float radius;            // Blur radius
            float sigma;             // Gaussian sigma
            int samples;             // Sample count
        } gaussianBlur;
        
        struct {
            float strength;           // Sharpen strength
            float threshold;         // Edge detection threshold
            float radius;            // Sharpen radius
        } sharpen;
    } params;
};

// Render target for post-processing
struct RenderTarget {
    uint32_t textureId = 0;
    uint32_t framebufferId = 0;
    int width = 0;
    int height = 0;
    bool hasDepth = false;
    uint32_t depthTextureId = 0;
};

// Post-processing pipeline
class PostProcessPipeline {
public:
    PostProcessPipeline();
    ~PostProcessPipeline();
    
    // Lifecycle
    bool initialize(int width, int height);
    void shutdown();
    void resize(int width, int height);
    
    // Effect management
    void addEffect(const EffectConfig& config);
    void removeEffect(EffectType type);
    void enableEffect(EffectType type, bool enabled);
    void setEffectIntensity(EffectType type, float intensity);
    void updateEffectParams(EffectType type, const void* params);
    
    // Pipeline control
    void beginFrame();
    void endFrame();
    void applyEffects();
    void renderToScreen();
    
    // Render target management
    bool createRenderTargets();
    void bindRenderTarget(int index);
    void unbindRenderTarget();
    
    // Performance
    void setQualityLevel(int level);  // 0=low, 1=medium, 2=high, 3=ultra
    void enableAdaptiveQuality(bool enabled);
    
    // Status
    [[nodiscard]] bool isInitialized() const { return m_initialized; }
    [[nodiscard]] int getEffectCount() const { return static_cast<int>(m_effects.size()); }
    [[nodiscard]] float getProcessingTime() const { return m_processingTime; }
    [[nodiscard]] int getCurrentQualityLevel() const { return m_qualityLevel; }

private:
    struct Effect {
        EffectConfig config;
        uint32_t shaderId = 0;
        std::vector<RenderTarget> renderTargets;
        bool compiled = false;
    };
    
    std::vector<Effect> m_effects;
    std::vector<RenderTarget> m_renderTargets;
    
    // Pipeline state
    int m_width, m_height;
    bool m_initialized = false;
    int m_currentRenderTarget = 0;
    float m_processingTime = 0.0f;
    int m_qualityLevel = 2;  // Default to high quality
    bool m_adaptiveQuality = false;
    
    // Internal methods
    bool compileEffect(Effect& effect);
    bool createRenderTargets(int width, int height, int count);
    void applyEffect(const Effect& effect, uint32_t inputTexture);
    void applyCRT(const Effect& effect, uint32_t inputTexture);
    void applyBloom(const Effect& effect, uint32_t inputTexture);
    void applyMotionBlur(const Effect& effect, uint32_t inputTexture);
    void applyColorCorrection(const Effect& effect, uint32_t inputTexture);
    void applyVignette(const Effect& effect, uint32_t inputTexture);
    void applyFilmGrain(const Effect& effect, uint32_t inputTexture);
    void applyChromaticAberration(const Effect& effect, uint32_t inputTexture);
    void applyGaussianBlur(const Effect& effect, uint32_t inputTexture);
    void applySharpen(const Effect& effect, uint32_t inputTexture);
    
    // Performance optimization
    void adjustQualityBasedOnPerformance();
    bool shouldSkipEffect(const Effect& effect) const;
};

// Preset configurations
namespace Presets {
    // Retro gaming presets
    EffectConfig createCRTPreset();
    EffectConfig createScanlinePreset();
    EffectConfig createRetroArcadePreset();
    
    // Modern enhancement presets
    EffectConfig createBloomPreset();
    EffectConfig createMotionBlurPreset();
    EffectConfig createEnhancedPreset();
    
    // Cinematic presets
    EffectConfig createFilmPreset();
    EffectConfig createVignettePreset();
    EffectConfig createCinematicPreset();
    
    // Performance presets
    EffectConfig createLowQualityPreset();
    EffectConfig createMediumQualityPreset();
    EffectConfig createHighQualityPreset();
    EffectConfig createUltraQualityPreset();
}

// Manager class
class PostProcessManager {
public:
    static PostProcessManager& getInstance();
    
    bool initialize(int width, int height);
    void shutdown();
    
    // Pipeline access
    PostProcessPipeline& getPipeline() { return *m_pipeline; }
    
    // Preset management
    void loadPreset(const std::string& presetName);
    void savePreset(const std::string& presetName);
    std::vector<std::string> getAvailablePresets() const;
    
    // Integration with game
    void updateFromGameState();
    void setQualityFromFeatureFlags();
    
private:
    std::unique_ptr<PostProcessPipeline> m_pipeline;
    std::unordered_map<std::string, std::vector<EffectConfig>> m_presets;
    bool m_initialized = false;
};

// Convenience functions
void initializePostProcessing(int width, int height);
void shutdownPostProcessing();
void addPostEffect(const EffectConfig& config);
void enablePostEffect(EffectType type, bool enabled);
void setPostEffectIntensity(EffectType type, float intensity);
void applyPostProcessingEffects();

} // namespace tyrian::graphics::postprocess