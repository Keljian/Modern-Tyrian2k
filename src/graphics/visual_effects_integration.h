#pragma once

#include "particle_system.h"
#include "lighting_system.h"
#include "sprite_manager.h"
#include "../logic/authentic_game_logic.h"
#include "../core/feature_flags.h"
#include <unordered_map>
#include <memory>
#include <glm/glm.hpp>

namespace tyrian::graphics {

// Visual effect triggers based on game events
enum class VisualEffectTrigger : uint8_t {
    // Player events
    PlayerFire = 0,
    PlayerHit = 1,
    PlayerDestroyed = 2,
    PlayerShieldHit = 3,
    PlayerEngineActive = 4,
    
    // Enemy events
    EnemySpawn = 5,
    EnemyHit = 6,
    EnemyDestroyed = 7,
    EnemyFire = 8,
    
    // Weapon events
    WeaponImpact = 9,
    WeaponTrail = 10,
    Explosion = 11,
    
    // Power-up events
    PowerupSpawn = 12,
    PowerupCollect = 13,
    PowerupExpired = 14,
    
    // Environment events
    BackgroundTransition = 15,
    LevelStart = 16,
    LevelEnd = 17,
    
    // Custom events
    Custom = 255
};

// Visual effect configuration
struct VisualEffectConfig {
    VisualEffectTrigger trigger = VisualEffectTrigger::Explosion;
    
    // Particle effect
    bool enableParticles = true;
    ParticleEmitterConfig particleConfig;
    float particleDelay = 0.0f;  // Delay before particle effect starts
    
    // Lighting effect
    bool enableLighting = true;
    LightConfig lightConfig;
    float lightDelay = 0.0f;  // Delay before light effect starts
    
    // Sound integration
    bool enableSound = true;
    std::string soundEffect;
    float soundDelay = 0.0f;
    
    // Screen effects
    bool enableScreenShake = false;
    float shakeIntensity = 0.0f;
    float shakeDuration = 0.0f;
    
    bool enableFlash = false;
    glm::vec3 flashColor{1.0f};
    float flashDuration = 0.1f;
    
    // Performance
    uint8_t priority = 128;        // 0-255, higher = more important
    bool cullWhenOffscreen = true;
    float maxViewDistance = 500.0f;
    
    // Conditions
    bool onlyWhenVisible = true;
    bool onlyWhenAudible = false;
    float minIntensity = 0.1f;
    float maxIntensity = 1.0f;
};

// Active visual effect instance
class VisualEffect {
public:
    explicit VisualEffect(const VisualEffectConfig& config);
    ~VisualEffect() = default;
    
    // Non-copyable, movable
    VisualEffect(const VisualEffect&) = delete;
    VisualEffect& operator=(const VisualEffect&) = delete;
    VisualEffect(VisualEffect&&) = default;
    VisualEffect& operator=(VisualEffect&&) = default;
    
    // Lifecycle
    void start(const glm::vec3& position, const glm::vec3& direction = glm::vec3(0.0f));
    void stop();
    void pause();
    void resume();
    
    // Updates
    void update(float deltaTime);
    
    // Properties
    bool isAlive() const { return m_alive; }
    bool isActive() const { return m_active; }
    
    // Components
    uint32_t getParticleEmitterId() const { return m_particleEmitterId; }
    uint32_t getLightId() const { return m_lightId; }
    
    // Position
    const glm::vec3& getPosition() const { return m_position; }
    const glm::vec3& getDirection() const { return m_direction; }
    
    // Priority
    uint8_t getPriority() const { return m_config.priority; }
    
    // Distance to view
    float getDistanceToView(const glm::vec3& viewPos) const;

private:
    VisualEffectConfig m_config;
    glm::vec3 m_position{0.0f};
    glm::vec3 m_direction{0.0f};
    
    // Component IDs
    uint32_t m_particleEmitterId = UINT32_MAX;
    uint32_t m_lightId = UINT32_MAX;
    
    // Timing
    float m_timer = 0.0f;
    float m_particleTimer = 0.0f;
    float m_lightTimer = 0.0f;
    float m_soundTimer = 0.0f;
    
    // State
    bool m_alive = true;
    bool m_active = false;
    bool m_particlesStarted = false;
    bool m_lightingStarted = false;
    bool m_soundPlayed = false;
    
    // Internal methods
    void startParticles();
    void startLighting();
    void playSound();
    void startScreenShake();
    void startFlash();
};

// Main visual effects manager
class VisualEffectsManager {
public:
    static constexpr size_t MAX_EFFECTS = 512;
    
    VisualEffectsManager();
    ~VisualEffectsManager();
    
    // Non-copyable, movable
    VisualEffectsManager(const VisualEffectsManager&) = delete;
    VisualEffectsManager& operator=(const VisualEffectsManager&) = delete;
    VisualEffectsManager(VisualEffectsManager&&) = default;
    VisualEffectsManager& operator=(VisualEffectsManager&&) = default;
    
    // Lifecycle
    bool initialize();
    void shutdown();
    
    // Effect registration
    void registerEffect(VisualEffectTrigger trigger, const VisualEffectConfig& config);
    void unregisterEffect(VisualEffectTrigger trigger);
    
    // Effect triggering
    void triggerEffect(VisualEffectTrigger trigger, const glm::vec3& position, 
                       const glm::vec3& direction = glm::vec3(0.0f));
    void triggerEffect(VisualEffectTrigger trigger, const logic::Player& player);
    void triggerEffect(VisualEffectTrigger trigger, const logic::Enemy& enemy);
    void triggerEffect(VisualEffectTrigger trigger, const logic::Shot& shot);
    void triggerEffect(VisualEffectTrigger trigger, const glm::vec3& position, 
                       uint8_t powerupType);
    
    // Game state integration
    void processGameState(const logic::GameState& gameState);
    void processPlayerEvents(const logic::Player& player, const logic::Player& previousPlayer);
    void processEnemyEvents(const std::vector<logic::Enemy>& enemies, 
                           const std::vector<logic::Enemy>& previousEnemies);
    void processShotEvents(const std::vector<logic::Shot>& shots, 
                         const std::vector<logic::Shot>& previousShots);
    
    // Updates
    void update(float deltaTime);
    void updateParallel(float deltaTime);
    
    // Rendering
    void render();
    
    // Configuration
    void setQualityLevel(uint8_t level);
    uint8_t getQualityLevel() const { return m_qualityLevel; }
    
    void setCullingDistance(float distance) { m_cullingDistance = distance; }
    float getCullingDistance() const { return m_cullingDistance; }
    
    void setMaxActiveEffects(size_t maxEffects);
    size_t getMaxActiveEffects() const { return m_maxActiveEffects; }
    
    // Statistics
    struct Statistics {
        size_t activeEffects = 0;
        size_t triggeredEffects = 0;
        size_t culledEffects = 0;
        float updateTime = 0.0f;
        float renderTime = 0.0f;
        size_t particleEffects = 0;
        size_t lightingEffects = 0;
    };
    
    const Statistics& getStatistics() const { return m_stats; }
    void resetStatistics();
    
    // Integration
    void setParticleSystem(ParticleSystem* particleSystem);
    void setLightingSystem(LightingSystem* lightingSystem);
    void setSpriteManager(SpriteManager* spriteManager);
    void applyFeatureFlags(const core::FeatureFlags& features);
    
    // View information
    void setViewPosition(const glm::vec3& position) { m_viewPosition = position; }
    void setViewDirection(const glm::vec3& direction) { m_viewDirection = direction; }
    
private:
    // Effect storage
    std::vector<std::unique_ptr<VisualEffect>> m_effects;
    std::vector<uint32_t> m_freeEffectSlots;
    std::unordered_map<VisualEffectTrigger, VisualEffectConfig> m_effectConfigs;
    
    // Previous game state for change detection
    std::vector<logic::Player> m_previousPlayers;
    std::vector<logic::Enemy> m_previousEnemies;
    std::vector<logic::Shot> m_previousShots;
    
    // Systems
    ParticleSystem* m_particleSystem = nullptr;
    LightingSystem* m_lightingSystem = nullptr;
    SpriteManager* m_spriteManager = nullptr;
    
    // Configuration
    uint8_t m_qualityLevel = 3;  // Default medium quality
    size_t m_maxActiveEffects = MAX_EFFECTS;
    float m_cullingDistance = 400.0f;
    
    // View information for culling
    glm::vec3 m_viewPosition{0.0f};
    glm::vec3 m_viewDirection{0.0f, 0.0f, -1.0f};
    
    // State
    bool m_initialized = false;
    Statistics m_stats;
    
    // Internal methods
    uint32_t allocateEffect();
    void releaseEffect(uint32_t effectId);
    void cullEffects();
    void sortEffectsByPriority();
    
    // Game state helpers
    bool didPlayerFire(const logic::Player& current, const logic::Player& previous);
    bool didPlayerGetHit(const logic::Player& current, const logic::Player& previous);
    bool didPlayerDie(const logic::Player& current, const logic::Player& previous);
    bool didEnemySpawn(const logic::Enemy& current);
    bool didEnemyGetHit(const logic::Enemy& current, const logic::Enemy& previous);
    bool didEnemyDie(const logic::Enemy& current, const logic::Enemy& previous);
    bool didShotImpact(const logic::Shot& current, const logic::Shot& previous);
    
    // Effect intensity based on game state
    float calculateEffectIntensity(const logic::Player& player);
    float calculateEffectIntensity(const logic::Enemy& enemy);
    float calculateEffectIntensity(const logic::Shot& shot);
    
    // Color helpers based on game elements
    glm::vec3 getPlayerColor(const logic::Player& player);
    glm::vec3 getEnemyColor(const logic::Enemy& enemy);
    glm::vec3 getWeaponColor(uint8_t weaponType);
    glm::vec3 getPowerupColor(uint8_t powerupType);
    
    // Default effect configurations
    void setupDefaultEffects();
    VisualEffectConfig createDefaultExplosionEffect();
    VisualEffectConfig createDefaultWeaponFireEffect();
    VisualEffectConfig createDefaultEngineEffect();
    VisualEffectConfig createDefaultPowerupEffect();
    VisualEffectConfig createDefaultShieldHitEffect();
    VisualEffectConfig createDefaultHitSparkEffect();
};

// Utility functions for game integration
namespace effect_utils {
    glm::vec3 worldToScreen(const glm::vec2& gamePos, float z = 0.0f);
    glm::vec2 screenToWorld(const glm::vec3& screenPos);
    glm::vec3 calculateDirection(const glm::vec2& from, const glm::vec2& to);
    float calculateDistance(const glm::vec2& a, const glm::vec2& b);
    bool isVisible(const glm::vec2& position, const glm::vec2& screenBounds = glm::vec2(320.0f, 200.0f));
    
    // Game-specific helpers
    glm::vec3 getPlayerPosition(const logic::Player& player);
    glm::vec3 getEnemyPosition(const logic::Enemy& enemy);
    glm::vec3 getShotPosition(const logic::Shot& shot);
    glm::vec3 getShotDirection(const logic::Shot& shot);
    
    // Effect intensity based on game state
    float calculateEffectIntensity(const logic::Player& player);
    float calculateEffectIntensity(const logic::Enemy& enemy);
    float calculateEffectIntensity(const logic::Shot& shot);
    
    // Color helpers based on game elements
    glm::vec3 getPlayerColor(const logic::Player& player);
    glm::vec3 getEnemyColor(const logic::Enemy& enemy);
    glm::vec3 getWeaponColor(uint8_t weaponType);
    glm::vec3 getPowerupColor(uint8_t powerupType);
}

// Singleton access
class VisualEffectsManagerManager {
public:
    static VisualEffectsManager& getInstance();
    static void initialize();
    static void shutdown();
    
private:
    static std::unique_ptr<VisualEffectsManager> s_instance;
    static std::mutex s_mutex;
};

// Convenience functions for game integration
void triggerPlayerFireEffect(const logic::Player& player);
void triggerPlayerHitEffect(const logic::Player& player);
void triggerPlayerDestroyedEffect(const logic::Player& player);
void triggerEnemyDestroyedEffect(const logic::Enemy& enemy);
void triggerWeaponImpactEffect(const logic::Shot& shot);
void triggerPowerupCollectEffect(const glm::vec2& position, uint8_t powerupType);

void updateVisualEffects(float deltaTime);
void renderVisualEffects();
void setVisualEffectsQuality(uint8_t level);
void setVisualEffectsViewPosition(float x, float y, float z = 0.0f);
void setVisualEffectsViewDirection(float x, float y, float z = -1.0f);

} // namespace tyrian::graphics