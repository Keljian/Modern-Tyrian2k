#include "sprite_manager.h"
#include "vulkan/vulkan_renderer.h"
#include "core/feature_flags.h"
#include <iostream>
#include <fstream>
#include <nlohmann/json.hpp>

namespace tyrian::graphics {

// Static members
std::unique_ptr<SpriteManager> SpriteManagerManager::s_instance;
std::mutex SpriteManagerManager::s_mutex;

bool SpriteManager::initialize() {
    std::cout << "[SpriteManager] Initializing sprite manager\n";
    
    // Load default atlases
    if (!loadAtlas("assets/atlas.png", "assets/atlas.json")) {
        std::cout << "[SpriteManager] Failed to load default atlas\n";
        return false;
    }
    
    // Integrate with upscaling pipeline if enabled
    if (g_features.useEnhancedSprites) {
        integrateWithUpscalingPipeline();
    }
    
    m_initialized = true;
    std::cout << "[SpriteManager] Initialized successfully\n";
    return true;
}

void SpriteManager::shutdown() {
    m_atlases.clear();
    m_batchSprites.clear();
    m_initialized = false;
    std::cout << "[SpriteManager] Shutdown complete\n";
}

bool SpriteManager::loadAtlas(const std::string& atlasPath, const std::string& metadataPath) {
    std::cout << "[SpriteManager] Loading atlas: " << atlasPath << "\n";
    
    LoadedAtlas loadedAtlas;
    loadedAtlas.name = atlasPath;
    loadedAtlas.basePath = atlasPath.substr(0, atlasPath.find_last_of('/'));
    
    // Load texture
    if (!loadAtlasTexture(atlasPath, loadedAtlas.atlas.textureId)) {
        std::cerr << "[SpriteManager] Failed to load atlas texture: " << atlasPath << "\n";
        return false;
    }
    
    // Load metadata
    if (!loadAtlasMetadata(metadataPath, loadedAtlas.atlas)) {
        std::cerr << "[SpriteManager] Failed to load atlas metadata: " << metadataPath << "\n";
        return false;
    }
    
    m_atlases[atlasPath] = std::move(loadedAtlas);
    std::cout << "[SpriteManager] Loaded atlas with " << loadedAtlas.atlas.sprites.size() << " sprites\n";
    
    return true;
}

void SpriteManager::unloadAtlas(const std::string& name) {
    auto it = m_atlases.find(name);
    if (it != m_atlases.end()) {
        // TODO: Unload texture from renderer
        m_atlases.erase(it);
        std::cout << "[SpriteManager] Unloaded atlas: " << name << "\n";
    }
}

Sprite SpriteManager::createSprite(const std::string& spriteName) {
    Sprite sprite;
    
    // Search all atlases for the sprite
    for (const auto& [name, loadedAtlas] : m_atlases) {
        const auto* region = findSpriteRegion(name, spriteName);
        if (region) {
            sprite.textureId = loadedAtlas.atlas.textureId;
            sprite.width = region->width;
            sprite.height = region->height;
            sprite.u0 = region->u0;
            sprite.v0 = region->v0;
            sprite.u1 = region->u1;
            sprite.v1 = region->v1;
            break;
        }
    }
    
    applyUpscalingToSprite(sprite);
    return sprite;
}

Sprite SpriteManager::createSprite(const std::string& atlasName, const std::string& spriteName) {
    Sprite sprite;
    
    const auto* region = findSpriteRegion(atlasName, spriteName);
    if (region) {
        auto it = m_atlases.find(atlasName);
        if (it != m_atlases.end()) {
            sprite.textureId = it->second.atlas.textureId;
            sprite.width = region->width;
            sprite.height = region->height;
            sprite.u0 = region->u0;
            sprite.v0 = region->v0;
            sprite.u1 = region->u1;
            sprite.v1 = region->v1;
        }
    }
    
    applyUpscalingToSprite(sprite);
    return sprite;
}

void SpriteManager::drawSprite(const Sprite& sprite) {
    if (!sprite.visible || !m_initialized) return;
    
    // Get renderer instance
    // TODO: Get renderer from game loop or pass it in
    // For now, assume we have access to a renderer
    
    if (m_batchMode) {
        m_batchSprites.push_back(sprite);
    } else {
        // Direct rendering
        // TODO: Call renderer->drawSpriteRect() with proper parameters
    }
}

void SpriteManager::drawSprite(const std::string& spriteName, float x, float y) {
    Sprite sprite = createSprite(spriteName);
    sprite.x = x;
    sprite.y = y;
    drawSprite(sprite);
}

void SpriteManager::drawSprite(const std::string& spriteName, float x, float y, float scale, float rotation) {
    Sprite sprite = createSprite(spriteName);
    sprite.x = x;
    sprite.y = y;
    sprite.scale = scale;
    sprite.rotation = rotation;
    drawSprite(sprite);
}

void SpriteManager::beginBatch() {
    m_batchMode = true;
    m_batchSprites.clear();
}

void SpriteManager::endBatch() {
    m_batchMode = false;
    
    // TODO: Submit batch to renderer
    m_batchSprites.clear();
}

void SpriteManager::submitToBatch(const Sprite& sprite) {
    if (m_batchMode) {
        m_batchSprites.push_back(sprite);
    }
}

void SpriteManager::setEnhancedMode(bool enabled) {
    m_enhancedMode = enabled;
    std::cout << "[SpriteManager] Enhanced mode: " << (enabled ? "ENABLED" : "DISABLED") << "\n";
}

bool SpriteManager::loadUpscaledSprites(const std::string& upscalePath) {
    std::cout << "[SpriteManager] Loading upscaled sprites from: " << upscalePath << "\n";
    
    // Look for upscaled atlas files
    std::string upscaledAtlas = upscalePath + "/atlas_2x.png";
    std::string upscaledMetadata = upscalePath + "/atlas_2x.json";
    
    if (loadAtlas(upscaledAtlas, upscaledMetadata)) {
        setUpscaleFactor(2);
        return true;
    }
    
    return false;
}

void SpriteManager::setUpscaleFactor(int factor) {
    m_upscaleFactor = std::max(1, factor);
    std::cout << "[SpriteManager] Upscale factor set to: " << m_upscaleFactor << "x\n";
}

size_t SpriteManager::getLoadedSpriteCount() const {
    size_t total = 0;
    for (const auto& [name, loadedAtlas] : m_atlases) {
        total += loadedAtlas.atlas.sprites.size();
    }
    return total;
}

bool SpriteManager::loadAtlasTexture(const std::string& imagePath, uint32_t& textureId) {
    // TODO: Implement texture loading using renderer
    // For now, return a placeholder texture ID
    textureId = 1;
    return true;
}

bool SpriteManager::loadAtlasMetadata(const std::string& metadataPath, SpriteAtlas& atlas) {
    try {
        std::ifstream file(metadataPath);
        if (!file.is_open()) {
            return false;
        }
        
        nlohmann::json json;
        file >> json;
        
        // Parse atlas metadata
        if (json.contains("width") && json.contains("height")) {
            atlas.width = json["width"];
            atlas.height = json["height"];
        }
        
        // Parse sprite regions
        if (json.contains("sprites")) {
            for (const auto& spriteJson : json["sprites"]) {
                SpriteAtlas::SpriteRegion region;
                
                if (spriteJson.contains("filename") && spriteJson.contains("x") && 
                    spriteJson.contains("y") && spriteJson.contains("width") && 
                    spriteJson.contains("height")) {
                    
                    std::string filename = spriteJson["filename"];
                    region.x = spriteJson["x"];
                    region.y = spriteJson["y"];
                    region.width = spriteJson["width"];
                    region.height = spriteJson["height"];
                    
                    // Calculate texture coordinates
                    region.u0 = region.x / static_cast<float>(atlas.width);
                    region.v0 = region.y / static_cast<float>(atlas.height);
                    region.u1 = (region.x + region.width) / static_cast<float>(atlas.width);
                    region.v1 = (region.y + region.height) / static_cast<float>(atlas.height);
                    
                    // Remove extension for sprite name
                    size_t dotPos = filename.find_last_of('.');
                    if (dotPos != std::string::npos) {
                        filename = filename.substr(0, dotPos);
                    }
                    
                    atlas.sprites[filename] = region;
                }
            }
        }
        
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[SpriteManager] Failed to parse atlas metadata: " << e.what() << "\n";
        return false;
    }
}

const SpriteAtlas::SpriteRegion* SpriteManager::findSpriteRegion(const std::string& atlasName, const std::string& spriteName) {
    auto it = m_atlases.find(atlasName);
    if (it != m_atlases.end()) {
        auto spriteIt = it->second.atlas.sprites.find(spriteName);
        if (spriteIt != it->second.atlas.sprites.end()) {
            return &spriteIt->second;
        }
    }
    return nullptr;
}

bool SpriteManager::integrateWithUpscalingPipeline() {
    std::cout << "[SpriteManager] Integrating with upscaling pipeline\n";
    
    // Try to load upscaled sprites from standard paths
    std::vector<std::string> upscalePaths = {
        "assets/sprites_2x",
        "assets/upscaled_2x", 
        "tools/sprite_upscaler/newsh0_atlas_2x",
        "tools/sprite_upscaler/demo_atlas_2x"
    };
    
    for (const auto& path : upscalePaths) {
        if (loadUpscaledSprites(path)) {
            setEnhancedMode(true);
            return true;
        }
    }
    
    std::cout << "[SpriteManager] No upscaled sprites found, using original sprites\n";
    return false;
}

void SpriteManager::applyUpscalingToSprite(Sprite& sprite) const {
    if (m_upscaleFactor > 1) {
        sprite.width *= m_upscaleFactor;
        sprite.height *= m_upscaleFactor;
    }
}

// SpriteManagerManager implementation
SpriteManager& SpriteManagerManager::getInstance() {
    std::lock_guard<std::mutex> lock(s_mutex);
    
    if (!s_instance) {
        s_instance = std::make_unique<SpriteManager>();
    }
    
    return *s_instance;
}

void SpriteManagerManager::initialize() {
    std::lock_guard<std::mutex> lock(s_mutex);
    
    if (s_instance) {
        std::cout << "[SpriteManager] Already initialized\n";
        return;
    }
    
    s_instance = std::make_unique<SpriteManager>();
    s_instance->initialize();
}

void SpriteManagerManager::shutdown() {
    std::lock_guard<std::mutex> lock(s_mutex);
    
    if (s_instance) {
        s_instance->shutdown();
        s_instance.reset();
    }
}

// Convenience functions
void drawGameSprite(const std::string& spriteName, float x, float y) {
    SpriteManagerManager::getInstance().drawSprite(spriteName, x, y);
}

void drawGameSprite(const std::string& spriteName, float x, float y, float scale, float rotation) {
    SpriteManagerManager::getInstance().drawSprite(spriteName, x, y, scale, rotation);
}

void beginSpriteBatch() {
    SpriteManagerManager::getInstance().beginBatch();
}

void endSpriteBatch() {
    SpriteManagerManager::getInstance().endBatch();
}

void setEnhancedSprites(bool enabled) {
    SpriteManagerManager::getInstance().setEnhancedMode(enabled);
}

void setSpriteUpscaleFactor(int factor) {
    SpriteManagerManager::getInstance().setUpscaleFactor(factor);
}

} // namespace tyrian::graphics