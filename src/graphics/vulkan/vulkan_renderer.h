#pragma once

#include <memory>
#include <string>
#include <functional>

namespace tyrian::graphics::vulkan {

class VulkanRenderer {
public:
    VulkanRenderer() = default;
    virtual ~VulkanRenderer() = default;
    
    // Lifecycle
    virtual bool initialize(void* windowHandle) = 0;
    virtual void shutdown() = 0;
    virtual bool beginFrame() = 0;
    virtual void endFrame() = 0;
    virtual void present() = 0;
    
    // Rendering
    virtual void clear(float r = 0.0f, float g = 0.0f, float b = 0.0f, float a = 1.0f) = 0;
    virtual void setViewport(int x, int y, int width, int height) = 0;
    
    // Sprite rendering
    virtual void drawSprite(uint32_t textureId, float x, float y, float width, float height) = 0;
    virtual void drawSpriteRect(uint32_t textureId, float srcX, float srcY, float srcW, float srcH,
                               float dstX, float dstY, float dstW, float dstH) = 0;
    
    // Texture management
    virtual uint32_t createTexture(const void* data, int width, int height, int channels) = 0;
    virtual void updateTexture(uint32_t textureId, const void* data, int width, int height, int channels) = 0;
    virtual void destroyTexture(uint32_t textureId) = 0;
    
    // Status
    [[nodiscard]] virtual bool isInitialized() const = 0;
    [[nodiscard]] virtual std::string getLastError() const = 0;
    
    // Factory
    static std::unique_ptr<VulkanRenderer> create();
};

// Null renderer for when Vulkan is not available
class NullRenderer : public VulkanRenderer {
public:
    bool initialize(void* windowHandle) override { return true; }
    void shutdown() override {}
    bool beginFrame() override { return true; }
    void endFrame() override {}
    void present() override {}
    void clear(float r, float g, float b, float a) override {}
    void setViewport(int x, int y, int width, int height) override {}
    void drawSprite(uint32_t textureId, float x, float y, float width, float height) override {}
    void drawSpriteRect(uint32_t textureId, float srcX, float srcY, float srcW, float srcH,
                       float dstX, float dstY, float dstW, float dstH) override {}
    uint32_t createTexture(const void* data, int width, int height, int channels) override { return 1; }
    void updateTexture(uint32_t textureId, const void* data, int width, int height, int channels) override {}
    void destroyTexture(uint32_t textureId) override {}
    bool isInitialized() const override { return true; }
    std::string getLastError() const override { return ""; }
};

} // namespace tyrian::graphics::vulkan