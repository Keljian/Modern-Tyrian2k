#include "particle_system.h"
#include "sprite_manager.h"
#include "../core/feature_flags.h"
#include "../threading/job_system.h"
#include <algorithm>
#include <random>
#include <cmath>
#include <cstring>
#include <immintrin.h>  // For SIMD intrinsics

namespace tyrian::graphics {

// ========================================
// ParticleEmitter Implementation
// ========================================

ParticleEmitter::ParticleEmitter(const ParticleEmitterConfig& config)
    : m_config(config) {
    m_particleIndices.reserve(config.burstCount);
}

void ParticleEmitter::emit(uint16_t count) {
    if (!m_alive || m_paused) return;
    
    auto& particleSystem = ParticleSystemManager::getInstance();
    
    for (uint16_t i = 0; i < count; ++i) {
        uint32_t particleIndex = particleSystem.allocateParticle();
        if (particleIndex == UINT32_MAX) break;  // Pool full
        
        m_particleIndices.push_back(particleIndex);
        
        // Initialize particle through system
        Particle& particle = particleSystem.m_particles[particleIndex];
        initializeParticle(particle);
        particle.alive = true;
    }
    
    m_activeParticleCount = static_cast<uint16_t>(m_particleIndices.size());
}

void ParticleEmitter::burst() {
    emit(m_config.burstCount);
}

void ParticleEmitter::start() {
    m_active = true;
    m_paused = false;
    m_emissionTimer = 0.0f;
    m_lifetime = 0.0f;
    
    if (m_config.burstCount > 0) {
        burst();
    }
}

void ParticleEmitter::stop() {
    m_active = false;
}

void ParticleEmitter::pause() {
    m_paused = true;
}

void ParticleEmitter::resume() {
    m_paused = false;
}

void ParticleEmitter::update(float deltaTime) {
    if (!m_alive) return;
    
    // Update emitter lifetime
    if (m_config.emissionDuration > 0.0f) {
        m_lifetime += deltaTime;
        if (m_lifetime >= m_config.emissionDuration) {
            if (m_config.loop) {
                m_lifetime = 0.0f;
            } else {
                stop();
            }
        }
    }
    
    // Handle continuous emission
    if (m_active && !m_paused && m_config.emissionRate > 0) {
        m_emissionTimer += deltaTime;
        float emissionInterval = 1.0f / static_cast<float>(m_config.emissionRate);
        
        while (m_emissionTimer >= emissionInterval) {
            emit(1);
            m_emissionTimer -= emissionInterval;
        }
    }
    
    // Update particles
    auto& particleSystem = ParticleSystemManager::getInstance();
    
    // Remove dead particles
    auto it = m_particleIndices.begin();
    while (it != m_particleIndices.end()) {
        uint32_t index = *it;
        if (!particleSystem.isParticleIndexValid(index)) {
            it = m_particleIndices.erase(it);
            continue;
        }
        
        Particle& particle = particleSystem.m_particles[index];
        if (!particle.alive) {
            particleSystem.releaseParticle(index);
            it = m_particleIndices.erase(it);
            continue;
        }
        
        updateParticlePhysics(particle, deltaTime);
        updateParticleAnimation(particle, deltaTime);
        
        ++it;
    }
    
    m_activeParticleCount = static_cast<uint16_t>(m_particleIndices.size());
    
    // Kill emitter if no particles and not active
    if (m_particleIndices.empty() && !m_active) {
        m_alive = false;
    }
}

void ParticleEmitter::updateParticles(float deltaTime, std::span<Particle> particles) {
    for (auto& particle : particles) {
        if (!particle.alive) continue;
        
        updateParticlePhysics(particle, deltaTime);
        updateParticleAnimation(particle, deltaTime);
    }
}

void ParticleEmitter::setConfig(const ParticleEmitterConfig& config) {
    m_config = config;
    m_particleIndices.reserve(config.burstCount);
}

uint32_t ParticleEmitter::allocateParticle() {
    return ParticleSystemManager::getInstance().allocateParticle();
}

void ParticleEmitter::releaseParticle(uint32_t index) {
    ParticleSystemManager::getInstance().releaseParticle(index);
}

void ParticleEmitter::initializeParticle(Particle& particle) {
    using namespace particle_utils;
    
    // Position
    particle.position = m_config.position + 
        glm::vec2(randomRange(-m_config.positionVariance.x, m_config.positionVariance.x),
                  randomRange(-m_config.positionVariance.y, m_config.positionVariance.y));
    
    // Velocity
    float speed = randomRange(m_config.speed - m_config.speedVariance, 
                             m_config.speed + m_config.speedVariance);
    glm::vec2 direction = randomDirection();
    if (glm::length(m_config.velocity) > 0.0f) {
        direction = glm::normalize(m_config.velocity);
    }
    
    particle.velocity = direction * speed + 
        glm::vec2(randomRange(-m_config.velocityVariance.x, m_config.velocityVariance.x),
                  randomRange(-m_config.velocityVariance.y, m_config.velocityVariance.y));
    
    // Acceleration (gravity)
    particle.acceleration = m_config.gravity;
    
    // Visual properties
    particle.color = m_config.startColor;
    particle.size = m_config.startSize;
    particle.rotation = 0.0f;
    particle.rotationSpeed = randomRange(m_config.rotationSpeed - m_config.rotationSpeedVariance,
                                        m_config.rotationSpeed + m_config.rotationSpeedVariance);
    
    // Lifetime
    particle.lifetime = 0.0f;
    particle.maxLifetime = randomRange(m_config.minLifetime, m_config.maxLifetime);
    
    // Animation
    particle.frame = 0;
    particle.frameCount = m_config.frameCount;
    
    // Properties
    particle.type = m_config.type;
    particle.blendMode = m_config.blendMode;
    particle.textureId = m_config.textureId;
    particle.alive = true;
}

void ParticleEmitter::updateParticlePhysics(Particle& particle, float deltaTime) {
    using namespace particle_utils;
    
    // Update velocity and position
    particle.velocity += particle.acceleration * deltaTime;
    particle.velocity *= m_config.damping;
    particle.position += particle.velocity * deltaTime;
    
    // Update rotation
    particle.rotation += particle.rotationSpeed * deltaTime;
    
    // Update lifetime
    particle.lifetime += deltaTime;
    if (particle.lifetime >= particle.maxLifetime) {
        particle.alive = false;
        return;
    }
    
    // Interpolate visual properties
    float t = particle.lifetime / particle.maxLifetime;
    particle.color = particle_utils::lerpColor(m_config.startColor, m_config.endColor, t);
    particle.size = particle_utils::lerpVector(m_config.startSize, m_config.endSize, t);
}

void ParticleEmitter::updateParticleAnimation(Particle& particle, float deltaTime) {
    if (!m_config.animated || particle.frameCount <= 1) return;
    
    particle.frame = static_cast<uint8_t>((particle.lifetime * m_config.frameRate) % particle.frameCount);
}

// ========================================
// ParticleSystem Implementation
// ========================================

ParticleSystem::ParticleSystem()
    : m_maxParticles(MAX_PARTICLES) {
    m_emitters = std::make_unique<ParticleEmitter[]>(MAX_EMITTERS);
    m_emitterUsed.resize(MAX_EMITTERS, false);
}

ParticleSystem::~ParticleSystem() {
    shutdown();
}

bool ParticleSystem::initialize() {
    if (m_initialized) return true;
    
    // Initialize particle pool
    m_particles.resize(m_maxParticles);
    m_freeIndices.reserve(m_maxParticles);
    
    for (size_t i = 0; i < m_maxParticles; ++i) {
        m_freeIndices.push_back(static_cast<uint32_t>(i));
        m_particles[i] = Particle{};  // Zero-initialize
    }
    
    // Get system dependencies
    m_spriteManager = &SpriteManagerManager::getInstance();
    
    if (core::g_features.useJobSystem) {
        m_jobSystem = &threading::JobSystemManager::getInstance();
        m_multithreading = true;
    }
    
    // Initialize GPU resources if available
    if (core::g_features.useVulkanRenderer && core::g_features.useGPUCompute) {
        m_gpuAcceleration = initializeGPU();
    }
    
    // Apply initial quality settings
    setQualityLevel(m_qualityLevel);
    
    m_initialized = true;
    return true;
}

void ParticleSystem::shutdown() {
    if (!m_initialized) return;
    
    // Cleanup GPU resources
    if (m_gpu.initialized) {
        shutdownGPU();
    }
    
    // Clear all emitters
    for (size_t i = 0; i < MAX_EMITTERS; ++i) {
        if (m_emitterUsed[i]) {
            releaseEmitter(static_cast<uint32_t>(i));
        }
    }
    
    // Clear particles
    m_particles.clear();
    m_freeIndices.clear();
    m_emitterUsed.clear();
    
    m_initialized = false;
}

uint32_t ParticleSystem::createEmitter(const ParticleEmitterConfig& config) {
    uint32_t emitterId = allocateEmitter();
    if (emitterId == UINT32_MAX) return UINT32_MAX;
    
    // Create emitter in place
    new (&m_emitters[emitterId]) ParticleEmitter(config);
    m_emitterUsed[emitterId] = true;
    
    return emitterId;
}

void ParticleSystem::destroyEmitter(uint32_t emitterId) {
    if (!isParticleIndexValid(emitterId) || !m_emitterUsed[emitterId]) return;
    
    releaseEmitter(emitterId);
}

ParticleEmitter* ParticleSystem::getEmitter(uint32_t emitterId) {
    if (!isParticleIndexValid(emitterId) || !m_emitterUsed[emitterId]) return nullptr;
    
    return &m_emitters[emitterId];
}

const ParticleEmitter* ParticleSystem::getEmitter(uint32_t emitterId) const {
    if (!isParticleIndexValid(emitterId) || !m_emitterUsed[emitterId]) return nullptr;
    
    return &m_emitters[emitterId];
}

uint32_t ParticleSystem::createExplosion(const glm::vec2& position, float size) {
    auto config = createExplosionConfig(size);
    config.position = position;
    return createEmitter(config);
}

uint32_t ParticleSystem::createSmokeTrail(const glm::vec2& position, const glm::vec2& direction) {
    auto config = createSmokeConfig();
    config.position = position;
    config.velocity = direction * 50.0f;
    return createEmitter(config);
}

uint32_t ParticleSystem::createEngineExhaust(const glm::vec2& position, const glm::vec2& direction) {
    auto config = createEngineConfig();
    config.position = position;
    config.velocity = -direction * 100.0f;  // Opposite to ship direction
    return createEmitter(config);
}

uint32_t ParticleSystem::createWeaponTrail(const glm::vec2& start, const glm::vec2& end) {
    auto config = createWeaponConfig();
    config.position = start;
    config.velocity = glm::normalize(end - start) * 200.0f;
    return createEmitter(config);
}

uint32_t ParticleSystem::createHitSparks(const glm::vec2& position, const glm::vec2& normal) {
    auto config = createHitSparkConfig();
    config.position = position;
    config.velocity = normal * 150.0f;
    return createEmitter(config);
}

uint32_t ParticleSystem::createPowerupGlow(const glm::vec2& position) {
    auto config = createPowerupConfig();
    config.position = position;
    return createEmitter(config);
}

uint32_t ParticleSystem::createShieldHit(const glm::vec2& position, const glm::vec2& direction) {
    auto config = createShieldConfig();
    config.position = position;
    config.velocity = direction * 100.0f;
    return createEmitter(config);
}

void ParticleSystem::update(float deltaTime) {
    if (!m_initialized) return;
    
    auto startTime = std::chrono::high_resolution_clock::now();
    
    // Update all emitters
    size_t activeEmitters = 0;
    for (size_t i = 0; i < MAX_EMITTERS; ++i) {
        if (m_emitterUsed[i]) {
            m_emitters[i].update(deltaTime);
            if (m_emitters[i].isAlive()) {
                activeEmitters++;
            } else {
                releaseEmitter(static_cast<uint32_t>(i));
            }
        }
    }
    
    // Update statistics
    m_stats.activeEmitters = activeEmitters;
    m_stats.activeParticles = 0;
    for (const auto& particle : m_particles) {
        if (particle.alive) m_stats.activeParticles++;
    }
    
    auto endTime = std::chrono::high_resolution_clock::now();
    m_stats.updateTime = std::chrono::duration<float, std::milli>(endTime - startTime).count();
}

void ParticleSystem::updateParallel(float deltaTime) {
    if (!m_initialized || !m_multithreading) {
        update(deltaTime);
        return;
    }
    
    auto startTime = std::chrono::high_resolution_clock::now();
    
    // Collect active emitters
    std::vector<uint32_t> activeEmitterIds;
    for (size_t i = 0; i < MAX_EMITTERS; ++i) {
        if (m_emitterUsed[i]) {
            activeEmitterIds.push_back(static_cast<uint32_t>(i));
        }
    }
    
    // Update emitters in parallel
    m_jobSystem->parallelFor(size_t{0}, activeEmitterIds.size(), [&](size_t index) {
        uint32_t emitterId = activeEmitterIds[index];
        m_emitters[emitterId].update(deltaTime);
    });
    
    // Clean up dead emitters
    for (uint32_t emitterId : activeEmitterIds) {
        if (!m_emitters[emitterId].isAlive()) {
            releaseEmitter(emitterId);
        }
    }
    
    // Update statistics
    m_stats.activeEmitters = 0;
    for (size_t i = 0; i < MAX_EMITTERS; ++i) {
        if (m_emitterUsed[i]) m_stats.activeEmitters++;
    }
    
    m_stats.activeParticles = 0;
    for (const auto& particle : m_particles) {
        if (particle.alive) m_stats.activeParticles++;
    }
    
    auto endTime = std::chrono::high_resolution_clock::now();
    m_stats.updateTime = std::chrono::duration<float, std::milli>(endTime - startTime).count();
}

void ParticleSystem::render() {
    if (!m_initialized) return;
    
    auto startTime = std::chrono::high_resolution_clock::now();
    
    if (m_gpuAcceleration && m_gpu.initialized) {
        renderGPUParticles();
    } else {
        renderCPUParticles();
    }
    
    auto endTime = std::chrono::high_resolution_clock::now();
    m_stats.renderTime = std::chrono::duration<float, std::milli>(endTime - startTime).count();
}

void ParticleSystem::renderBatched() {
    // Sort particles by texture and blend mode for optimal batching
    std::vector<const Particle*> activeParticles;
    activeParticles.reserve(m_stats.activeParticles);
    
    for (const auto& particle : m_particles) {
        if (particle.alive) {
            activeParticles.push_back(&particle);
        }
    }
    
    // Sort by texture ID, then blend mode
    std::sort(activeParticles.begin(), activeParticles.end(), 
        [](const Particle* a, const Particle* b) {
            if (a->textureId != b->textureId) return a->textureId < b->textureId;
            return static_cast<uint8_t>(a->blendMode) < static_cast<uint8_t>(b->blendMode);
        });
    
    // Render in batches
    m_spriteManager->beginBatch();
    
    uint32_t currentTexture = 0;
    ParticleBlendMode currentBlendMode = ParticleBlendMode::Additive;
    
    for (const Particle* particle : activeParticles) {
        if (particle->textureId != currentTexture || particle->blendMode != currentBlendMode) {
            // Flush current batch and start new one
            m_spriteManager->endBatch();
            m_spriteManager->beginBatch();
            currentTexture = particle->textureId;
            currentBlendMode = particle->blendMode;
        }
        
        // Create sprite from particle
        Sprite sprite;
        sprite.textureId = particle->textureId;
        sprite.x = particle->position.x;
        sprite.y = particle->position.y;
        sprite.width = particle->size.x;
        sprite.height = particle->size.y;
        sprite.rotation = particle->rotation;
        sprite.alpha = static_cast<uint8_t>(particle->color.a * 255.0f);
        
        m_spriteManager->submitToBatch(sprite);
    }
    
    m_spriteManager->endBatch();
}

void ParticleSystem::renderGPU() {
    if (!m_gpu.initialized) {
        renderCPUParticles();
        return;
    }
    
    // Update GPU buffer with particle data
    updateGPUBuffer();
    
    // Dispatch compute shader for particle updates (if enabled)
    if (core::g_features.useGPUCompute) {
        // TODO: Implement compute shader dispatch
    }
    
    // Render particles with instanced drawing
    // TODO: Implement GPU instanced rendering
}

void ParticleSystem::setQualityLevel(uint8_t level) {
    m_qualityLevel = std::min(level, static_cast<uint8_t>(5));
    
    // Adjust particle counts based on quality
    switch (m_qualityLevel) {
        case 0:  // Very Low
            setMaxParticles(1024);
            break;
        case 1:  // Low
            setMaxParticles(2048);
            break;
        case 2:  // Medium
            setMaxParticles(4096);
            break;
        case 3:  // High (default)
            setMaxParticles(8192);
            break;
        case 4:  // Very High
            setMaxParticles(16384);
            break;
        case 5:  // Ultra
            setMaxParticles(32768);
            break;
    }
}

void ParticleSystem::setMaxParticles(size_t maxParticles) {
    if (maxParticles == m_maxParticles) return;
    
    size_t newMax = std::min(maxParticles, static_cast<size_t>(65536));
    
    // Don't reduce below current active particles
    size_t activeCount = 0;
    for (const auto& particle : m_particles) {
        if (particle.alive) activeCount++;
    }
    
    if (newMax < activeCount) {
        return;  // Can't reduce below active particles
    }
    
    // Resize particle array
    m_particles.resize(newMax);
    
    // Update free indices
    if (newMax > m_maxParticles) {
        for (size_t i = m_maxParticles; i < newMax; ++i) {
            m_freeIndices.push_back(static_cast<uint32_t>(i));
            m_particles[i] = Particle{};
        }
    }
    
    m_maxParticles = newMax;
}

void ParticleSystem::resetStatistics() {
    m_stats = Statistics{};
}

void ParticleSystem::defragment() {
    // Move all alive particles to the front of the array
    size_t writeIndex = 0;
    
    for (size_t readIndex = 0; readIndex < m_maxParticles; ++readIndex) {
        if (m_particles[readIndex].alive) {
            if (readIndex != writeIndex) {
                m_particles[writeIndex] = m_particles[readIndex];
                m_particles[readIndex] = Particle{};
            }
            writeIndex++;
        }
    }
    
    // Rebuild free indices
    m_freeIndices.clear();
    for (size_t i = writeIndex; i < m_maxParticles; ++i) {
        m_freeIndices.push_back(static_cast<uint32_t>(i));
    }
}

void ParticleSystem::cleanup() {
    // Remove dead emitters and particles
    for (size_t i = 0; i < MAX_EMITTERS; ++i) {
        if (m_emitterUsed[i] && !m_emitters[i].isAlive()) {
            releaseEmitter(static_cast<uint32_t>(i));
        }
    }
    
    defragment();
}

void ParticleSystem::setSpriteManager(SpriteManager* spriteManager) {
    m_spriteManager = spriteManager;
}

void ParticleSystem::setJobSystem(threading::JobSystem* jobSystem) {
    m_jobSystem = jobSystem;
    m_multithreading = (jobSystem != nullptr);
}

void ParticleSystem::applyFeatureFlags(const core::FeatureFlags& features) {
    m_gpuAcceleration = features.useVulkanRenderer && features.useGPUCompute;
    m_multithreading = features.useMultithreading && features.useJobSystem;
    
    if (m_gpuAcceleration && !m_gpu.initialized) {
        initializeGPU();
    } else if (!m_gpuAcceleration && m_gpu.initialized) {
        shutdownGPU();
    }
}

bool ParticleSystem::initializeGPU() {
    // TODO: Implement GPU resource initialization
    // This would involve creating:
    // - Vertex buffer for particle instances
    // - Texture array for particle textures
    // - Compute shader for particle updates
    // - Vertex/fragment shaders for rendering
    // - Pipeline object
    
    m_gpu.initialized = false;  // Set to true when implemented
    return m_gpu.initialized;
}

void ParticleSystem::shutdownGPU() {
    if (!m_gpu.initialized) return;
    
    // TODO: Clean up GPU resources
    m_gpu.initialized = false;
}

void ParticleSystem::updateGPUBuffer() {
    if (!m_gpu.initialized) return;
    
    // TODO: Update GPU buffer with particle data
}

void ParticleSystem::renderGPUParticles() {
    if (!m_gpu.initialized) return;
    
    // TODO: Implement GPU particle rendering
}

void ParticleSystem::renderCPUParticles() {
    renderBatched();
}

uint32_t ParticleSystem::allocateParticle() {
    if (m_freeIndices.empty()) return UINT32_MAX;
    
    uint32_t index = m_freeIndices.back();
    m_freeIndices.pop_back();
    
    m_stats.allocatedParticles++;
    return index;
}

void ParticleSystem::releaseParticle(uint32_t index) {
    if (!isParticleIndexValid(index)) return;
    
    m_particles[index].alive = false;
    m_freeIndices.push_back(index);
    
    if (m_stats.allocatedParticles > 0) {
        m_stats.allocatedParticles--;
    }
}

bool ParticleSystem::isParticleIndexValid(uint32_t index) const {
    return index < m_maxParticles;
}

uint32_t ParticleSystem::allocateEmitter() {
    for (size_t i = 0; i < MAX_EMITTERS; ++i) {
        if (!m_emitterUsed[i]) {
            return static_cast<uint32_t>(i);
        }
    }
    return UINT32_MAX;
}

void ParticleSystem::releaseEmitter(uint32_t emitterId) {
    if (!isParticleIndexValid(emitterId) || !m_emitterUsed[emitterId]) return;
    
    // Release all particles owned by this emitter
    auto& emitter = m_emitters[emitterId];
    for (uint32_t particleIndex : emitter.m_particleIndices) {
        releaseParticle(particleIndex);
    }
    
    // Destroy emitter
    emitter.~ParticleEmitter();
    m_emitterUsed[emitterId] = false;
}

void ParticleSystem::cullDistantParticles() {
    // TODO: Implement distance-based culling
}

void ParticleSystem::sortParticlesByDepth() {
    // TODO: Implement depth sorting
}

void ParticleSystem::batchSimilarParticles() {
    // TODO: Implement particle batching
}

void ParticleSystem::updateParticlesSIMD(std::span<Particle> particles, float deltaTime) {
    // TODO: Implement SIMD-optimized particle update
    updateParticlesScalar(particles, deltaTime);
}

void ParticleSystem::updateParticlesScalar(std::span<Particle> particles, float deltaTime) {
    for (auto& particle : particles) {
        if (!particle.alive) continue;
        
        // Update physics
        particle.velocity += particle.acceleration * deltaTime;
        particle.position += particle.velocity * deltaTime;
        particle.rotation += particle.rotationSpeed * deltaTime;
        
        // Update lifetime
        particle.lifetime += deltaTime;
        if (particle.lifetime >= particle.maxLifetime) {
            particle.alive = false;
        }
    }
}

// ========================================
// Preset Configurations
// ========================================

ParticleEmitterConfig ParticleSystem::createExplosionConfig(float size) {
    ParticleEmitterConfig config;
    config.type = ParticleType::Explosion;
    config.burstCount = static_cast<uint16_t>(20 * size);
    config.startColor = {1.0f, 0.8f, 0.2f, 1.0f};
    config.endColor = {1.0f, 0.2f, 0.0f, 0.0f};
    config.startSize = {size * 8.0f, size * 8.0f};
    config.endSize = {size * 2.0f, size * 2.0f};
    config.speed = 150.0f * size;
    config.speedVariance = 100.0f * size;
    config.minLifetime = 0.3f;
    config.maxLifetime = 0.8f;
    config.gravity = {0.0f, 50.0f};
    config.damping = 0.95f;
    config.blendMode = ParticleBlendMode::Additive;
    return config;
}

ParticleEmitterConfig ParticleSystem::createSmokeConfig() {
    ParticleEmitterConfig config;
    config.type = ParticleType::Smoke;
    config.emissionRate = 30;
    config.startColor = {0.5f, 0.5f, 0.5f, 0.6f};
    config.endColor = {0.2f, 0.2f, 0.2f, 0.0f};
    config.startSize = {4.0f, 4.0f};
    config.endSize = {16.0f, 16.0f};
    config.speed = 20.0f;
    config.speedVariance = 10.0f;
    config.minLifetime = 1.0f;
    config.maxLifetime = 2.5f;
    config.gravity = {0.0f, -10.0f};
    config.damping = 0.98f;
    config.blendMode = ParticleBlendMode::Alpha;
    return config;
}

ParticleEmitterConfig ParticleSystem::createSparkConfig() {
    ParticleEmitterConfig config;
    config.type = ParticleType::Spark;
    config.burstCount = 15;
    config.startColor = {1.0f, 1.0f, 0.8f, 1.0f};
    config.endColor = {1.0f, 0.4f, 0.0f, 0.0f};
    config.startSize = {2.0f, 2.0f};
    config.endSize = {1.0f, 1.0f};
    config.speed = 200.0f;
    config.speedVariance = 150.0f;
    config.minLifetime = 0.2f;
    config.maxLifetime = 0.5f;
    config.gravity = {0.0f, 200.0f};
    config.damping = 0.92f;
    config.blendMode = ParticleBlendMode::Additive;
    return config;
}

ParticleEmitterConfig ParticleSystem::createTrailConfig() {
    ParticleEmitterConfig config;
    config.type = ParticleType::Trail;
    config.emissionRate = 50;
    config.startColor = {0.8f, 0.8f, 1.0f, 0.8f};
    config.endColor = {0.4f, 0.4f, 0.8f, 0.0f};
    config.startSize = {3.0f, 3.0f};
    config.endSize = {1.0f, 1.0f};
    config.speed = 10.0f;
    config.speedVariance = 5.0f;
    config.minLifetime = 0.1f;
    config.maxLifetime = 0.3f;
    config.gravity = {0.0f, 0.0f};
    config.damping = 0.95f;
    config.blendMode = ParticleBlendMode::Additive;
    return config;
}

ParticleEmitterConfig ParticleSystem::createEngineConfig() {
    ParticleEmitterConfig config;
    config.type = ParticleType::EngineExhaust;
    config.emissionRate = 40;
    config.startColor = {0.4f, 0.6f, 1.0f, 0.9f};
    config.endColor = {0.1f, 0.2f, 0.4f, 0.0f};
    config.startSize = {3.0f, 3.0f};
    config.endSize = {8.0f, 8.0f};
    config.speed = 80.0f;
    config.speedVariance = 30.0f;
    config.minLifetime = 0.2f;
    config.maxLifetime = 0.6f;
    config.gravity = {0.0f, 0.0f};
    config.damping = 0.96f;
    config.blendMode = ParticleBlendMode::Additive;
    return config;
}

ParticleEmitterConfig ParticleSystem::createWeaponConfig() {
    ParticleEmitterConfig config;
    config.type = ParticleType::WeaponGlow;
    config.emissionRate = 60;
    config.startColor = {1.0f, 1.0f, 0.2f, 1.0f};
    config.endColor = {1.0f, 0.8f, 0.0f, 0.0f};
    config.startSize = {2.0f, 2.0f};
    config.endSize = {1.0f, 1.0f};
    config.speed = 5.0f;
    config.speedVariance = 2.0f;
    config.minLifetime = 0.05f;
    config.maxLifetime = 0.15f;
    config.gravity = {0.0f, 0.0f};
    config.damping = 0.98f;
    config.blendMode = ParticleBlendMode::Additive;
    return config;
}

ParticleEmitterConfig ParticleSystem::createHitSparkConfig() {
    ParticleEmitterConfig config;
    config.type = ParticleType::HitSpark;
    config.burstCount = 8;
    config.startColor = {1.0f, 1.0f, 1.0f, 1.0f};
    config.endColor = {0.8f, 0.8f, 1.0f, 0.0f};
    config.startSize = {2.0f, 2.0f};
    config.endSize = {0.5f, 0.5f};
    config.speed = 120.0f;
    config.speedVariance = 80.0f;
    config.minLifetime = 0.1f;
    config.maxLifetime = 0.3f;
    config.gravity = {0.0f, 0.0f};
    config.damping = 0.9f;
    config.blendMode = ParticleBlendMode::Additive;
    return config;
}

ParticleEmitterConfig ParticleSystem::createPowerupConfig() {
    ParticleEmitterConfig config;
    config.type = ParticleType::PowerupGlow;
    config.emissionRate = 20;
    config.startColor = {0.2f, 1.0f, 0.2f, 0.8f};
    config.endColor = {0.0f, 0.4f, 0.0f, 0.0f};
    config.startSize = {4.0f, 4.0f};
    config.endSize = {8.0f, 8.0f};
    config.speed = 15.0f;
    config.speedVariance = 10.0f;
    config.minLifetime = 0.5f;
    config.maxLifetime = 1.0f;
    config.gravity = {0.0f, 0.0f};
    config.damping = 0.98f;
    config.blendMode = ParticleBlendMode::Additive;
    config.loop = true;
    return config;
}

ParticleEmitterConfig ParticleSystem::createShieldConfig() {
    ParticleEmitterConfig config;
    config.type = ParticleType::ShieldHit;
    config.burstCount = 12;
    config.startColor = {0.2f, 0.8f, 1.0f, 1.0f};
    config.endColor = {0.0f, 0.2f, 0.4f, 0.0f};
    config.startSize = {3.0f, 3.0f};
    config.endSize = {1.0f, 1.0f};
    config.speed = 100.0f;
    config.speedVariance = 50.0f;
    config.minLifetime = 0.2f;
    config.maxLifetime = 0.4f;
    config.gravity = {0.0f, 0.0f};
    config.damping = 0.93f;
    config.blendMode = ParticleBlendMode::Additive;
    return config;
}

// ========================================
// Utility Functions
// ========================================

namespace particle_utils {

glm::vec2 randomDirection() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_real_distribution<float> dist(0.0f, 2.0f * 3.14159265359f);
    
    float angle = dist(gen);
    return glm::vec2(std::cos(angle), std::sin(angle));
}

glm::vec2 randomDirection(float minAngle, float maxAngle) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_real_distribution<float> dist(minAngle, maxAngle);
    
    float angle = dist(gen);
    return glm::vec2(std::cos(angle), std::sin(angle));
}

float randomRange(float min, float max) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_real_distribution<float> dist(0.0f, 1.0f);
    
    return min + (max - min) * dist(gen);
}

glm::vec4 lerpColor(const glm::vec4& a, const glm::vec4& b, float t) {
    return glm::mix(a, b, t);
}

glm::vec2 lerpVector(const glm::vec2& a, const glm::vec2& b, float t) {
    return glm::mix(a, b, t);
}

void applyGravity(Particle& particle, const glm::vec2& gravity, float deltaTime) {
    particle.velocity += gravity * deltaTime;
}

void applyDamping(Particle& particle, float damping) {
    particle.velocity *= damping;
}

void updatePosition(Particle& particle, float deltaTime) {
    particle.position += particle.velocity * deltaTime;
}

bool checkParticleCollision(const Particle& a, const Particle& b) {
    glm::vec2 diff = a.position - b.position;
    float distanceSq = glm::dot(diff, diff);
    float minDistance = (a.size.x + b.size.x) * 0.5f;
    return distanceSq < (minDistance * minDistance);
}

void resolveParticleCollision(Particle& a, Particle& b) {
    glm::vec2 diff = a.position - b.position;
    float distance = glm::length(diff);
    
    if (distance < 0.001f) return;  // Particles at same position
    
    glm::vec2 normal = diff / distance;
    
    // Separate particles
    float overlap = (a.size.x + b.size.x) * 0.5f - distance;
    if (overlap > 0) {
        a.position += normal * (overlap * 0.5f);
        b.position -= normal * (overlap * 0.5f);
    }
    
    // Exchange velocities (simplified elastic collision)
    glm::vec2 relativeVelocity = a.velocity - b.velocity;
    float velocityAlongNormal = glm::dot(relativeVelocity, normal);
    
    if (velocityAlongNormal > 0) return;  // Moving apart
    
    // Apply impulse
    float restitution = 0.8f;  // Bounciness
    float impulse = 2.0f * velocityAlongNormal / 2.0f;  // Equal mass assumption
    
    a.velocity -= impulse * normal * restitution;
    b.velocity += impulse * normal * restitution;
}

} // namespace particle_utils

// ========================================
// Singleton Implementation
// ========================================

std::unique_ptr<ParticleSystem> ParticleSystemManager::s_instance = nullptr;
std::mutex ParticleSystemManager::s_mutex;

ParticleSystem& ParticleSystemManager::getInstance() {
    std::lock_guard<std::mutex> lock(s_mutex);
    if (!s_instance) {
        s_instance = std::make_unique<ParticleSystem>();
    }
    return *s_instance;
}

void ParticleSystemManager::initialize() {
    std::lock_guard<std::mutex> lock(s_mutex);
    if (!s_instance) {
        s_instance = std::make_unique<ParticleSystem>();
    }
    s_instance->initialize();
}

void ParticleSystemManager::shutdown() {
    std::lock_guard<std::mutex> lock(s_mutex);
    s_instance.reset();
}

// ========================================
// Convenience Functions
// ========================================

uint32_t createExplosionEffect(float x, float y, float size) {
    return ParticleSystemManager::getInstance().createExplosion({x, y}, size);
}

uint32_t createSmokeTrailEffect(float x, float y, float dirX, float dirY) {
    return ParticleSystemManager::getInstance().createSmokeTrail({x, y}, {dirX, dirY});
}

uint32_t createEngineExhaustEffect(float x, float y, float dirX, float dirY) {
    return ParticleSystemManager::getInstance().createEngineExhaust({x, y}, {dirX, dirY});
}

uint32_t createWeaponTrailEffect(float startX, float startY, float endX, float endY) {
    return ParticleSystemManager::getInstance().createWeaponTrail({startX, startY}, {endX, endY});
}

uint32_t createHitSparksEffect(float x, float y, float normalX, float normalY) {
    return ParticleSystemManager::getInstance().createHitSparks({x, y}, {normalX, normalY});
}

uint32_t createPowerupGlowEffect(float x, float y) {
    return ParticleSystemManager::getInstance().createPowerupGlow({x, y});
}

uint32_t createShieldHitEffect(float x, float y, float dirX, float dirY) {
    return ParticleSystemManager::getInstance().createShieldHit({x, y}, {dirX, dirY});
}

void updateAllParticleEffects(float deltaTime) {
    auto& system = ParticleSystemManager::getInstance();
    if (core::g_features.useMultithreading && core::g_features.useJobSystem) {
        system.updateParallel(deltaTime);
    } else {
        system.update(deltaTime);
    }
}

void renderAllParticleEffects() {
    ParticleSystemManager::getInstance().render();
}

void cleanupParticleEffects() {
    ParticleSystemManager::getInstance().cleanup();
}

} // namespace tyrian::graphics