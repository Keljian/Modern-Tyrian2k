#pragma once

#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include <cstdint>
#include <mutex>

namespace tyrian::graphics {

struct Sprite {
    uint32_t textureId = 0;
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    float u0 = 0.0f;  // Texture coordinates
    float v0 = 0.0f;
    float u1 = 1.0f;
    float v1 = 1.0f;
    float rotation = 0.0f;
    float scale = 1.0f;
    bool visible = true;
    uint8_t alpha = 255;
};

struct SpriteAtlas {
    uint32_t textureId = 0;
    int width = 0;
    int height = 0;
    
    struct SpriteRegion {
        float x, y, width, height;
        float u0, v0, u1, v1;
    };
    
    std::unordered_map<std::string, SpriteRegion> sprites;
};

class SpriteManager {
public:
    SpriteManager() = default;
    ~SpriteManager() = default;
    
    // Lifecycle
    bool initialize();
    void shutdown();
    
    // Atlas management
    bool loadAtlas(const std::string& atlasPath, const std::string& metadataPath);
    void unloadAtlas(const std::string& name);
    
    // Sprite creation
    Sprite createSprite(const std::string& spriteName);
    Sprite createSprite(const std::string& atlasName, const std::string& spriteName);
    
    // Sprite rendering
    void drawSprite(const Sprite& sprite);
    void drawSprite(const std::string& spriteName, float x, float y);
    void drawSprite(const std::string& spriteName, float x, float y, float scale, float rotation = 0.0f);
    
    // Batch rendering
    void beginBatch();
    void endBatch();
    void submitToBatch(const Sprite& sprite);
    
    // Enhanced sprites
    void setEnhancedMode(bool enabled);
    bool isEnhancedMode() const { return m_enhancedMode; }
    
    // Upscaling integration
    bool loadUpscaledSprites(const std::string& upscalePath);
    void setUpscaleFactor(int factor);
    int getUpscaleFactor() const { return m_upscaleFactor; }
    
    // Status
    [[nodiscard]] bool isInitialized() const { return m_initialized; }
    [[nodiscard]] size_t getLoadedAtlasCount() const { return m_atlases.size(); }
    [[nodiscard]] size_t getLoadedSpriteCount() const;

private:
    struct LoadedAtlas {
        SpriteAtlas atlas;
        std::string name;
        std::string basePath;
    };
    
    std::unordered_map<std::string, LoadedAtlas> m_atlases;
    std::vector<Sprite> m_batchSprites;
    bool m_batchMode = false;
    bool m_enhancedMode = false;
    int m_upscaleFactor = 1;
    bool m_initialized = false;
    
    // Internal methods
    bool loadAtlasTexture(const std::string& imagePath, uint32_t& textureId);
    bool loadAtlasMetadata(const std::string& metadataPath, SpriteAtlas& atlas);
    const SpriteAtlas::SpriteRegion* findSpriteRegion(const std::string& atlasName, const std::string& spriteName);
    
    // Integration with upscaling pipeline
    bool integrateWithUpscalingPipeline();
    void applyUpscalingToSprite(Sprite& sprite) const;
};

// Game-specific sprite names
namespace SpriteNames {
    // Player sprites
    constexpr const char* PLAYER_SHIP = "player_ship";
    constexpr const char* PLAYER_BULLET = "player_bullet";
    
    // Enemy sprites
    constexpr const char* ENEMY_SHIP_1 = "enemy_ship_1";
    constexpr const char* ENEMY_SHIP_2 = "enemy_ship_2";
    constexpr const char* ENEMY_BULLET = "enemy_bullet";
    
    // Power-ups
    constexpr const char* POWERUP_HEALTH = "powerup_health";
    constexpr const char* POWERUP_WEAPON = "powerup_weapon";
    constexpr const char* POWERUP_SHIELD = "powerup_shield";
    
    // Effects
    constexpr const char* EXPLOSION_SMALL = "explosion_small";
    constexpr const char* EXPLOSION_LARGE = "explosion_large";
    constexpr const char* PARTICLE = "particle";
}

// Singleton access
class SpriteManagerManager {
public:
    static SpriteManager& getInstance();
    static void initialize();
    static void shutdown();
    
private:
    static std::unique_ptr<SpriteManager> s_instance;
    static std::mutex s_mutex;
};

// Convenience functions
void drawGameSprite(const std::string& spriteName, float x, float y);
void drawGameSprite(const std::string& spriteName, float x, float y, float scale, float rotation = 0.0f);
void beginSpriteBatch();
void endSpriteBatch();
void setEnhancedSprites(bool enabled);
void setSpriteUpscaleFactor(int factor);

} // namespace tyrian::graphics