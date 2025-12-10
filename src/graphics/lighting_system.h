#pragma once

#include <cstdint>
#include <vector>
#include <memory>
#include <array>
#include <span>
#include <concepts>
#include <atomic>
#include <mutex>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "../threading/job_system.h"
#include "../core/feature_flags.h"

namespace tyrian::graphics {

// Forward declarations
class SpriteManager;
struct Sprite;

// Light types for different game effects
enum class LightType : uint8_t {
    Point = 0,           // Omnidirectional light (explosions, powerups)
    Spot = 1,            // Directional cone (weapon fire, engine exhaust)
    Directional = 2,     // Global light (ambient lighting)
    Area = 3,            // Rectangular light area
    Volume = 4           // Volumetric lighting for special effects
};

// Light falloff modes
enum class LightFalloff : uint8_t {
    Linear = 0,          // Simple linear falloff
    Quadratic = 1,       // Realistic inverse square falloff
    Exponential = 2,     // Smooth exponential falloff
    Custom = 3           // User-defined curve
};

// Shadow casting modes
enum class ShadowMode : uint8_t {
    None = 0,            // No shadows
    Hard = 1,            // Hard-edged shadows
    Soft = 2,            // Soft-edged shadows
    Volumetric = 3       // Volumetric light shafts
};

// Individual light data (optimized for cache locality)
struct alignas(32) Light {
    // Position and orientation
    glm::vec3 position{0.0f};
    glm::vec3 direction{0.0f, 0.0f, -1.0f};  // For spot/directional lights
    
    // Color and intensity
    glm::vec3 color{1.0f};
    float intensity = 1.0f;
    float ambientIntensity = 0.0f;
    
    // Range and attenuation
    float radius = 100.0f;
    float innerCone = 0.0f;        // For spot lights (cosine of angle)
    float outerCone = 0.5f;        // For spot lights (cosine of angle)
    LightFalloff falloff = LightFalloff::Quadratic;
    
    // Animation
    float pulseSpeed = 0.0f;       // Pulsing animation speed
    float pulseAmount = 0.0f;      // Pulsing intensity variation
    float rotationSpeed = 0.0f;    // Rotation for animated lights
    float currentPhase = 0.0f;      // Current animation phase
    
    // Properties
    LightType type = LightType::Point;
    ShadowMode shadowMode = ShadowMode::None;
    bool enabled = true;
    bool dynamic = true;           // Updates every frame
    bool affectsSprites = true;
    bool affectsBackground = true;
    
    // Performance
    uint8_t priority = 128;        // 0-255, higher = more important
    uint8_t updateFrequency = 1;   // Update every N frames (0 = every frame)
    uint8_t frameCounter = 0;
    
    // Rendering
    uint32_t shadowMapId = 0;
    uint32_t cookieTextureId = 0;  // Light cookie/gobo pattern
    
    // Padding for alignment
    uint8_t _padding[7] = {0};
};

// Light configuration for creation
struct LightConfig {
    LightType type = LightType::Point;
    glm::vec3 position{0.0f};
    glm::vec3 direction{0.0f, 0.0f, -1.0f};
    glm::vec3 color{1.0f};
    float intensity = 1.0f;
    float ambientIntensity = 0.0f;
    float radius = 100.0f;
    float innerCone = 0.0f;
    float outerCone = 0.5f;
    LightFalloff falloff = LightFalloff::Quadratic;
    ShadowMode shadowMode = ShadowMode::None;
    bool dynamic = true;
    bool affectsSprites = true;
    bool affectsBackground = true;
    uint8_t priority = 128;
    uint32_t cookieTextureId = 0;
    
    // Animation
    float pulseSpeed = 0.0f;
    float pulseAmount = 0.0f;
    float rotationSpeed = 0.0f;
};

// Shadow caster data
struct ShadowCaster {
    glm::vec3 position{0.0f};
    glm::vec2 size{1.0f};
    float height = 0.0f;           // Height above ground for 3D shadows
    bool receivesShadows = true;
    bool castsShadows = false;
    uint8_t opacity = 255;         // Shadow opacity
};

// Lighting environment settings
struct LightingEnvironment {
    // Ambient lighting
    glm::vec3 ambientColor{0.1f, 0.1f, 0.2f};
    float ambientIntensity = 0.1f;
    
    // Global directional light (sun/moon)
    glm::vec3 sunDirection{0.0f, 1.0f, 0.0f};
    glm::vec3 sunColor{1.0f, 0.9f, 0.7f};
    float sunIntensity = 0.0f;
    
    // Fog/atmosphere
    glm::vec3 fogColor{0.5f, 0.6f, 0.7f};
    float fogDensity = 0.0f;
    float fogHeight = 0.0f;
    
    // Quality settings
    bool enableShadows = true;
    bool enableVolumetricLighting = false;
    uint8_t shadowMapSize = 512;   // Power of 2: 256, 512, 1024, 2048
    uint8_t maxShadowCasters = 64;
    float shadowDistance = 200.0f;
    
    // Performance
    uint8_t maxActiveLights = 32;
    float cullingDistance = 300.0f;
    bool enableLightCulling = true;
};

// Main lighting system
class LightingSystem {
public:
    static constexpr size_t MAX_LIGHTS = 256;
    static constexpr size_t MAX_SHADOW_CASTERS = 128;
    
    LightingSystem();
    ~LightingSystem();
    
    // Non-copyable, movable
    LightingSystem(const LightingSystem&) = delete;
    LightingSystem& operator=(const LightingSystem&) = delete;
    LightingSystem(LightingSystem&&) = delete;
    LightingSystem& operator=(LightingSystem&&) = delete;
    
    // Lifecycle
    bool initialize();
    void shutdown();
    
    // Light management
    uint32_t createLight(const LightConfig& config);
    void destroyLight(uint32_t lightId);
    Light* getLight(uint32_t lightId);
    const Light* getLight(uint32_t lightId) const;
    
    // Convenience methods for common game lights
    uint32_t createExplosionLight(const glm::vec3& position, float intensity = 2.0f);
    uint32_t createWeaponLight(const glm::vec3& position, const glm::vec3& direction, float intensity = 1.5f);
    uint32_t createEngineLight(const glm::vec3& position, const glm::vec3& direction, float intensity = 0.8f);
    uint32_t createPowerupLight(const glm::vec3& position, const glm::vec3& color, float intensity = 1.0f);
    uint32_t createShieldLight(const glm::vec3& position, float intensity = 1.2f);
    uint32_t createAmbientLight(const glm::vec3& color, float intensity = 0.1f);
    
    // Updates
    void update(float deltaTime);
    void updateParallel(float deltaTime);
    void updateLight(Light& light, float deltaTime);
    
    // Lighting calculations
    glm::vec3 calculateLighting(const glm::vec3& position, const glm::vec3& normal, 
                               const glm::vec3& albedo, const glm::vec3& viewDir) const;
    glm::vec3 calculateSpriteLighting(const glm::vec3& position, const glm::vec2& size,
                                      const glm::vec4& color) const;
    float calculateShadowFactor(const glm::vec3& position, const glm::vec3& normal) const;
    
    // Rendering
    void beginLightingPass();
    void endLightingPass();
    void renderLights();
    void renderShadows();
    void applyLighting(Sprite& sprite) const;
    
    // Environment
    void setEnvironment(const LightingEnvironment& env);
    const LightingEnvironment& getEnvironment() const { return m_environment; }
    
    // Shadow casters
    uint32_t addShadowCaster(const ShadowCaster& caster);
    void removeShadowCaster(uint32_t casterId);
    void updateShadowCaster(uint32_t casterId, const ShadowCaster& caster);
    
    // Performance and quality
    void setQualityLevel(uint8_t level);  // 0-5, affects lighting quality
    uint8_t getQualityLevel() const { return m_qualityLevel; }
    
    void setMaxActiveLights(uint8_t maxLights);
    uint8_t getMaxActiveLights() const { return m_environment.maxActiveLights; }
    
    // Statistics
    struct Statistics {
        size_t activeLights = 0;
        size_t activeShadowCasters = 0;
        size_t shadowMapUpdates = 0;
        float updateTime = 0.0f;
        float renderTime = 0.0f;
        float shadowTime = 0.0f;
        size_t culledLights = 0;
        size_t shadowTriangles = 0;
    };
    
    const Statistics& getStatistics() const { return m_stats; }
    void resetStatistics();
    
    // Culling and optimization
    void cullLights(const glm::vec3& viewPosition, const glm::vec3& viewDirection);
    void sortLightsByPriority();
    void optimizeLightPlacement();
    
    // Integration
    void setSpriteManager(SpriteManager* spriteManager);
    void setJobSystem(threading::JobSystem* jobSystem);
    
    // Feature flags
    void applyFeatureFlags(const core::FeatureFlags& features);
    
private:
    // Light storage
    std::vector<Light> m_lights;
    std::vector<uint32_t> m_freeLightIndices;
    std::vector<bool> m_lightUsed;
    std::vector<uint32_t> m_activeLightIndices;
    
    // Shadow casters
    std::vector<ShadowCaster> m_shadowCasters;
    std::vector<uint32_t> m_freeCasterIndices;
    std::vector<bool> m_casterUsed;
    
    // GPU resources (when available)
    struct GPUResources {
        uint32_t lightBuffer = 0;
        uint32_t shadowMapArray = 0;
        uint32_t lightingShader = 0;
        uint32_t shadowShader = 0;
        uint32_t lightingFramebuffer = 0;
        uint32_t lightAccumulationTexture = 0;
        bool initialized = false;
    } m_gpu;
    
    // Systems
    SpriteManager* m_spriteManager = nullptr;
    threading::JobSystem* m_jobSystem = nullptr;
    
    // Environment
    LightingEnvironment m_environment;
    
    // Configuration
    uint8_t m_qualityLevel = 3;  // Default medium quality
    bool m_gpuAcceleration = false;
    bool m_multithreading = false;
    
    // State
    bool m_initialized = false;
    bool m_lightingPassActive = false;
    Statistics m_stats;
    
    // View information for culling
    glm::vec3 m_viewPosition{0.0f};
    glm::vec3 m_viewDirection{0.0f, 0.0f, -1.0f};
    float m_viewRadius = 500.0f;
    
    // Internal methods
    bool initializeGPU();
    void shutdownGPU();
    void updateGPUBuffer();
    void renderGPULights();
    void renderCPULights();
    
    // Light management
    uint32_t allocateLight();
    void releaseLight(uint32_t lightId);
    bool isLightIdValid(uint32_t lightId) const;
    
    // Shadow caster management
    uint32_t allocateShadowCaster();
    void releaseShadowCaster(uint32_t casterId);
    bool isCasterIdValid(uint32_t casterId) const;
    
    // Lighting calculations
    float calculateAttenuation(const Light& light, float distance) const;
    float calculateSpotlightFactor(const Light& light, const glm::vec3& lightToFragment) const;
    glm::vec3 applyLightFalloff(const Light& light, const glm::vec3& lightColor, float distance) const;
    
    // Shadow calculations
    void updateShadowMaps();
    void renderShadowMap(const Light& light);
    float sampleShadowMap(const Light& light, const glm::vec3& worldPos) const;
    
    // Performance optimization
    void performLightCulling();
    void performLightSorting();
    void batchLightUpdates();
    
    // SIMD optimizations
    void updateLightsSIMD(std::span<Light> lights, float deltaTime);
    void updateLightsScalar(std::span<Light> lights, float deltaTime);
    
    // Preset configurations
    static LightConfig createExplosionLightConfig(float intensity);
    static LightConfig createWeaponLightConfig(float intensity);
    static LightConfig createEngineLightConfig(float intensity);
    static LightConfig createPowerupLightConfig(const glm::vec3& color, float intensity);
    static LightConfig createShieldLightConfig(float intensity);
    static LightConfig createAmbientLightConfig(const glm::vec3& color, float intensity);
};

// Concepts for lighting systems
template<typename T>
concept LightUpdateFunction = requires(T func, Light& light, float dt) {
    { func(light, dt) } -> std::same_as<void>;
};

template<typename T>
concept LightPredicate = requires(T func, const Light& light) {
    { func(light) } -> std::same_as<bool>;
};

// Utility functions
namespace lighting_utils {
    glm::vec3 kelvinToRGB(float kelvin);
    glm::vec3 hsvToRGB(const glm::vec3& hsv);
    glm::vec3 rgbToHSV(const glm::vec3& rgb);
    float calculateLuminance(const glm::vec3& color);
    glm::vec3 toneMap(const glm::vec3& color);
    glm::vec3 gammaCorrect(const glm::vec3& color, float gamma = 2.2f);
    
    // Light animation
    void animateLightPulse(Light& light, float deltaTime);
    void animateLightRotation(Light& light, float deltaTime);
    void animateLightFlicker(Light& light, float deltaTime, float frequency = 5.0f);
    
    // Shadow utilities
    glm::mat4 calculateShadowMatrix(const Light& light, const glm::vec3& target, 
                                   const glm::vec3& up = glm::vec3(0.0f, 1.0f, 0.0f));
    glm::vec3 calculateShadowOffset(const glm::vec3& lightDir, const glm::vec3& normal, 
                                   float bias = 0.005f);
    
    // Lighting helpers
    float calculateFresnel(const glm::vec3& viewDir, const glm::vec3& normal, 
                         float f0 = 0.04f);
    glm::vec3 calculateSpecular(const glm::vec3& lightDir, const glm::vec3& viewDir,
                               const glm::vec3& normal, float roughness = 0.5f);
    glm::vec3 calculateDiffuse(const glm::vec3& lightColor, const glm::vec3& albedo,
                              const glm::vec3& normal, const glm::vec3& lightDir);
}

// Singleton access
class LightingSystemManager {
public:
    static LightingSystem& getInstance();
    static void initialize();
    static void shutdown();
    
private:
    static std::unique_ptr<LightingSystem> s_instance;
    static std::mutex s_mutex;
};

// Convenience functions
uint32_t createExplosionLight(float x, float y, float z, float intensity = 2.0f);
uint32_t createWeaponLight(float x, float y, float z, float dirX, float dirY, float dirZ, float intensity = 1.5f);
uint32_t createEngineLight(float x, float y, float z, float dirX, float dirY, float dirZ, float intensity = 0.8f);
uint32_t createPowerupLight(float x, float y, float z, float r, float g, float b, float intensity = 1.0f);
uint32_t createShieldLight(float x, float y, float z, float intensity = 1.2f);
uint32_t createAmbientLight(float r, float g, float b, float intensity = 0.1f);

void updateAllLights(float deltaTime);
void renderAllLights();
void applyLightingToSprites();

void setLightingQuality(uint8_t level);
void setAmbientLighting(float r, float g, float b, float intensity = 0.1f);
void setSunLighting(float dirX, float dirY, float dirZ, float r, float g, float b, float intensity = 0.0f);

} // namespace tyrian::graphics