#include "visual_effects_integration.h"
#include "../audio/audio_engine.h"
#include "../core/game_loop.h"
#include <algorithm>
#include <cmath>
#include <mutex>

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
    
    // Position
    const glm::vec3& getPosition() const { return m_position; }
    const glm::vec3& getDirection() const { return m_direction; }
    
    // Components
    uint32_t getParticleEmitterId() const { return m_particleEmitterId; }
    uint32_t getLightId() const { return m_lightId; }
    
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
    
    // View management
    void setViewPosition(const glm::vec3& position) { m_viewPosition = position; }
    void setViewDirection(const glm::vec3& direction) { m_viewDirection = direction; }
    
    // Performance
    void setCullingDistance(float distance) { m_cullingDistance = distance; }
    float getCullingDistance() const { return m_cullingDistance; }
    void setMaxActiveEffects(size_t maxEffects);
    size_t getMaxActiveEffects() const { return m_maxActiveEffects; }
    
    // Statistics
    const Statistics& getStatistics() const { return m_stats; }
    void resetStatistics();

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
    bool didEnemySpawn(const logic::Enemy& current, const logic::Enemy& previous);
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
void triggerPowerupCollectEffect(const glm::vec3& position, uint8_t powerupType);

void updateVisualEffects(float deltaTime);
void renderVisualEffects();
void setVisualEffectsQuality(uint8_t level);
void setVisualEffectsViewPosition(float x, float y, float z = 0.0f);
void setVisualEffectsViewDirection(float x, float y, float z = -1.0f);

// VisualEffect implementation
VisualEffect::VisualEffect(const VisualEffectConfig& config)
    : m_config(config)
{
}

void VisualEffect::start(const glm::vec3& position, const glm::vec3& direction) {
    m_position = position;
    m_direction = direction;
    m_active = true;
    m_alive = true;
    m_timer = 0.0f;
    m_particleTimer = 0.0f;
    m_lightTimer = 0.0f;
    m_soundTimer = 0.0f;
    
    m_particlesStarted = false;
    m_lightingStarted = false;
    m_soundPlayed = false;
}

void VisualEffect::stop() {
    m_active = false;
    
    // Stop particle emitter
    if (m_particleEmitterId != UINT32_MAX && m_particleSystem) {
        m_particleSystem->stopEmitter(m_particleEmitterId);
    }
    
    // Remove light
    if (m_lightId != UINT32_MAX && m_lightingSystem) {
        m_lightingSystem->removeLight(m_lightId);
    }
}

void VisualEffect::pause() {
    m_active = false;
    
    if (m_particleEmitterId != UINT32_MAX && m_particleSystem) {
        m_particleSystem->pauseEmitter(m_particleEmitterId);
    }
}

void VisualEffect::resume() {
    m_active = true;
    
    if (m_particleEmitterId != UINT32_MAX && m_particleSystem) {
        m_particleSystem->resumeEmitter(m_particleEmitterId);
    }
}

void VisualEffect::update(float deltaTime) {
    if (!m_alive) return;
    
    m_timer += deltaTime;
    
    // Check if effect should die
    if (m_timer > m_config.particleConfig.duration + 
        m_config.particleConfig.startDelay + 
        std::max({m_config.particleDelay, m_config.lightDelay, m_config.soundDelay})) {
        m_alive = false;
        stop();
        return;
    }
    
    // Start particle effect
    if (m_config.enableParticles && !m_particlesStarted && m_timer >= m_config.particleDelay) {
        startParticles();
    }
    
    // Start lighting effect
    if (m_config.enableLighting && !m_lightingStarted && m_timer >= m_config.lightDelay) {
        startLighting();
    }
    
    // Play sound
    if (m_config.enableSound && !m_soundPlayed && m_timer >= m_config.soundDelay) {
        playSound();
    }
    
    // Update timers
    if (m_particlesStarted) {
        m_particleTimer += deltaTime;
    }
    if (m_lightingStarted) {
        m_lightTimer += deltaTime;
    }
}

float VisualEffect::getDistanceToView(const glm::vec3& viewPos) const {
    glm::vec3 diff = m_position - viewPos;
    return glm::length(diff);
}

void VisualEffect::startParticles() {
    if (!m_particleSystem) return;
    
    m_particlesStarted = true;
    m_particleEmitterId = m_particleSystem->createEmitter(m_config.particleConfig);
    if (m_particleEmitterId != UINT32_MAX) {
        m_particleSystem->startEmitter(m_particleEmitterId);
        m_particleSystem->setEmitterPosition(m_particleEmitterId, m_position);
        m_particleSystem->setEmitterDirection(m_particleEmitterId, m_direction);
    }
}

void VisualEffect::startLighting() {
    if (!m_lightingSystem) return;
    
    m_lightingStarted = true;
    m_lightId = m_lightingSystem->createLight(m_config.lightConfig);
    if (m_lightId != UINT32_MAX) {
        m_lightingSystem->setLightPosition(m_lightId, m_position);
        m_lightingSystem->setLightDirection(m_lightId, m_direction);
    }
}

void VisualEffect::playSound() {
    if (!m_config.soundEffect.empty()) {
        audio::AudioEngine::getInstance().playSound(m_config.soundEffect, m_position);
    }
    m_soundPlayed = true;
}

void VisualEffect::startScreenShake() {
    // Implementation would integrate with camera system
    // This is a placeholder for screen shake effect
}

void VisualEffect::startFlash() {
    // Implementation would integrate with post-processing system
    // This is a placeholder for flash effect
}

// VisualEffectsManager implementation
VisualEffectsManager::VisualEffectsManager() {
    m_effects.reserve(MAX_EFFECTS);
    m_freeEffectSlots.reserve(MAX_EFFECTS);
    
    // Initialize free slots
    for (size_t i = 0; i < MAX_EFFECTS; ++i) {
        m_freeEffectSlots.push_back(static_cast<uint32_t>(i));
    }
}

VisualEffectsManager::~VisualEffectsManager() {
    shutdown();
}

bool VisualEffectsManager::initialize() {
    if (m_initialized) return true;
    
    setupDefaultEffects();
    
    m_initialized = true;
    return true;
}

void VisualEffectsManager::shutdown() {
    if (!m_initialized) return;
    
    // Clear all effects
    m_effects.clear();
    m_freeEffectSlots.clear();
    m_effectConfigs.clear();
    
    m_initialized = false;
}

void VisualEffectsManager::registerEffect(VisualEffectTrigger trigger, const VisualEffectConfig& config) {
    m_effectConfigs[trigger] = config;
}

void VisualEffectsManager::unregisterEffect(VisualEffectTrigger trigger) {
    m_effectConfigs.erase(trigger);
}

void VisualEffectsManager::triggerEffect(VisualEffectTrigger trigger, const glm::vec3& position, 
                                       const glm::vec3& direction) {
    auto it = m_effectConfigs.find(trigger);
    if (it == m_effectConfigs.end()) return;
    
    const auto& config = it->second;
    
    // Check culling conditions
    if (config.onlyWhenVisible && !effect_utils::isVisible(glm::vec2(position.x, position.y))) {
        m_stats.culledEffects++;
        return;
    }
    
    float distance = glm::length(position - m_viewPosition);
    if (distance > config.maxViewDistance) {
        m_stats.culledEffects++;
        return;
    }
    
    // Check if we have room for more effects
    if (m_effects.size() >= m_maxActiveEffects) {
        // Try to cull low priority effects
        cullEffects();
        if (m_effects.size() >= m_maxActiveEffects) {
            m_stats.culledEffects++;
            return;
        }
    }
    
    // Create and start effect
    uint32_t effectId = allocateEffect();
    if (effectId == UINT32_MAX) return;
    
    auto effect = std::make_unique<VisualEffect>(config);
    effect->start(position, direction);
    
    m_effects[effectId] = std::move(effect);
    m_stats.triggeredEffects++;
}

void VisualEffectsManager::triggerEffect(VisualEffectTrigger trigger, const logic::Player& player) {
    glm::vec3 position = effect_utils::getPlayerPosition(player);
    triggerEffect(trigger, position);
}

void VisualEffectsManager::triggerEffect(VisualEffectTrigger trigger, const logic::Enemy& enemy) {
    glm::vec3 position = effect_utils::getEnemyPosition(enemy);
    glm::vec3 direction = glm::vec3(0.0f, 0.0f, -1.0f); // Default direction
    triggerEffect(trigger, position, direction);
}

void VisualEffectsManager::triggerEffect(VisualEffectTrigger trigger, const logic::Shot& shot) {
    glm::vec3 position = effect_utils::getShotPosition(shot);
    glm::vec3 direction = effect_utils::getShotDirection(shot);
    triggerEffect(trigger, position, direction);
}

void VisualEffectsManager::triggerEffect(VisualEffectTrigger trigger, const glm::vec3& position, 
                                       uint8_t powerupType) {
    triggerEffect(trigger, position);
}

void VisualEffectsManager::processGameState(const logic::GameState& gameState) {
    // Process player events
    if (!m_previousPlayers.empty() && !gameState.players.empty()) {
        processPlayerEvents(gameState.players[0], m_previousPlayers[0]);
    }
    
    // Process enemy events
    processEnemyEvents(gameState.enemies, m_previousEnemies);
    
    // Process shot events
    processShotEvents(gameState.shots, m_previousShots);
    
    // Store current state for next frame
    m_previousPlayers = gameState.players;
    m_previousEnemies = gameState.enemies;
    m_previousShots = gameState.shots;
}

void VisualEffectsManager::processPlayerEvents(const logic::Player& player, const logic::Player& previousPlayer) {
    if (didPlayerFire(player, previousPlayer)) {
        triggerEffect(VisualEffectTrigger::PlayerFire, player);
    }
    
    if (didPlayerGetHit(player, previousPlayer)) {
        triggerEffect(VisualEffectTrigger::PlayerHit, player);
    }
    
    if (didPlayerDie(player, previousPlayer)) {
        triggerEffect(VisualEffectTrigger::PlayerDestroyed, player);
    }
}

void VisualEffectsManager::processEnemyEvents(const std::vector<logic::Enemy>& enemies, 
                                            const std::vector<logic::Enemy>& previousEnemies) {
    // Check for new enemies (spawned)
    for (const auto& enemy : enemies) {
        bool wasAlive = false;
        for (const auto& prevEnemy : previousEnemies) {
            if (enemy.id == prevEnemy.id && prevEnemy.health > 0) {
                wasAlive = true;
                break;
            }
        }
        
        if (!wasAlive && enemy.health > 0) {
            triggerEffect(VisualEffectTrigger::EnemySpawn, enemy);
        }
    }
    
    // Check for enemy deaths and hits
    for (const auto& enemy : enemies) {
        for (const auto& prevEnemy : previousEnemies) {
            if (enemy.id == prevEnemy.id) {
                if (prevEnemy.health > 0 && enemy.health <= 0) {
                    triggerEffect(VisualEffectTrigger::EnemyDestroyed, enemy);
                } else if (enemy.health < prevEnemy.health) {
                    triggerEffect(VisualEffectTrigger::EnemyHit, enemy);
                }
                break;
            }
        }
    }
}

void VisualEffectsManager::processShotEvents(const std::vector<logic::Shot>& shots, 
                                           const std::vector<logic::Shot>& previousShots) {
    // Check for shot impacts (shots that disappeared)
    for (const auto& prevShot : previousShots) {
        bool stillExists = false;
        for (const auto& shot : shots) {
            if (shot.id == prevShot.id) {
                stillExists = true;
                break;
            }
        }
        
        if (!stillExists && prevShot.active) {
            triggerEffect(VisualEffectTrigger::WeaponImpact, prevShot);
        }
    }
}

void VisualEffectsManager::update(float deltaTime) {
    auto startTime = std::chrono::high_resolution_clock::now();
    
    // Update all effects
    for (auto& effect : m_effects) {
        if (effect) {
            effect->update(deltaTime);
        }
    }
    
    // Remove dead effects
    for (size_t i = 0; i < m_effects.size(); ++i) {
        if (m_effects[i] && !m_effects[i]->isAlive()) {
            releaseEffect(static_cast<uint32_t>(i));
        }
    }
    
    // Cull effects that are too far away
    cullEffects();
    
    auto endTime = std::chrono::high_resolution_clock::now();
    m_stats.updateTime = std::chrono::duration<float, std::milli>(endTime - startTime).count();
    m_stats.activeEffects = m_effects.size();
    
    // Count particle and lighting effects
    m_stats.particleEffects = 0;
    m_stats.lightingEffects = 0;
    for (const auto& effect : m_effects) {
        if (effect && effect->isActive()) {
            if (effect->getParticleEmitterId() != UINT32_MAX) {
                m_stats.particleEffects++;
            }
            if (effect->getLightId() != UINT32_MAX) {
                m_stats.lightingEffects++;
            }
        }
    }
}

void VisualEffectsManager::updateParallel(float deltaTime) {
    // Parallel update implementation using job system
    // This is a placeholder for parallel processing
    update(deltaTime);
}

void VisualEffectsManager::render() {
    auto startTime = std::chrono::high_resolution_clock::now();
    
    // Sort effects by priority for proper rendering order
    sortEffectsByPriority();
    
    // Render all active effects
    for (const auto& effect : m_effects) {
        if (effect && effect->isActive()) {
            // Particle and lighting rendering is handled by their respective systems
            // This method can be used for additional visual effects
        }
    }
    
    auto endTime = std::chrono::high_resolution_clock::now();
    m_stats.renderTime = std::chrono::duration<float, std::milli>(endTime - startTime).count();
}

void VisualEffectsManager::setQualityLevel(uint8_t level) {
    m_qualityLevel = std::clamp(level, static_cast<uint8_t>(1), static_cast<uint8_t>(5));
    
    // Adjust quality settings based on level
    switch (m_qualityLevel) {
        case 1: // Low
            m_maxActiveEffects = 64;
            m_cullingDistance = 200.0f;
            break;
        case 2: // Medium-Low
            m_maxActiveEffects = 128;
            m_cullingDistance = 300.0f;
            break;
        case 3: // Medium (default)
            m_maxActiveEffects = 256;
            m_cullingDistance = 400.0f;
            break;
        case 4: // Medium-High
            m_maxActiveEffects = 384;
            m_cullingDistance = 500.0f;
            break;
        case 5: // High
            m_maxActiveEffects = MAX_EFFECTS;
            m_cullingDistance = 600.0f;
            break;
    }
}

void VisualEffectsManager::setMaxActiveEffects(size_t maxEffects) {
    m_maxActiveEffects = std::min(maxEffects, MAX_EFFECTS);
    cullEffects();
}

const VisualEffectsManager::Statistics& VisualEffectsManager::getStatistics() const {
    return m_stats;
}

void VisualEffectsManager::resetStatistics() {
    m_stats = Statistics{};
}

void VisualEffectsManager::setParticleSystem(ParticleSystem* particleSystem) {
    m_particleSystem = particleSystem;
}

void VisualEffectsManager::setLightingSystem(LightingSystem* lightingSystem) {
    m_lightingSystem = lightingSystem;
}

void VisualEffectsManager::setSpriteManager(SpriteManager* spriteManager) {
    m_spriteManager = spriteManager;
}

void VisualEffectsManager::applyFeatureFlags(const core::FeatureFlags& features) {
    if (!features.useParticleEffects) {
        m_maxActiveEffects = 0;
    } else {
        setQualityLevel(m_qualityLevel);
    }
}

uint32_t VisualEffectsManager::allocateEffect() {
    if (m_freeEffectSlots.empty()) return UINT32_MAX;
    
    uint32_t slot = m_freeEffectSlots.back();
    m_freeEffectSlots.pop_back();
    
    if (slot >= m_effects.size()) {
        m_effects.resize(slot + 1);
    }
    
    return slot;
}

void VisualEffectsManager::releaseEffect(uint32_t effectId) {
    if (effectId >= m_effects.size()) return;
    
    m_effects[effectId].reset();
    m_freeEffectSlots.push_back(effectId);
}

void VisualEffectsManager::cullEffects() {
    if (m_effects.size() <= m_maxActiveEffects) return;
    
    // Sort by priority and distance
    std::vector<std::pair<uint32_t, float>> effectScores;
    effectScores.reserve(m_effects.size());
    
    for (size_t i = 0; i < m_effects.size(); ++i) {
        if (m_effects[i] && m_effects[i]->isAlive()) {
            float distance = m_effects[i]->getDistanceToView(m_viewPosition);
            float priority = static_cast<float>(m_effects[i]->getPriority());
            float score = priority - (distance / m_cullingDistance);
            effectScores.emplace_back(static_cast<uint32_t>(i), score);
        }
    }
    
    // Sort by score (highest first)
    std::sort(effectScores.begin(), effectScores.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });
    
    // Remove effects beyond the limit
    size_t effectsToKeep = std::min(static_cast<size_t>(m_maxActiveEffects), effectScores.size());
    for (size_t i = effectsToKeep; i < effectScores.size(); ++i) {
        releaseEffect(effectScores[i].first);
        m_stats.culledEffects++;
    }
}

void VisualEffectsManager::sortEffectsByPriority() {
    std::sort(m_effects.begin(), m_effects.end(),
              [](const std::unique_ptr<VisualEffect>& a, const std::unique_ptr<VisualEffect>& b) {
                  if (!a && !b) return false;
                  if (!a) return true;
                  if (!b) return false;
                  return a->getPriority() > b->getPriority();
              });
}

bool VisualEffectsManager::didPlayerFire(const logic::Player& current, const logic::Player& previous) {
    // Implementation depends on Player structure
    // This is a placeholder
    return false;
}

bool VisualEffectsManager::didPlayerGetHit(const logic::Player& current, const logic::Player& previous) {
    // Implementation depends on Player structure
    // This is a placeholder
    return current.health < previous.health;
}

bool VisualEffectsManager::didPlayerDie(const logic::Player& current, const logic::Player& previous) {
    return previous.health > 0 && current.health <= 0;
}

bool VisualEffectsManager::didEnemySpawn(const logic::Enemy& current) {
    // Implementation depends on Enemy structure
    // This is a placeholder
    return current.health > 0;
}

bool VisualEffectsManager::didEnemyGetHit(const logic::Enemy& current, const logic::Enemy& previous) {
    return current.health < previous.health && current.health > 0;
}

bool VisualEffectsManager::didEnemyDie(const logic::Enemy& current, const logic::Enemy& previous) {
    return previous.health > 0 && current.health <= 0;
}

bool VisualEffectsManager::didShotImpact(const logic::Shot& current, const logic::Shot& previous) {
    return previous.active && !current.active;
}

float VisualEffectsManager::calculateEffectIntensity(const logic::Player& player) {
    return effect_utils::calculateEffectIntensity(player);
}

float VisualEffectsManager::calculateEffectIntensity(const logic::Enemy& enemy) {
    return effect_utils::calculateEffectIntensity(enemy);
}

float VisualEffectsManager::calculateEffectIntensity(const logic::Shot& shot) {
    return effect_utils::calculateEffectIntensity(shot);
}

glm::vec3 VisualEffectsManager::getPlayerColor(const logic::Player& player) {
    return effect_utils::getPlayerColor(player);
}

glm::vec3 VisualEffectsManager::getEnemyColor(const logic::Enemy& enemy) {
    return effect_utils::getEnemyColor(enemy);
}

glm::vec3 VisualEffectsManager::getWeaponColor(uint8_t weaponType) {
    return effect_utils::getWeaponColor(weaponType);
}

glm::vec3 VisualEffectsManager::getPowerupColor(uint8_t powerupType) {
    return effect_utils::getPowerupColor(powerupType);
}

void VisualEffectsManager::setupDefaultEffects() {
    registerEffect(VisualEffectTrigger::Explosion, createDefaultExplosionEffect());
    registerEffect(VisualEffectTrigger::PlayerFire, createDefaultWeaponFireEffect());
    registerEffect(VisualEffectTrigger::PlayerEngineActive, createDefaultEngineEffect());
    registerEffect(VisualEffectTrigger::PowerupCollect, createDefaultPowerupEffect());
    registerEffect(VisualEffectTrigger::PlayerShieldHit, createDefaultShieldHitEffect());
    registerEffect(VisualEffectTrigger::WeaponImpact, createDefaultHitSparkEffect());
}

VisualEffectConfig VisualEffectsManager::createDefaultExplosionEffect() {
    VisualEffectConfig config;
    config.trigger = VisualEffectTrigger::Explosion;
    config.enableParticles = true;
    config.enableLighting = true;
    config.enableSound = true;
    config.enableScreenShake = true;
    config.shakeIntensity = 0.3f;
    config.shakeDuration = 0.5f;
    config.priority = 200;
    
    // Configure particles
    config.particleConfig.emissionRate = 100.0f;
    config.particleConfig.particleCount = 50;
    config.particleConfig.duration = 1.0f;
    config.particleConfig.startColor = glm::vec4(1.0f, 0.5f, 0.0f, 1.0f);
    config.particleConfig.endColor = glm::vec4(0.1f, 0.1f, 0.1f, 0.0f);
    config.particleConfig.startSize = 2.0f;
    config.particleConfig.endSize = 0.5f;
    config.particleConfig.startVelocity = glm::vec3(0.0f, 0.0f, 50.0f);
    config.particleConfig.acceleration = glm::vec3(0.0f, 0.0f, -100.0f);
    
    // Configure light
    config.lightConfig.type = LightType::Point;
    config.lightConfig.color = glm::vec3(1.0f, 0.5f, 0.0f);
    config.lightConfig.intensity = 5.0f;
    config.lightConfig.radius = 100.0f;
    config.lightConfig.duration = 0.5f;
    
    config.soundEffect = "explosion";
    config.soundDelay = 0.0f;
    
    return config;
}

VisualEffectConfig VisualEffectsManager::createDefaultWeaponFireEffect() {
    VisualEffectConfig config;
    config.trigger = VisualEffectTrigger::PlayerFire;
    config.enableParticles = true;
    config.enableLighting = false;
    config.enableSound = true;
    config.priority = 100;
    
    config.particleConfig.emissionRate = 50.0f;
    config.particleConfig.particleCount = 5;
    config.particleConfig.duration = 0.2f;
    config.particleConfig.startColor = glm::vec4(0.8f, 0.8f, 1.0f, 1.0f);
    config.particleConfig.endColor = glm::vec4(0.2f, 0.2f, 0.8f, 0.0f);
    config.particleConfig.startSize = 1.0f;
    config.particleConfig.endSize = 0.2f;
    config.particleConfig.startVelocity = glm::vec3(0.0f, 0.0f, 100.0f);
    
    config.soundEffect = "weapon_fire";
    
    return config;
}

VisualEffectConfig VisualEffectsManager::createDefaultEngineEffect() {
    VisualEffectConfig config;
    config.trigger = VisualEffectTrigger::PlayerEngineActive;
    config.enableParticles = true;
    config.enableLighting = true;
    config.enableSound = false;
    config.priority = 50;
    
    config.particleConfig.emissionRate = 20.0f;
    config.particleConfig.particleCount = 3;
    config.particleConfig.duration = 0.1f;
    config.particleConfig.startColor = glm::vec4(0.2f, 0.4f, 1.0f, 0.8f);
    config.particleConfig.endColor = glm::vec4(0.1f, 0.2f, 0.5f, 0.0f);
    config.particleConfig.startSize = 1.5f;
    config.particleConfig.endSize = 0.5f;
    config.particleConfig.startVelocity = glm::vec3(0.0f, 0.0f, -30.0f);
    
    config.lightConfig.type = LightType::Point;
    config.lightConfig.color = glm::vec3(0.2f, 0.4f, 1.0f);
    config.lightConfig.intensity = 1.0f;
    config.lightConfig.radius = 20.0f;
    
    return config;
}

VisualEffectConfig VisualEffectsManager::createDefaultPowerupEffect() {
    VisualEffectConfig config;
    config.trigger = VisualEffectTrigger::PowerupCollect;
    config.enableParticles = true;
    config.enableLighting = true;
    config.enableSound = true;
    config.enableFlash = true;
    config.flashColor = glm::vec3(1.0f, 1.0f, 0.0f);
    config.flashDuration = 0.2f;
    config.priority = 150;
    
    config.particleConfig.emissionRate = 30.0f;
    config.particleConfig.particleCount = 20;
    config.particleConfig.duration = 0.8f;
    config.particleConfig.startColor = glm::vec4(1.0f, 1.0f, 0.0f, 1.0f);
    config.particleConfig.endColor = glm::vec4(1.0f, 1.0f, 0.5f, 0.0f);
    config.particleConfig.startSize = 2.0f;
    config.particleConfig.endSize = 0.1f;
    
    config.lightConfig.type = LightType::Point;
    config.lightConfig.color = glm::vec3(1.0f, 1.0f, 0.0f);
    config.lightConfig.intensity = 3.0f;
    config.lightConfig.radius = 50.0f;
    config.lightConfig.duration = 0.6f;
    
    config.soundEffect = "powerup";
    
    return config;
}

VisualEffectConfig VisualEffectsManager::createDefaultShieldHitEffect() {
    VisualEffectConfig config;
    config.trigger = VisualEffectTrigger::PlayerShieldHit;
    config.enableParticles = true;
    config.enableLighting = true;
    config.enableSound = true;
    config.priority = 120;
    
    config.particleConfig.emissionRate = 40.0f;
    config.particleConfig.particleCount = 15;
    config.particleConfig.duration = 0.4f;
    config.particleConfig.startColor = glm::vec4(0.0f, 0.8f, 1.0f, 1.0f);
    config.particleConfig.endColor = glm::vec4(0.0f, 0.2f, 0.5f, 0.0f);
    config.particleConfig.startSize = 1.5f;
    config.particleConfig.endSize = 0.3f;
    
    config.lightConfig.type = LightType::Point;
    config.lightConfig.color = glm::vec3(0.0f, 0.8f, 1.0f);
    config.lightConfig.intensity = 2.5f;
    config.lightConfig.radius = 40.0f;
    config.lightConfig.duration = 0.3f;
    
    config.soundEffect = "shield_hit";
    
    return config;
}

VisualEffectConfig VisualEffectsManager::createDefaultHitSparkEffect() {
    VisualEffectConfig config;
    config.trigger = VisualEffectTrigger::WeaponImpact;
    config.enableParticles = true;
    config.enableLighting = false;
    config.enableSound = true;
    config.priority = 80;
    
    config.particleConfig.emissionRate = 60.0f;
    config.particleConfig.particleCount = 8;
    config.particleConfig.duration = 0.3f;
    config.particleConfig.startColor = glm::vec4(1.0f, 0.8f, 0.0f, 1.0f);
    config.particleConfig.endColor = glm::vec4(0.5f, 0.2f, 0.0f, 0.0f);
    config.particleConfig.startSize = 0.8f;
    config.particleConfig.endSize = 0.1f;
    
    config.soundEffect = "hit_spark";
    
    return config;
}

// Utility namespace implementation
namespace effect_utils {

glm::vec3 worldToScreen(const glm::vec2& gamePos, float z) {
    // Convert game coordinates to screen coordinates
    // This is a placeholder implementation
    return glm::vec3(gamePos.x, gamePos.y, z);
}

glm::vec2 screenToWorld(const glm::vec3& screenPos) {
    // Convert screen coordinates to game coordinates
    // This is a placeholder implementation
    return glm::vec2(screenPos.x, screenPos.y);
}

glm::vec3 calculateDirection(const glm::vec2& from, const glm::vec2& to) {
    glm::vec2 diff = to - from;
    float length = glm::length(diff);
    if (length > 0.0f) {
        return glm::vec3(diff.x / length, diff.y / length, 0.0f);
    }
    return glm::vec3(0.0f, 0.0f, -1.0f);
}

float calculateDistance(const glm::vec2& a, const glm::vec2& b) {
    return glm::length(a - b);
}

bool isVisible(const glm::vec2& position, const glm::vec2& screenBounds) {
    return position.x >= 0.0f && position.x <= screenBounds.x &&
           position.y >= 0.0f && position.y <= screenBounds.y;
}

glm::vec3 getPlayerPosition(const logic::Player& player) {
    // Implementation depends on Player structure
    // This is a placeholder
    return glm::vec3(player.x, player.y, 0.0f);
}

glm::vec3 getEnemyPosition(const logic::Enemy& enemy) {
    // Implementation depends on Enemy structure
    // This is a placeholder
    return glm::vec3(enemy.x, enemy.y, 0.0f);
}

glm::vec3 getShotPosition(const logic::Shot& shot) {
    // Implementation depends on Shot structure
    // This is a placeholder
    return glm::vec3(shot.x, shot.y, 0.0f);
}

glm::vec3 getShotDirection(const logic::Shot& shot) {
    // Implementation depends on Shot structure
    // This is a placeholder
    return glm::vec3(shot.dx, shot.dy, 0.0f);
}

float calculateEffectIntensity(const logic::Player& player) {
    // Calculate intensity based on player state
    // This is a placeholder
    return 1.0f;
}

float calculateEffectIntensity(const logic::Enemy& enemy) {
    // Calculate intensity based on enemy state
    // This is a placeholder
    return 0.8f;
}

float calculateEffectIntensity(const logic::Shot& shot) {
    // Calculate intensity based on shot state
    // This is a placeholder
    return 0.6f;
}

glm::vec3 getPlayerColor(const logic::Player& player) {
    // Return color based on player ship/power-up state
    // This is a placeholder
    return glm::vec3(0.2f, 0.6f, 1.0f);
}

glm::vec3 getEnemyColor(const logic::Enemy& enemy) {
    // Return color based on enemy type
    // This is a placeholder
    return glm::vec3(1.0f, 0.3f, 0.2f);
}

glm::vec3 getWeaponColor(uint8_t weaponType) {
    // Return color based on weapon type
    // This is a placeholder
    switch (weaponType) {
        case 0: return glm::vec3(0.8f, 0.8f, 1.0f);  // Blue laser
        case 1: return glm::vec3(1.0f, 0.8f, 0.2f);  // Yellow laser
        case 2: return glm::vec3(1.0f, 0.2f, 0.2f);  // Red laser
        default: return glm::vec3(0.8f, 0.8f, 0.8f);  // White
    }
}

glm::vec3 getPowerupColor(uint8_t powerupType) {
    // Return color based on power-up type
    // This is a placeholder
    switch (powerupType) {
        case 0: return glm::vec3(1.0f, 1.0f, 0.0f);  // Yellow
        case 1: return glm::vec3(0.0f, 1.0f, 0.0f);  // Green
        case 2: return glm::vec3(1.0f, 0.0f, 0.0f);  // Red
        case 3: return glm::vec3(0.0f, 0.8f, 1.0f);  // Cyan
        default: return glm::vec3(1.0f, 1.0f, 1.0f); // White
    }
}

} // namespace effect_utils

// Singleton implementation
std::unique_ptr<VisualEffectsManager> VisualEffectsManagerManager::s_instance = nullptr;
std::mutex VisualEffectsManagerManager::s_mutex;

VisualEffectsManager& VisualEffectsManagerManager::getInstance() {
    std::lock_guard<std::mutex> lock(s_mutex);
    if (!s_instance) {
        s_instance = std::make_unique<VisualEffectsManager>();
    }
    return *s_instance;
}

void VisualEffectsManagerManager::initialize() {
    std::lock_guard<std::mutex> lock(s_mutex);
    if (!s_instance) {
        s_instance = std::make_unique<VisualEffectsManager>();
    }
    s_instance->initialize();
}

void VisualEffectsManagerManager::shutdown() {
    std::lock_guard<std::mutex> lock(s_mutex);
    if (s_instance) {
        s_instance->shutdown();
        s_instance.reset();
    }
}

// Convenience functions
void triggerPlayerFireEffect(const logic::Player& player) {
    VisualEffectsManagerManager::getInstance().triggerEffect(VisualEffectTrigger::PlayerFire, player);
}

void triggerPlayerHitEffect(const logic::Player& player) {
    VisualEffectsManagerManager::getInstance().triggerEffect(VisualEffectTrigger::PlayerHit, player);
}

void triggerPlayerDestroyedEffect(const logic::Player& player) {
    VisualEffectsManagerManager::getInstance().triggerEffect(VisualEffectTrigger::PlayerDestroyed, player);
}

void triggerEnemyDestroyedEffect(const logic::Enemy& enemy) {
    VisualEffectsManagerManager::getInstance().triggerEffect(VisualEffectTrigger::EnemyDestroyed, enemy);
}

void triggerWeaponImpactEffect(const logic::Shot& shot) {
    VisualEffectsManagerManager::getInstance().triggerEffect(VisualEffectTrigger::WeaponImpact, shot);
}

void triggerPowerupCollectEffect(const glm::vec2& position, uint8_t powerupType) {
    glm::vec3 pos3d(position.x, position.y, 0.0f);
    VisualEffectsManagerManager::getInstance().triggerEffect(VisualEffectTrigger::PowerupCollect, pos3d, powerupType);
}

void updateVisualEffects(float deltaTime) {
    VisualEffectsManagerManager::getInstance().update(deltaTime);
}

void renderVisualEffects() {
    VisualEffectsManagerManager::getInstance().render();
}

void setVisualEffectsQuality(uint8_t level) {
    VisualEffectsManagerManager::getInstance().setQualityLevel(level);
}

void setVisualEffectsViewPosition(float x, float y, float z) {
    VisualEffectsManagerManager::getInstance().setViewPosition(glm::vec3(x, y, z));
}

void setVisualEffectsViewDirection(float x, float y, float z) {
    VisualEffectsManagerManager::getInstance().setViewDirection(glm::vec3(x, y, z));
}

} // namespace tyrian::graphics