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
#include "../threading/job_system.h"
#include "../core/feature_flags.h"

namespace tyrian::graphics {

// Forward declarations
class SpriteManager;
struct Sprite;

// Particle types matching original Tyrian effects
enum class ParticleType : uint8_t {
    Explosion = 0,
    Smoke = 1,
    Spark = 2,
    Trail = 3,
    EngineExhaust = 4,
    WeaponGlow = 5,
    HitSpark = 6,
    PowerupGlow = 7,
    ShieldHit = 8,
    Debris = 9,
    Custom = 255
};

// Particle blend modes
enum class ParticleBlendMode : uint8_t {
    Additive = 0,
    Alpha = 1,
    Multiply = 2,
    Screen = 3
};

// Individual particle data (optimized for cache locality)
struct alignas(32) Particle {
    // Position and physics
    glm::vec2 position{0.0f};
    glm::vec2 velocity{0.0f};
    glm::vec2 acceleration{0.0f};
    
    // Visual properties
    glm::vec4 color{1.0f};        // RGBA
    glm::vec2 size{1.0f};
    float rotation = 0.0f;
    float rotationSpeed = 0.0f;
    
    // Lifetime and animation
    float lifetime = 0.0f;
    float maxLifetime = 1.0f;
    uint8_t frame = 0;
    uint8_t frameCount = 1;
    
    // Properties
    ParticleType type = ParticleType::Explosion;
    ParticleBlendMode blendMode = ParticleBlendMode::Additive;
    bool alive = false;
    uint8_t textureId = 0;
    
    // Padding for alignment
    uint8_t _padding[3] = {0};
};

// Particle emitter configuration
struct ParticleEmitterConfig {
    // Emission properties
    ParticleType type = ParticleType::Explosion;
    glm::vec2 position{0.0f};
    glm::vec2 positionVariance{0.0f};
    
    // Velocity
    glm::vec2 velocity{0.0f};
    glm::vec2 velocityVariance{50.0f};
    float speed = 100.0f;
    float speedVariance = 50.0f;
    
    // Appearance
    glm::vec4 startColor{1.0f, 1.0f, 1.0f, 1.0f};
    glm::vec4 endColor{0.0f, 0.0f, 0.0f, 0.0f};
    glm::vec2 startSize{4.0f, 4.0f};
    glm::vec2 endSize{1.0f, 1.0f};
    
    // Lifetime
    float minLifetime = 0.5f;
    float maxLifetime = 2.0f;
    
    // Emission
    uint16_t burstCount = 10;
    uint16_t emissionRate = 0;     // 0 = burst only
    float emissionDuration = 0.0f; // 0 = infinite
    bool loop = false;
    
    // Physics
    glm::vec2 gravity{0.0f, 98.0f};
    float damping = 0.98f;
    float rotationSpeed = 0.0f;
    float rotationSpeedVariance = 180.0f;
    
    // Visual
    ParticleBlendMode blendMode = ParticleBlendMode::Additive;
    uint8_t textureId = 0;
    uint8_t frameCount = 1;
    bool animated = false;
    float frameRate = 10.0f;
    
    // Performance
    bool gpuAccelerated = true;
    uint8_t priority = 128;        // 0-255, higher = more important
};

// Active particle emitter
class ParticleEmitter {
public:
    explicit ParticleEmitter(const ParticleEmitterConfig& config);
    ~ParticleEmitter() = default;
    
    // Non-copyable, movable
    ParticleEmitter(const ParticleEmitter&) = delete;
    ParticleEmitter& operator=(const ParticleEmitter&) = delete;
    ParticleEmitter(ParticleEmitter&&) = default;
    ParticleEmitter& operator=(ParticleEmitter&&) = default;
    
    // Emission control
    void emit(uint16_t count = 1);
    void burst();
    void start();
    void stop();
    void pause();
    void resume();
    
    // Updates
    void update(float deltaTime);
    void updateParticles(float deltaTime, std::span<Particle> particles);
    
    // Configuration
    void setConfig(const ParticleEmitterConfig& config);
    const ParticleEmitterConfig& getConfig() const { return m_config; }
    
    // Properties
    void setPosition(const glm::vec2& pos) { m_config.position = pos; }
    const glm::vec2& getPosition() const { return m_config.position; }
    
    bool isAlive() const { return m_alive; }
    bool isActive() const { return m_active; }
    uint16_t getActiveParticleCount() const { return m_activeParticleCount; }
    uint8_t getPriority() const { return m_config.priority; }
    
private:
    ParticleEmitterConfig m_config;
    std::vector<uint32_t> m_particleIndices;  // Indices into global particle pool
    float m_emissionTimer = 0.0f;
    float m_lifetime = 0.0f;
    bool m_alive = true;
    bool m_active = false;
    bool m_paused = false;
    uint16_t m_activeParticleCount = 0;
    
    // Internal methods
    uint32_t allocateParticle();
    void releaseParticle(uint32_t index);
    void initializeParticle(Particle& particle);
    void updateParticlePhysics(Particle& particle, float deltaTime);
    void updateParticleAnimation(Particle& particle, float deltaTime);
};

// Main particle system
class ParticleSystem {
public:
    static constexpr size_t MAX_PARTICLES = 8192;
    static constexpr size_t MAX_EMITTERS = 256;
    
    ParticleSystem();
    ~ParticleSystem();
    
    // Non-copyable, movable
    ParticleSystem(const ParticleSystem&) = delete;
    ParticleSystem& operator=(const ParticleSystem&) = delete;
    ParticleSystem(ParticleSystem&&) = delete;
    ParticleSystem& operator=(ParticleSystem&&) = delete;
    
    // Lifecycle
    bool initialize();
    void shutdown();
    
    // Emitter management
    uint32_t createEmitter(const ParticleEmitterConfig& config);
    void destroyEmitter(uint32_t emitterId);
    ParticleEmitter* getEmitter(uint32_t emitterId);
    const ParticleEmitter* getEmitter(uint32_t emitterId) const;
    
    // Convenience methods for common effects
    uint32_t createExplosion(const glm::vec2& position, float size = 1.0f);
    uint32_t createSmokeTrail(const glm::vec2& position, const glm::vec2& direction);
    uint32_t createEngineExhaust(const glm::vec2& position, const glm::vec2& direction);
    uint32_t createWeaponTrail(const glm::vec2& start, const glm::vec2& end);
    uint32_t createHitSparks(const glm::vec2& position, const glm::vec2& normal);
    uint32_t createPowerupGlow(const glm::vec2& position);
    uint32_t createShieldHit(const glm::vec2& position, const glm::vec2& direction);
    
    // Updates
    void update(float deltaTime);
    void updateParallel(float deltaTime);
    
    // Rendering
    void render();
    void renderBatched();
    void renderGPU();
    
    // Performance and quality
    void setQualityLevel(uint8_t level);  // 0-5, affects particle counts and effects
    uint8_t getQualityLevel() const { return m_qualityLevel; }
    
    void setMaxParticles(size_t maxParticles);
    size_t getMaxParticles() const { return m_maxParticles; }
    
    // Statistics
    struct Statistics {
        size_t activeParticles = 0;
        size_t activeEmitters = 0;
        size_t allocatedParticles = 0;
        float updateTime = 0.0f;
        float renderTime = 0.0f;
        size_t gpuParticles = 0;
        size_t cpuParticles = 0;
    };
    
    const Statistics& getStatistics() const { return m_stats; }
    void resetStatistics();
    
    // Memory management
    void defragment();
    void cleanup();
    
    // Integration
    void setSpriteManager(SpriteManager* spriteManager);
    void setJobSystem(threading::JobSystem* jobSystem);
    
    // Feature flags
    void applyFeatureFlags(const core::FeatureFlags& features);
    
private:
    // Particle storage
    std::vector<Particle> m_particles;
    std::vector<uint32_t> m_freeIndices;
    std::unique_ptr<ParticleEmitter[]> m_emitters;
    std::vector<bool> m_emitterUsed;
    
    // GPU resources (when available)
    struct GPUResources {
        uint32_t particleBuffer = 0;
        uint32_t textureArray = 0;
        uint32_t computeShader = 0;
        uint32_t vertexShader = 0;
        uint32_t fragmentShader = 0;
        uint32_t pipeline = 0;
        bool initialized = false;
    } m_gpu;
    
    // Systems
    SpriteManager* m_spriteManager = nullptr;
    threading::JobSystem* m_jobSystem = nullptr;
    
    // Configuration
    size_t m_maxParticles;
    uint8_t m_qualityLevel = 3;  // Default medium quality
    bool m_gpuAcceleration = false;
    bool m_multithreading = false;
    
    // State
    bool m_initialized = false;
    Statistics m_stats;
    
    // Internal methods
    bool initializeGPU();
    void shutdownGPU();
    void updateGPUBuffer();
    void renderGPUParticles();
    void renderCPUParticles();
    
    // Particle allocation
    uint32_t allocateParticle();
    void releaseParticle(uint32_t index);
    bool isParticleIndexValid(uint32_t index) const;
    
    // Emitter management
    uint32_t allocateEmitter();
    void releaseEmitter(uint32_t emitterId);
    
    // Performance optimization
    void cullDistantParticles();
    void sortParticlesByDepth();
    void batchSimilarParticles();
    
    // SIMD optimizations
    void updateParticlesSIMD(std::span<Particle> particles, float deltaTime);
    void updateParticlesScalar(std::span<Particle> particles, float deltaTime);
    
    // Preset configurations
    static ParticleEmitterConfig createExplosionConfig(float size);
    static ParticleEmitterConfig createSmokeConfig();
    static ParticleEmitterConfig createSparkConfig();
    static ParticleEmitterConfig createTrailConfig();
    static ParticleEmitterConfig createEngineConfig();
    static ParticleEmitterConfig createWeaponConfig();
    static ParticleEmitterConfig createHitSparkConfig();
    static ParticleEmitterConfig createPowerupConfig();
    static ParticleEmitterConfig createShieldConfig();
};

// Concepts for particle systems
template<typename T>
concept ParticleUpdateFunction = requires(T func, Particle& p, float dt) {
    { func(p, dt) } -> std::same_as<void>;
};

template<typename T>
concept ParticlePredicate = requires(T func, const Particle& p) {
    { func(p) } -> std::same_as<bool>;
};

// Utility functions
namespace particle_utils {
    glm::vec2 randomDirection();
    glm::vec2 randomDirection(float minAngle, float maxAngle);
    float randomRange(float min, float max);
    glm::vec4 lerpColor(const glm::vec4& a, const glm::vec4& b, float t);
    glm::vec2 lerpVector(const glm::vec2& a, const glm::vec2& b, float t);
    
    // Physics helpers
    void applyGravity(Particle& particle, const glm::vec2& gravity, float deltaTime);
    void applyDamping(Particle& particle, float damping);
    void updatePosition(Particle& particle, float deltaTime);
    
    // Collision helpers
    bool checkParticleCollision(const Particle& a, const Particle& b);
    void resolveParticleCollision(Particle& a, Particle& b);
}

// Singleton access
class ParticleSystemManager {
public:
    static ParticleSystem& getInstance();
    static void initialize();
    static void shutdown();
    
private:
    static std::unique_ptr<ParticleSystem> s_instance;
    static std::mutex s_mutex;
};

// Convenience functions
uint32_t createExplosionEffect(float x, float y, float size = 1.0f);
uint32_t createSmokeTrailEffect(float x, float y, float dirX, float dirY);
uint32_t createEngineExhaustEffect(float x, float y, float dirX, float dirY);
uint32_t createWeaponTrailEffect(float startX, float startY, float endX, float endY);
uint32_t createHitSparksEffect(float x, float y, float normalX, float normalY);
uint32_t createPowerupGlowEffect(float x, float y);
uint32_t createShieldHitEffect(float x, float y, float dirX, float dirY);

void updateAllParticleEffects(float deltaTime);
void renderAllParticleEffects();
void cleanupParticleEffects();

} // namespace tyrian::graphics