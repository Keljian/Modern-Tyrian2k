#pragma once

#include <memory>
#include <string>
#include <vector>
#include <cstdint>
#include <mutex>
#include <algorithm>
#include <glm/glm.hpp>
#include <functional>

namespace tyrian::ui {

// UI element types
enum class ElementType {
    None = 0,
    Button,
    Label,
    Panel,
    ProgressBar,
    Slider,
    CheckBox,
    RadioButton,
    TextBox,
    ListBox,
    Image,
    Animation
};

// UI alignment and layout
enum class Alignment {
    Left = 0,
    Center,
    Right,
    Top,
    Middle,
    Bottom
};

enum class LayoutType {
    Absolute = 0,
    Vertical,
    Horizontal,
    Grid,
    Flex
};

// UI state
enum class ElementState {
    Normal = 0,
    Hover,
    Pressed,
    Disabled,
    Focused,
    Selected
};

// Color scheme
struct ColorScheme {
    glm::vec4 primary;        // Main UI color
    glm::vec4 secondary;      // Secondary UI color
    glm::vec4 background;     // Background color
    glm::vec4 text;           // Text color
    glm::vec4 textDisabled;   // Disabled text color
    glm::vec4 accent;         // Accent/highlight color
    glm::vec4 border;         // Border color
    glm::vec4 shadow;         // Shadow color
    float alpha = 1.0f;       // Global alpha
};

// Font configuration
struct FontConfig {
    std::string regularPath;    // Regular font file
    std::string boldPath;       // Bold font file
    std::string italicPath;     // Italic font file
    float baseSize = 16.0f;   // Base font size
    float scaleFactor = 1.0f;  // UI scaling factor
    bool useSDF = true;        // Use signed distance fields
    float sdfSpread = 4.0f;     // SDF spread value
};

// UI element base class
class UIElement {
public:
    UIElement(ElementType type = ElementType::None);
    virtual ~UIElement() = default;
    
    // Position and size
    void setPosition(float x, float y) { m_position = glm::vec2(x, y); }
    void setSize(float width, float height) { m_size = glm::vec2(width, height); }
    [[nodiscard]] glm::vec2 getPosition() const { return m_position; }
    [[nodiscard]] glm::vec2 getSize() const { return m_size; }
    [[nodiscard]] glm::vec4 getBounds() const { return glm::vec4(m_position.x, m_position.y, m_size.x, m_size.y); }
    
    // Visibility and state
    void setVisible(bool visible) { m_visible = visible; }
    void setEnabled(bool enabled) { m_enabled = enabled; }
    void setState(ElementState state) { m_state = state; }
    [[nodiscard]] bool isVisible() const { return m_visible; }
    [[nodiscard]] bool isEnabled() const { return m_enabled; }
    [[nodiscard]] ElementState getState() const { return m_state; }
    
    // Layout
    void setAlignment(Alignment horizontal, Alignment vertical);
    void setPadding(float left, float top, float right, float bottom);
    void setMargin(float left, float top, float right, float bottom);
    
    // Events
    std::function<void()> onClick;
    std::function<void()> onHover;
    std::function<void()> onLeave;
    std::function<void(bool)> onFocusChanged;
    
    // Virtual methods
    virtual void update(float deltaTime) {}
    virtual void render() = 0;
    virtual bool handleInput(float mouseX, float mouseY, bool mouseDown) { return false; }
    
    // Hierarchy
    void addChild(std::shared_ptr<UIElement> child);
    void removeChild(std::shared_ptr<UIElement> child);
    [[nodiscard]] std::shared_ptr<UIElement> getParent() const { return m_parent.lock(); }
    [[nodiscard]] const std::vector<std::shared_ptr<UIElement>>& getChildren() const { return m_children; }

protected:
    ElementType m_type;
    glm::vec2 m_position{0.0f};
    glm::vec2 m_size{0.0f};
    bool m_visible = true;
    bool m_enabled = true;
    ElementState m_state = ElementState::Normal;
    
    // Layout properties
    Alignment m_horizontalAlign = Alignment::Left;
    Alignment m_verticalAlign = Alignment::Top;
    glm::vec4 m_padding{0.0f};  // left, top, right, bottom
    glm::vec4 m_margin{0.0f};   // left, top, right, bottom
    
    // Hierarchy
    std::weak_ptr<UIElement> m_parent;
    std::vector<std::shared_ptr<UIElement>> m_children;
};

// Button element
class Button : public UIElement {
public:
    Button(const std::string& text = "");
    
    void setText(const std::string& text) { m_text = text; }
    void setIcon(uint32_t textureId) { m_iconTextureId = textureId; }
    void setToggleMode(bool toggle) { m_isToggle = toggle; }
    void setToggled(bool toggled) { m_toggled = toggled; }
    
    [[nodiscard]] const std::string& getText() const { return m_text; }
    [[nodiscard]] bool isToggled() const { return m_toggled; }
    
    void render() override;
    bool handleInput(float mouseX, float mouseY, bool mouseDown) override;

private:
    std::string m_text;
    uint32_t m_iconTextureId = 0;
    bool m_isToggle = false;
    bool m_toggled = false;
    float m_animationTime = 0.0f;
};

// Label element
class Label : public UIElement {
public:
    Label(const std::string& text = "");
    
    void setText(const std::string& text) { m_text = text; }
    void setFontSize(float size) { m_fontSize = size; }
    void setColor(const glm::vec4& color) { m_color = color; }
    void setWordWrap(bool wrap) { m_wordWrap = wrap; }
    
    [[nodiscard]] const std::string& getText() const { return m_text; }
    [[nodiscard]] float getFontSize() const { return m_fontSize; }
    [[nodiscard]] const glm::vec4& getColor() const { return m_color; }
    
    void render() override;

private:
    std::string m_text;
    float m_fontSize = 16.0f;
    glm::vec4 m_color{1.0f};
    bool m_wordWrap = false;
};

// Panel element
class Panel : public UIElement {
public:
    Panel();
    
    void setColor(const glm::vec4& color) { m_color = color; }
    void setBorder(float width, const glm::vec4& color);
    void setRoundedCorners(float radius) { m_cornerRadius = radius; }
    void setScrollable(bool scrollable) { m_scrollable = scrollable; }
    
    void render() override;
    bool handleInput(float mouseX, float mouseY, bool mouseDown) override;

private:
    glm::vec4 m_color{0.2f, 0.2f, 0.2f, 0.8f};
    float m_borderWidth = 0.0f;
    glm::vec4 m_borderColor{0.0f};
    float m_cornerRadius = 0.0f;
    bool m_scrollable = false;
    glm::vec2 m_scrollOffset{0.0f};
};

// Progress bar
class ProgressBar : public UIElement {
public:
    ProgressBar();
    
    void setValue(float value) { m_value = std::clamp(value, 0.0f, 1.0f); }
    void setRange(float min, float max) { m_minValue = min; m_maxValue = max; }
    void setColor(const glm::vec4& color) { m_color = color; }
    void setBackgroundColor(const glm::vec4& color) { m_backgroundColor = color; }
    
    [[nodiscard]] float getValue() const { return m_value; }
    [[nodiscard]] float getMinValue() const { return m_minValue; }
    [[nodiscard]] float getMaxValue() const { return m_maxValue; }
    
    void render() override;

private:
    float m_value = 0.0f;
    float m_minValue = 0.0f;
    float m_maxValue = 1.0f;
    glm::vec4 m_color{0.2f, 0.8f, 0.2f, 1.0f};
    glm::vec4 m_backgroundColor{0.1f, 0.1f, 0.1f, 0.8f};
};

// UI Manager
class UIManager {
public:
    UIManager();
    ~UIManager();
    
    // Lifecycle
    bool initialize(int width, int height);
    void shutdown();
    void resize(int width, int height);
    
    // Element management
    void addElement(std::shared_ptr<UIElement> element);
    void removeElement(std::shared_ptr<UIElement> element);
    void clearElements();
    
    // Input handling
    void update(float deltaTime);
    void render();
    bool handleMouseInput(float x, float y, bool leftButton, bool rightButton);
    bool handleKeyInput(int key, bool pressed);
    
    // Theming and accessibility
    void setColorScheme(const ColorScheme& scheme);
    void setFontConfig(const FontConfig& config);
    void setUIScale(float scale);
    void setHighContrastMode(bool enabled);
    void setColorBlindMode(int mode);  // 0=none, 1=protanopia, 2=deuteranopia, 3=tritanopia
    
    // Layout management
    void setLayout(LayoutType type);
    void updateLayout();
    
    // Accessibility
    void enableScreenReader(bool enabled);
    void setKeyboardNavigation(bool enabled);
    void setReducedMotion(bool enabled);
    
    // Status
    [[nodiscard]] bool isInitialized() const { return m_initialized; }
    [[nodiscard]] float getUIScale() const { return m_uiScale; }
    [[nodiscard]] const ColorScheme& getColorScheme() const { return m_colorScheme; }

private:
    std::vector<std::shared_ptr<UIElement>> m_elements;
    std::shared_ptr<UIElement> m_focusedElement;
    
    // Screen and rendering
    int m_width, m_height;
    bool m_initialized = false;
    
    // Theming
    ColorScheme m_colorScheme;
    FontConfig m_fontConfig;
    float m_uiScale = 1.0f;
    
    // Accessibility
    bool m_highContrastMode = false;
    int m_colorBlindMode = 0;
    bool m_screenReaderEnabled = false;
    bool m_keyboardNavigation = false;
    bool m_reducedMotion = false;
    
    // Layout
    LayoutType m_layoutType = LayoutType::Vertical;
    
    // Input state
    glm::vec2 m_mousePosition{0.0f};
    bool m_mouseLeftButton = false;
    bool m_mouseRightButton = false;
    
    // Internal methods
    void updateFocus(float mouseX, float mouseY);
    void renderElement(std::shared_ptr<UIElement> element);
    void applyColorBlindCorrection(glm::vec4& color) const;
    glm::vec4 getHighContrastColor(const glm::vec4& baseColor) const;
};

// Preset UI configurations
namespace Presets {
    ColorScheme createClassicColorScheme();
    ColorScheme createModernColorScheme();
    ColorScheme createHighContrastScheme();
    ColorScheme createColorBlindScheme(int type);
    
    FontConfig createDefaultFontConfig();
    FontConfig createLargeFontConfig();
    FontConfig createAccessibilityFontConfig();
}

// Manager access
class UIManagerManager {
public:
    static UIManager& getInstance();
    static void initialize(int width, int height);
    static void shutdown();
    
private:
    static std::unique_ptr<UIManager> s_instance;
    static std::mutex s_mutex;
};

// Convenience functions
void initializeUI(int width, int height);
void shutdownUI();
void addUIElement(std::shared_ptr<UIElement> element);
void renderUI();
bool handleUIMouseInput(float x, float y, bool leftButton, bool rightButton);
void setUIScale(float scale);
void enableHighContrastMode(bool enabled);
void setColorBlindMode(int mode);

} // namespace tyrian::ui