#include "lighting_system.h"
#include "sprite_manager.h"
#include "../core/feature_flags.h"
#include "../threading/job_system.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <immintrin.h>  // For SIMD intrinsics

namespace tyrian::graphics {

// ========================================
// LightingSystem Implementation
// ========================================

LightingSystem::LightingSystem() {
    m_lights.reserve(MAX_LIGHTS);
    m_freeLightIndices.reserve(MAX_LIGHTS);
    m_lightUsed.resize(MAX_LIGHTS, false);
    m_activeLightIndices.reserve(MAX_LIGHTS);
    
    m_shadowCasters.reserve(MAX_SHADOW_CASTERS);
    m_freeCasterIndices.reserve(MAX_SHADOW_CASTERS);
    m_casterUsed.resize(MAX_SHADOW_CASTERS, false);
}

LightingSystem::~LightingSystem() {
    shutdown();
}

bool LightingSystem::initialize() {
    if (m_initialized) return true;
    
    // Initialize light pool
    for (size_t i = 0; i < MAX_LIGHTS; ++i) {
        m_freeLightIndices.push_back(static_cast<uint32_t>(i));
    }
    
    // Initialize shadow caster pool
    for (size_t i = 0; i < MAX_SHADOW_CASTERS; ++i) {
        m_freeCasterIndices.push_back(static_cast<uint32_t>(i));
    }
    
    // Get system dependencies
    m_spriteManager = &SpriteManagerManager::getInstance();
    
    if (core::g_features.useJobSystem) {
        m_jobSystem = &threading::JobSystemManager::getInstance();
        m_multithreading = true;
    }
    
    // Initialize GPU resources if available
    if (core::g_features.useVulkanRenderer) {
        m_gpuAcceleration = initializeGPU();
    }
    
    // Apply initial quality settings
    setQualityLevel(m_qualityLevel);
    
    m_initialized = true;
    return true;
}

void LightingSystem::shutdown() {
    if (!m_initialized) return;
    
    // Cleanup GPU resources
    if (m_gpu.initialized) {
        shutdownGPU();
    }
    
    // Clear all lights
    for (size_t i = 0; i < MAX_LIGHTS; ++i) {
        if (m_lightUsed[i]) {
            releaseLight(static_cast<uint32_t>(i));
        }
    }
    
    // Clear all shadow casters
    for (size_t i = 0; i < MAX_SHADOW_CASTERS; ++i) {
        if (m_casterUsed[i]) {
            releaseShadowCaster(static_cast<uint32_t>(i));
        }
    }
    
    m_lights.clear();
    m_freeLightIndices.clear();
    m_lightUsed.clear();
    m_activeLightIndices.clear();
    
    m_shadowCasters.clear();
    m_freeCasterIndices.clear();
    m_casterUsed.clear();
    
    m_initialized = false;
}

uint32_t LightingSystem::createLight(const LightConfig& config) {
    uint32_t lightId = allocateLight();
    if (lightId == UINT32_MAX) return UINT32_MAX;
    
    Light& light = m_lights[lightId];
    light = Light{};  // Zero-initialize
    
    // Copy configuration
    light.type = config.type;
    light.position = config.position;
    light.direction = glm::normalize(config.direction);
    light.color = config.color;
    light.intensity = config.intensity;
    light.ambientIntensity = config.ambientIntensity;
    light.radius = config.radius;
    light.innerCone = config.innerCone;
    light.outerCone = config.outerCone;
    light.falloff = config.falloff;
    light.shadowMode = config.shadowMode;
    light.dynamic = config.dynamic;
    light.affectsSprites = config.affectsSprites;
    light.affectsBackground = config.affectsBackground;
    light.priority = config.priority;
    light.cookieTextureId = config.cookieTextureId;
    
    // Animation
    light.pulseSpeed = config.pulseSpeed;
    light.pulseAmount = config.pulseAmount;
    light.rotationSpeed = config.rotationSpeed;
    
    light.enabled = true;
    
    return lightId;
}

void LightingSystem::destroyLight(uint32_t lightId) {
    if (!isLightIdValid(lightId) || !m_lightUsed[lightId]) return;
    
    releaseLight(lightId);
}

Light* LightingSystem::getLight(uint32_t lightId) {
    if (!isLightIdValid(lightId) || !m_lightUsed[lightId]) return nullptr;
    
    return &m_lights[lightId];
}

const Light* LightingSystem::getLight(uint32_t lightId) const {
    if (!isLightIdValid(lightId) || !m_lightUsed[lightId]) return nullptr;
    
    return &m_lights[lightId];
}

uint32_t LightingSystem::createExplosionLight(const glm::vec3& position, float intensity) {
    auto config = createExplosionLightConfig(intensity);
    config.position = position;
    return createLight(config);
}

uint32_t LightingSystem::createWeaponLight(const glm::vec3& position, const glm::vec3& direction, float intensity) {
    auto config = createWeaponLightConfig(intensity);
    config.position = position;
    config.direction = direction;
    return createLight(config);
}

uint32_t LightingSystem::createEngineLight(const glm::vec3& position, const glm::vec3& direction, float intensity) {
    auto config = createEngineLightConfig(intensity);
    config.position = position;
    config.direction = direction;
    return createLight(config);
}

uint32_t LightingSystem::createPowerupLight(const glm::vec3& position, const glm::vec3& color, float intensity) {
    auto config = createPowerupLightConfig(color, intensity);
    config.position = position;
    return createLight(config);
}

uint32_t LightingSystem::createShieldLight(const glm::vec3& position, float intensity) {
    auto config = createShieldLightConfig(intensity);
    config.position = position;
    return createLight(config);
}

uint32_t LightingSystem::createAmbientLight(const glm::vec3& color, float intensity) {
    auto config = createAmbientLightConfig(color, intensity);
    return createLight(config);
}

void LightingSystem::update(float deltaTime) {
    if (!m_initialized) return;
    
    auto startTime = std::chrono::high_resolution_clock::now();
    
    // Update active lights
    m_activeLightIndices.clear();
    for (size_t i = 0; i < MAX_LIGHTS; ++i) {
        if (m_lightUsed[i] && m_lights[i].enabled) {
            m_activeLightIndices.push_back(static_cast<uint32_t>(i));
            
            if (m_lights[i].dynamic) {
                updateLight(m_lights[i], deltaTime);
            }
        }
    }
    
    // Perform culling and sorting
    if (m_environment.enableLightCulling) {
        performLightCulling();
    }
    performLightSorting();
    
    // Update shadow maps
    if (m_environment.enableShadows) {
        updateShadowMaps();
    }
    
    // Update statistics
    m_stats.activeLights = m_activeLightIndices.size();
    
    auto endTime = std::chrono::high_resolution_clock::now();
    m_stats.updateTime = std::chrono::duration<float, std::milli>(endTime - startTime).count();
}

void LightingSystem::updateParallel(float deltaTime) {
    if (!m_initialized || !m_multithreading) {
        update(deltaTime);
        return;
    }
    
    auto startTime = std::chrono::high_resolution_clock::now();
    
    // Collect active lights
    m_activeLightIndices.clear();
    for (size_t i = 0; i < MAX_LIGHTS; ++i) {
        if (m_lightUsed[i] && m_lights[i].enabled) {
            m_activeLightIndices.push_back(static_cast<uint32_t>(i));
        }
    }
    
    // Update dynamic lights in parallel
    std::vector<uint32_t> dynamicLightIndices;
    for (uint32_t lightId : m_activeLightIndices) {
        if (m_lights[lightId].dynamic) {
            dynamicLightIndices.push_back(lightId);
        }
    }
    
    if (!dynamicLightIndices.empty()) {
        m_jobSystem->parallelFor(size_t{0}, dynamicLightIndices.size(), [&](size_t index) {
            uint32_t lightId = dynamicLightIndices[index];
            updateLight(m_lights[lightId], deltaTime);
        });
    }
    
    // Perform culling and sorting (single-threaded for now)
    if (m_environment.enableLightCulling) {
        performLightCulling();
    }
    performLightSorting();
    
    // Update shadow maps
    if (m_environment.enableShadows) {
        updateShadowMaps();
    }
    
    // Update statistics
    m_stats.activeLights = m_activeLightIndices.size();
    
    auto endTime = std::chrono::high_resolution_clock::now();
    m_stats.updateTime = std::chrono::duration<float, std::milli>(endTime - startTime).count();
}

void LightingSystem::updateLight(Light& light, float deltaTime) {
    // Update frame counter for frequency-based updates
    if (light.updateFrequency > 0) {
        light.frameCounter++;
        if (light.frameCounter % light.updateFrequency != 0) {
            return;
        }
    }
    
    // Animation updates
    if (light.pulseSpeed > 0.0f) {
        lighting_utils::animateLightPulse(light, deltaTime);
    }
    
    if (light.rotationSpeed > 0.0f) {
        lighting_utils::animateLightRotation(light, deltaTime);
    }
    
    light.currentPhase += deltaTime;
}

glm::vec3 LightingSystem::calculateLighting(const glm::vec3& position, const glm::vec3& normal, 
                                           const glm::vec3& albedo, const glm::vec3& viewDir) const {
    glm::vec3 finalColor = m_environment.ambientColor * m_environment.ambientIntensity;
    
    // Apply each active light
    for (uint32_t lightId : m_activeLightIndices) {
        if (lightId >= m_lights.size()) continue;
        
        const Light& light = m_lights[lightId];
        if (!light.enabled) continue;
        
        glm::vec3 lightDir = light.position - position;
        float distance = glm::length(lightDir);
        
        // Skip if outside light radius
        if (distance > light.radius) continue;
        
        lightDir = glm::normalize(lightDir);
        
        // Calculate attenuation
        float attenuation = calculateAttenuation(light, distance);
        if (attenuation <= 0.0f) continue;
        
        // Calculate spotlight factor if applicable
        float spotlightFactor = 1.0f;
        if (light.type == LightType::Spot) {
            spotlightFactor = calculateSpotlightFactor(light, -lightDir);
            if (spotlightFactor <= 0.0f) continue;
        }
        
        // Calculate diffuse lighting
        glm::vec3 diffuse = lighting_utils::calculateDiffuse(
            light.color * light.intensity, albedo, normal, lightDir);
        
        // Calculate specular lighting
        glm::vec3 specular = lighting_utils::calculateSpecular(
            lightDir, viewDir, normal, 0.3f);  // Default roughness
        
        // Combine with attenuation and spotlight
        glm::vec3 lightContribution = (diffuse + specular) * attenuation * spotlightFactor;
        
        // Apply shadow factor
        if (light.shadowMode != ShadowMode::None) {
            float shadowFactor = calculateShadowFactor(position, normal);
            lightContribution *= shadowFactor;
        }
        
        finalColor += lightContribution;
    }
    
    return finalColor;
}

glm::vec3 LightingSystem::calculateSpriteLighting(const glm::vec3& position, const glm::vec2& size,
                                                  const glm::vec4& color) const {
    glm::vec3 finalColor = glm::vec3(color.r, color.g, color.b);
    finalColor *= m_environment.ambientColor * m_environment.ambientIntensity;
    
    // Apply each active light that affects sprites
    for (uint32_t lightId : m_activeLightIndices) {
        if (lightId >= m_lights.size()) continue;
        
        const Light& light = m_lights[lightId];
        if (!light.enabled || !light.affectsSprites) continue;
        
        glm::vec3 lightDir = light.position - position;
        float distance = glm::length(lightDir);
        
        // Skip if outside light radius
        if (distance > light.radius) continue;
        
        // Calculate attenuation
        float attenuation = calculateAttenuation(light, distance);
        if (attenuation <= 0.0f) continue;
        
        // Simple sprite lighting (no normals)
        glm::vec3 lightContribution = light.color * light.intensity * attenuation;
        
        // Apply shadow factor
        if (light.shadowMode != ShadowMode::None) {
            float shadowFactor = calculateShadowFactor(position, glm::vec3(0.0f, 0.0f, 1.0f));
            lightContribution *= shadowFactor;
        }
        
        finalColor += lightContribution;
    }
    
    return finalColor;
}

float LightingSystem::calculateShadowFactor(const glm::vec3& position, const glm::vec3& normal) const {
    // Simplified shadow calculation
    // In a full implementation, this would sample from shadow maps
    return 0.8f;  // Placeholder
}

void LightingSystem::beginLightingPass() {
    if (m_lightingPassActive) return;
    
    m_lightingPassActive = true;
    
    // Setup lighting render target if using GPU
    if (m_gpu.initialized) {
        // TODO: Bind lighting framebuffer
    }
}

void LightingSystem::endLightingPass() {
    if (!m_lightingPassActive) return;
    
    m_lightingPassActive = false;
    
    // Apply lighting accumulation to main scene
    if (m_gpu.initialized) {
        // TODO: Apply lighting texture to scene
    }
}

void LightingSystem::renderLights() {
    if (!m_initialized) return;
    
    auto startTime = std::chrono::high_resolution_clock::now();
    
    if (m_gpuAcceleration && m_gpu.initialized) {
        renderGPULights();
    } else {
        renderCPULights();
    }
    
    auto endTime = std::chrono::high_resolution_clock::now();
    m_stats.renderTime = std::chrono::duration<float, std::milli>(endTime - startTime).count();
}

void LightingSystem::renderShadows() {
    if (!m_initialized || !m_environment.enableShadows) return;
    
    auto startTime = std::chrono::high_resolution_clock::now();
    
    m_stats.shadowMapUpdates = 0;
    
    for (uint32_t lightId : m_activeLightIndices) {
        if (lightId >= m_lights.size()) continue;
        
        const Light& light = m_lights[lightId];
        if (light.shadowMode != ShadowMode::None) {
            renderShadowMap(light);
            m_stats.shadowMapUpdates++;
        }
    }
    
    auto endTime = std::chrono::high_resolution_clock::now();
    m_stats.shadowTime = std::chrono::duration<float, std::milli>(endTime - startTime).count();
}

void LightingSystem::applyLighting(Sprite& sprite) const {
    if (!m_initialized) return;
    
    // Calculate lighting for sprite
    glm::vec3 spritePos = glm::vec3(sprite.x, sprite.y, 0.0f);
    glm::vec3 litColor = calculateSpriteLighting(spritePos, glm::vec2(sprite.width, sprite.height), 
                                                 glm::vec4(1.0f));  // Assume white base color
    
    // Apply lighting to sprite color
    sprite.alpha = static_cast<uint8_t>(glm::clamp(litColor.r * 255.0f, 0.0f, 255.0f));
    // Note: In a full implementation, we'd modulate RGB as well
}

void LightingSystem::setEnvironment(const LightingEnvironment& env) {
    m_environment = env;
    
    // Apply quality settings
    if (m_gpu.initialized) {
        // TODO: Update GPU resources with new environment settings
    }
}

uint32_t LightingSystem::addShadowCaster(const ShadowCaster& caster) {
    uint32_t casterId = allocateShadowCaster();
    if (casterId == UINT32_MAX) return UINT32_MAX;
    
    m_shadowCasters[casterId] = caster;
    return casterId;
}

void LightingSystem::removeShadowCaster(uint32_t casterId) {
    if (!isCasterIdValid(casterId) || !m_casterUsed[casterId]) return;
    
    releaseShadowCaster(casterId);
}

void LightingSystem::updateShadowCaster(uint32_t casterId, const ShadowCaster& caster) {
    if (!isCasterIdValid(casterId) || !m_casterUsed[casterId]) return;
    
    m_shadowCasters[casterId] = caster;
}

void LightingSystem::setQualityLevel(uint8_t level) {
    m_qualityLevel = std::min(level, static_cast<uint8_t>(5));
    
    // Adjust quality settings based on level
    switch (m_qualityLevel) {
        case 0:  // Very Low
            m_environment.maxActiveLights = 8;
            m_environment.shadowMapSize = 256;
            m_environment.enableShadows = false;
            m_environment.enableVolumetricLighting = false;
            break;
        case 1:  // Low
            m_environment.maxActiveLights = 12;
            m_environment.shadowMapSize = 256;
            m_environment.enableShadows = true;
            m_environment.enableVolumetricLighting = false;
            break;
        case 2:  // Medium
            m_environment.maxActiveLights = 16;
            m_environment.shadowMapSize = 512;
            m_environment.enableShadows = true;
            m_environment.enableVolumetricLighting = false;
            break;
        case 3:  // High (default)
            m_environment.maxActiveLights = 24;
            m_environment.shadowMapSize = 512;
            m_environment.enableShadows = true;
            m_environment.enableVolumetricLighting = false;
            break;
        case 4:  // Very High
            m_environment.maxActiveLights = 32;
            m_environment.shadowMapSize = 1024;
            m_environment.enableShadows = true;
            m_environment.enableVolumetricLighting = true;
            break;
        case 5:  // Ultra
            m_environment.maxActiveLights = 48;
            m_environment.shadowMapSize = 2048;
            m_environment.enableShadows = true;
            m_environment.enableVolumetricLighting = true;
            break;
    }
}

void LightingSystem::setMaxActiveLights(uint8_t maxLights) {
    m_environment.maxActiveLights = std::min(maxLights, static_cast<uint8_t>(64));
}

void LightingSystem::resetStatistics() {
    m_stats = Statistics{};
}

void LightingSystem::cullLights(const glm::vec3& viewPosition, const glm::vec3& viewDirection) {
    m_viewPosition = viewPosition;
    m_viewDirection = viewDirection;
    
    if (m_environment.enableLightCulling) {
        performLightCulling();
    }
}

void LightingSystem::sortLightsByPriority() {
    performLightSorting();
}

void LightingSystem::optimizeLightPlacement() {
    // TODO: Implement light placement optimization
    // This could merge similar lights, adjust positions for better coverage, etc.
}

void LightingSystem::setSpriteManager(SpriteManager* spriteManager) {
    m_spriteManager = spriteManager;
}

void LightingSystem::setJobSystem(threading::JobSystem* jobSystem) {
    m_jobSystem = jobSystem;
    m_multithreading = (jobSystem != nullptr);
}

void LightingSystem::applyFeatureFlags(const core::FeatureFlags& features) {
    m_gpuAcceleration = features.useVulkanRenderer;
    m_multithreading = features.useMultithreading && features.useJobSystem;
    
    if (m_gpuAcceleration && !m_gpu.initialized) {
        initializeGPU();
    } else if (!m_gpuAcceleration && m_gpu.initialized) {
        shutdownGPU();
    }
}

bool LightingSystem::initializeGPU() {
    // TODO: Implement GPU resource initialization
    // This would involve creating:
    // - Uniform buffer for light data
    // - Shadow map array
    // - Lighting shaders
    // - Lighting framebuffer and accumulation texture
    
    m_gpu.initialized = false;  // Set to true when implemented
    return m_gpu.initialized;
}

void LightingSystem::shutdownGPU() {
    if (!m_gpu.initialized) return;
    
    // TODO: Clean up GPU resources
    m_gpu.initialized = false;
}

void LightingSystem::updateGPUBuffer() {
    if (!m_gpu.initialized) return;
    
    // TODO: Update GPU buffer with light data
}

void LightingSystem::renderGPULights() {
    if (!m_gpu.initialized) return;
    
    // TODO: Implement GPU-based lighting
}

void LightingSystem::renderCPULights() {
    // CPU-based lighting is applied during sprite rendering
    // This method would handle any debug visualization
}

uint32_t LightingSystem::allocateLight() {
    if (m_freeLightIndices.empty()) return UINT32_MAX;
    
    uint32_t index = m_freeLightIndices.back();
    m_freeLightIndices.pop_back();
    
    // Ensure vector is large enough
    if (index >= m_lights.size()) {
        m_lights.resize(index + 1);
        m_lightUsed.resize(index + 1, false);
    }
    
    m_lightUsed[index] = true;
    return index;
}

void LightingSystem::releaseLight(uint32_t lightId) {
    if (!isLightIdValid(lightId) || !m_lightUsed[lightId]) return;
    
    m_lightUsed[lightId] = false;
    m_freeLightIndices.push_back(lightId);
    
    // Remove from active indices
    auto it = std::find(m_activeLightIndices.begin(), m_activeLightIndices.end(), lightId);
    if (it != m_activeLightIndices.end()) {
        m_activeLightIndices.erase(it);
    }
}

bool LightingSystem::isLightIdValid(uint32_t lightId) const {
    return lightId < MAX_LIGHTS;
}

uint32_t LightingSystem::allocateShadowCaster() {
    if (m_freeCasterIndices.empty()) return UINT32_MAX;
    
    uint32_t index = m_freeCasterIndices.back();
    m_freeCasterIndices.pop_back();
    
    // Ensure vector is large enough
    if (index >= m_shadowCasters.size()) {
        m_shadowCasters.resize(index + 1);
        m_casterUsed.resize(index + 1, false);
    }
    
    m_casterUsed[index] = true;
    return index;
}

void LightingSystem::releaseShadowCaster(uint32_t casterId) {
    if (!isCasterIdValid(casterId) || !m_casterUsed[casterId]) return;
    
    m_casterUsed[casterId] = false;
    m_freeCasterIndices.push_back(casterId);
}

bool LightingSystem::isCasterIdValid(uint32_t casterId) const {
    return casterId < MAX_SHADOW_CASTERS;
}

float LightingSystem::calculateAttenuation(const Light& light, float distance) const {
    if (distance >= light.radius) return 0.0f;
    
    float normalizedDistance = distance / light.radius;
    
    switch (light.falloff) {
        case LightFalloff::Linear:
            return 1.0f - normalizedDistance;
            
        case LightFalloff::Quadratic:
            return 1.0f / (1.0f + 25.0f * normalizedDistance * normalizedDistance);
            
        case LightFalloff::Exponential:
            return std::exp(-4.0f * normalizedDistance);
            
        case LightFalloff::Custom:
            // TODO: Implement custom falloff curves
            return 1.0f - normalizedDistance;
            
        default:
            return 1.0f - normalizedDistance;
    }
}

float LightingSystem::calculateSpotlightFactor(const Light& light, const glm::vec3& lightToFragment) const {
    if (light.type != LightType::Spot) return 1.0f;
    
    glm::vec3 lightDir = glm::normalize(light.direction);
    glm::vec3 fragmentDir = glm::normalize(lightToFragment);
    
    float cosAngle = glm::dot(-fragmentDir, lightDir);
    
    if (cosAngle < light.outerCone) return 0.0f;
    
    if (cosAngle >= light.innerCone) return 1.0f;
    
    // Smooth transition between inner and outer cone
    float t = (cosAngle - light.outerCone) / (light.innerCone - light.outerCone);
    return t * t;  // Quadratic falloff for smoother edges
}

glm::vec3 LightingSystem::applyLightFalloff(const Light& light, const glm::vec3& lightColor, float distance) const {
    float attenuation = calculateAttenuation(light, distance);
    return lightColor * attenuation;
}

void LightingSystem::updateShadowMaps() {
    if (!m_environment.enableShadows) return;
    
    // Update shadow maps for lights that cast shadows
    for (uint32_t lightId : m_activeLightIndices) {
        if (lightId >= m_lights.size()) continue;
        
        const Light& light = m_lights[lightId];
        if (light.shadowMode != ShadowMode::None) {
            renderShadowMap(light);
        }
    }
}

void LightingSystem::renderShadowMap(const Light& light) {
    // TODO: Implement shadow map rendering
    // This would render the scene from the light's perspective
}

float LightingSystem::sampleShadowMap(const Light& light, const glm::vec3& worldPos) const {
    // TODO: Implement shadow map sampling
    return 1.0f;  // No shadow for now
}

void LightingSystem::performLightCulling() {
    if (!m_environment.enableLightCulling) return;
    
    std::vector<uint32_t> culledIndices;
    culledIndices.reserve(m_activeLightIndices.size());
    
    for (uint32_t lightId : m_activeLightIndices) {
        if (lightId >= m_lights.size()) continue;
        
        const Light& light = m_lights[lightId];
        
        // Distance culling
        float distance = glm::length(light.position - m_viewPosition);
        if (distance > m_environment.cullingDistance) {
            m_stats.culledLights++;
            continue;
        }
        
        // Frustum culling (simplified)
        // TODO: Implement proper frustum culling
        
        culledIndices.push_back(lightId);
    }
    
    // Limit to maximum active lights
    if (culledIndices.size() > m_environment.maxActiveLights) {
        // Sort by priority and keep the most important ones
        std::partial_sort(culledIndices.begin(), 
                          culledIndices.begin() + m_environment.maxActiveLights,
                          culledIndices.end(),
                          [this](uint32_t a, uint32_t b) {
                              return m_lights[a].priority > m_lights[b].priority;
                          });
        
        culledIndices.resize(m_environment.maxActiveLights);
    }
    
    m_activeLightIndices = std::move(culledIndices);
}

void LightingSystem::performLightSorting() {
    // Sort lights by priority (highest first)
    std::sort(m_activeLightIndices.begin(), m_activeLightIndices.end(),
              [this](uint32_t a, uint32_t b) {
                  return m_lights[a].priority > m_lights[b].priority;
              });
}

void LightingSystem::batchLightUpdates() {
    // TODO: Implement light update batching
    // Group lights with similar update frequencies together
}

void LightingSystem::updateLightsSIMD(std::span<Light> lights, float deltaTime) {
    // TODO: Implement SIMD-optimized light updates
    updateLightsScalar(lights, deltaTime);
}

void LightingSystem::updateLightsScalar(std::span<Light> lights, float deltaTime) {
    for (auto& light : lights) {
        if (!light.enabled || !light.dynamic) continue;
        
        // Update frame counter
        if (light.updateFrequency > 0) {
            light.frameCounter++;
            if (light.frameCounter % light.updateFrequency != 0) {
                continue;
            }
        }
        
        // Animation updates
        if (light.pulseSpeed > 0.0f) {
            lighting_utils::animateLightPulse(light, deltaTime);
        }
        
        if (light.rotationSpeed > 0.0f) {
            lighting_utils::animateLightRotation(light, deltaTime);
        }
        
        light.currentPhase += deltaTime;
    }
}

// ========================================
// Preset Configurations
// ========================================

LightConfig LightingSystem::createExplosionLightConfig(float intensity) {
    LightConfig config;
    config.type = LightType::Point;
    config.color = {1.0f, 0.7f, 0.3f};  // Orange-yellow
    config.intensity = intensity;
    config.radius = 150.0f * intensity;
    config.falloff = LightFalloff::Exponential;
    config.shadowMode = ShadowMode::None;  // Explosions don't cast shadows
    config.dynamic = true;
    config.priority = 200;  // High priority
    config.pulseSpeed = 10.0f;
    config.pulseAmount = 0.5f;
    return config;
}

LightConfig LightingSystem::createWeaponLightConfig(float intensity) {
    LightConfig config;
    config.type = LightType::Spot;
    config.color = {1.0f, 1.0f, 0.8f};  // Bright white-yellow
    config.intensity = intensity;
    config.radius = 100.0f;
    config.innerCone = 0.9f;   // Tight inner cone
    config.outerCone = 0.7f;   // Wider outer cone
    config.falloff = LightFalloff::Linear;
    config.shadowMode = ShadowMode::Hard;
    config.dynamic = true;
    config.priority = 150;
    return config;
}

LightConfig LightingSystem::createEngineLightConfig(float intensity) {
    LightConfig config;
    config.type = LightType::Spot;
    config.color = {0.4f, 0.6f, 1.0f};  // Blue engine glow
    config.intensity = intensity;
    config.radius = 50.0f;
    config.innerCone = 0.8f;
    config.outerCone = 0.5f;
    config.falloff = LightFalloff::Exponential;
    config.shadowMode = ShadowMode::None;
    config.dynamic = true;
    config.priority = 100;
    config.pulseSpeed = 2.0f;
    config.pulseAmount = 0.2f;
    return config;
}

LightConfig LightingSystem::createPowerupLightConfig(const glm::vec3& color, float intensity) {
    LightConfig config;
    config.type = LightType::Point;
    config.color = color;
    config.intensity = intensity;
    config.radius = 40.0f;
    config.falloff = LightFalloff::Exponential;
    config.shadowMode = ShadowMode::None;
    config.dynamic = true;
    config.priority = 120;
    config.pulseSpeed = 3.0f;
    config.pulseAmount = 0.3f;
    return config;
}

LightConfig LightingSystem::createShieldLightConfig(float intensity) {
    LightConfig config;
    config.type = LightType::Point;
    config.color = {0.2f, 0.8f, 1.0f};  // Cyan shield color
    config.intensity = intensity;
    config.radius = 30.0f;
    config.falloff = LightFalloff::Exponential;
    config.shadowMode = ShadowMode::None;
    config.dynamic = true;
    config.priority = 140;
    config.pulseSpeed = 8.0f;
    config.pulseAmount = 0.4f;
    return config;
}

LightConfig LightingSystem::createAmbientLightConfig(const glm::vec3& color, float intensity) {
    LightConfig config;
    config.type = LightType::Directional;
    config.color = color;
    config.intensity = intensity;
    config.ambientIntensity = intensity;
    config.radius = 10000.0f;  // Very large radius
    config.falloff = LightFalloff::Linear;
    config.shadowMode = ShadowMode::None;
    config.dynamic = false;  // Ambient lights are usually static
    config.priority = 50;     // Low priority
    return config;
}

// ========================================
// Utility Functions
// ========================================

namespace lighting_utils {

glm::vec3 kelvinToRGB(float kelvin) {
    float temp = kelvin / 100.0f;
    
    float red, green, blue;
    
    if (temp <= 66.0f) {
        red = 255.0f;
    } else {
        red = temp - 60.0f;
        red = 329.698727446f * std::pow(red, -0.1332047592f);
        red = std::clamp(red, 0.0f, 255.0f);
    }
    
    if (temp <= 66.0f) {
        green = temp;
        green = 99.4708025861f * std::log(green) - 161.1195681661f;
    } else {
        green = temp - 60.0f;
        green = 288.1221695283f * std::pow(green, -0.0755148492f);
    }
    green = std::clamp(green, 0.0f, 255.0f);
    
    if (temp >= 66.0f) {
        blue = 255.0f;
    } else if (temp >= 19.0f) {
        blue = temp - 10.0f;
        blue = 138.5177312231f * std::log(blue) - 305.0447927307f;
        blue = std::clamp(blue, 0.0f, 255.0f);
    } else {
        blue = 0.0f;
    }
    
    return glm::vec3(red / 255.0f, green / 255.0f, blue / 255.0f);
}

glm::vec3 hsvToRGB(const glm::vec3& hsv) {
    float h = hsv.x;
    float s = hsv.y;
    float v = hsv.z;
    
    float c = v * s;
    float x = c * (1.0f - std::abs(std::fmod(h / 60.0f, 2.0f) - 1.0f));
    float m = v - c;
    
    float r, g, b;
    
    if (h < 60.0f) {
        r = c; g = x; b = 0.0f;
    } else if (h < 120.0f) {
        r = x; g = c; b = 0.0f;
    } else if (h < 180.0f) {
        r = 0.0f; g = c; b = x;
    } else if (h < 240.0f) {
        r = 0.0f; g = x; b = c;
    } else if (h < 300.0f) {
        r = x; g = 0.0f; b = c;
    } else {
        r = c; g = 0.0f; b = x;
    }
    
    return glm::vec3(r + m, g + m, b + m);
}

glm::vec3 rgbToHSV(const glm::vec3& rgb) {
    float r = rgb.r;
    float g = rgb.g;
    float b = rgb.b;
    
    float maxVal = std::max({r, g, b});
    float minVal = std::min({r, g, b});
    float delta = maxVal - minVal;
    
    float h, s, v;
    
    v = maxVal;
    
    if (delta < 0.0001f) {
        h = 0.0f;
        s = 0.0f;
    } else {
        s = delta / maxVal;
        
        if (maxVal == r) {
            h = 60.0f * std::fmod((g - b) / delta, 6.0f);
        } else if (maxVal == g) {
            h = 60.0f * ((b - r) / delta + 2.0f);
        } else {
            h = 60.0f * ((r - g) / delta + 4.0f);
        }
        
        if (h < 0.0f) h += 360.0f;
    }
    
    return glm::vec3(h, s, v);
}

float calculateLuminance(const glm::vec3& color) {
    // Rec. 709 luminance coefficients
    return 0.2126f * color.r + 0.7152f * color.g + 0.0722f * color.b;
}

glm::vec3 toneMap(const glm::vec3& color) {
    // Simple Reinhard tone mapping
    return color / (color + glm::vec3(1.0f));
}

glm::vec3 gammaCorrect(const glm::vec3& color, float gamma) {
    return glm::pow(color, glm::vec3(1.0f / gamma));
}

void animateLightPulse(Light& light, float deltaTime) {
    light.currentPhase += light.pulseSpeed * deltaTime;
    float pulseFactor = 1.0f + light.pulseAmount * std::sin(light.currentPhase);
    light.intensity *= pulseFactor;
}

void animateLightRotation(Light& light, float deltaTime) {
    float angle = light.rotationSpeed * deltaTime;
    
    // Rotate direction vector around Y axis
    glm::mat4 rotation = glm::rotate(glm::mat4(1.0f), angle, glm::vec3(0.0f, 1.0f, 0.0f));
    light.direction = glm::vec3(rotation * glm::vec4(light.direction, 0.0f));
}

void animateLightFlicker(Light& light, float deltaTime, float frequency) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_real_distribution<float> dist(0.8f, 1.2f);
    
    light.currentPhase += frequency * deltaTime;
    if (light.currentPhase >= 1.0f) {
        light.currentPhase = 0.0f;
        light.intensity *= dist(gen);
    }
}

glm::mat4 calculateShadowMatrix(const Light& light, const glm::vec3& target, 
                                const glm::vec3& up) {
    glm::mat4 view = glm::lookAt(light.position, target, up);
    
    // Simple orthographic projection for directional lights
    glm::mat4 projection = glm::ortho(-50.0f, 50.0f, -50.0f, 50.0f, 1.0f, 200.0f);
    
    return projection * view;
}

glm::vec3 calculateShadowOffset(const glm::vec3& lightDir, const glm::vec3& normal, 
                               float bias) {
    float cosTheta = glm::dot(normal, -lightDir);
    float offset = bias / cosTheta;
    return normal * offset;
}

float calculateFresnel(const glm::vec3& viewDir, const glm::vec3& normal, float f0) {
    float cosTheta = std::max(glm::dot(viewDir, normal), 0.0f);
    return f0 + (1.0f - f0) * std::pow(1.0f - cosTheta, 5.0f);
}

glm::vec3 calculateSpecular(const glm::vec3& lightDir, const glm::vec3& viewDir,
                           const glm::vec3& normal, float roughness) {
    glm::vec3 halfwayDir = glm::normalize(lightDir + viewDir);
    float cosTheta = std::max(glm::dot(normal, halfwayDir), 0.0f);
    
    // GGX/Trowbridge-Reitz distribution
    float alpha = roughness * roughness;
    float alpha2 = alpha * alpha;
    float cosTheta2 = cosTheta * cosTheta;
    
    float denominator = cosTheta2 * (alpha2 - 1.0f) + 1.0f;
    float distribution = alpha2 / (3.14159f * denominator * denominator);
    
    return glm::vec3(distribution);
}

glm::vec3 calculateDiffuse(const glm::vec3& lightColor, const glm::vec3& albedo,
                           const glm::vec3& normal, const glm::vec3& lightDir) {
    float cosTheta = std::max(glm::dot(normal, lightDir), 0.0f);
    return lightColor * albedo * cosTheta;
}

} // namespace lighting_utils

// ========================================
// Singleton Implementation
// ========================================

std::unique_ptr<LightingSystem> LightingSystemManager::s_instance = nullptr;
std::mutex LightingSystemManager::s_mutex;

LightingSystem& LightingSystemManager::getInstance() {
    std::lock_guard<std::mutex> lock(s_mutex);
    if (!s_instance) {
        s_instance = std::make_unique<LightingSystem>();
    }
    return *s_instance;
}

void LightingSystemManager::initialize() {
    std::lock_guard<std::mutex> lock(s_mutex);
    if (!s_instance) {
        s_instance = std::make_unique<LightingSystem>();
    }
    s_instance->initialize();
}

void LightingSystemManager::shutdown() {
    std::lock_guard<std::mutex> lock(s_mutex);
    s_instance.reset();
}

// ========================================
// Convenience Functions
// ========================================

uint32_t createExplosionLight(float x, float y, float z, float intensity) {
    return LightingSystemManager::getInstance().createExplosionLight({x, y, z}, intensity);
}

uint32_t createWeaponLight(float x, float y, float z, float dirX, float dirY, float dirZ, float intensity) {
    return LightingSystemManager::getInstance().createWeaponLight({x, y, z}, {dirX, dirY, dirZ}, intensity);
}

uint32_t createEngineLight(float x, float y, float z, float dirX, float dirY, float dirZ, float intensity) {
    return LightingSystemManager::getInstance().createEngineLight({x, y, z}, {dirX, dirY, dirZ}, intensity);
}

uint32_t createPowerupLight(float x, float y, float z, float r, float g, float b, float intensity) {
    return LightingSystemManager::getInstance().createPowerupLight({x, y, z}, {r, g, b}, intensity);
}

uint32_t createShieldLight(float x, float y, float z, float intensity) {
    return LightingSystemManager::getInstance().createShieldLight({x, y, z}, intensity);
}

uint32_t createAmbientLight(float r, float g, float b, float intensity) {
    return LightingSystemManager::getInstance().createAmbientLight({r, g, b}, intensity);
}

void updateAllLights(float deltaTime) {
    auto& system = LightingSystemManager::getInstance();
    if (core::g_features.useMultithreading && core::g_features.useJobSystem) {
        system.updateParallel(deltaTime);
    } else {
        system.update(deltaTime);
    }
}

void renderAllLights() {
    LightingSystemManager::getInstance().renderLights();
}

void applyLightingToSprites() {
    // This would be called during sprite rendering
    // The actual application happens in the sprite manager
}

void setLightingQuality(uint8_t level) {
    LightingSystemManager::getInstance().setQualityLevel(level);
}

void setAmbientLighting(float r, float g, float b, float intensity) {
    auto& system = LightingSystemManager::getInstance();
    auto env = system.getEnvironment();
    env.ambientColor = {r, g, b};
    env.ambientIntensity = intensity;
    system.setEnvironment(env);
}

void setSunLighting(float dirX, float dirY, float dirZ, float r, float g, float b, float intensity) {
    auto& system = LightingSystemManager::getInstance();
    auto env = system.getEnvironment();
    env.sunDirection = glm::normalize(glm::vec3(dirX, dirY, dirZ));
    env.sunColor = {r, g, b};
    env.sunIntensity = intensity;
    system.setEnvironment(env);
}

} // namespace tyrian::graphics