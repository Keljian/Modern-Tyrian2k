#include "ui_system.h"
#include "core/feature_flags.h"
#include <iostream>
#include <algorithm>
#include <cmath>

namespace tyrian::ui {

// Static manager instance
std::unique_ptr<UIManager> UIManagerManager::s_instance;
std::mutex UIManagerManager::s_mutex;

// UIElement base implementation
UIElement::UIElement(ElementType type) : m_type(type) {}

void UIElement::setAlignment(Alignment horizontal, Alignment vertical) {
    m_horizontalAlign = horizontal;
    m_verticalAlign = vertical;
}

void UIElement::setPadding(float left, float top, float right, float bottom) {
    m_padding = glm::vec4(left, top, right, bottom);
}

void UIElement::setMargin(float left, float top, float right, float bottom) {
    m_margin = glm::vec4(left, top, right, bottom);
}

void UIElement::addChild(std::shared_ptr<UIElement> child) {
    child->m_parent = shared_from_this();
    m_children.push_back(child);
}

void UIElement::removeChild(std::shared_ptr<UIElement> child) {
    auto it = std::remove(m_children.begin(), m_children.end(), child);
    if (it != m_children.end()) {
        m_children.erase(it, m_children.end());
        child->m_parent.reset();
    }
}

// Button implementation
Button::Button(const std::string& text) : UIElement(ElementType::Button), m_text(text) {}

void Button::render() {
    glm::vec4 bounds = getBounds();
    
    // Set button color based on state
    glm::vec4 bgColor = m_backgroundColor;
    glm::vec4 textColor = m_textColor;
    
    switch (m_state) {
        case ElementState::Normal:
            // Use default colors
            break;
        case ElementState::Hover:
            bgColor = glm::vec4(0.3f, 0.6f, 1.0f, 1.0f);  // Light blue
            textColor = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);  // White
            break;
        case ElementState::Pressed:
            bgColor = glm::vec4(0.2f, 0.4f, 0.8f, 1.0f);  // Darker blue
            textColor = glm::vec4(0.9f, 0.9f, 0.9f, 1.0f);  // Light gray
            break;
        case ElementState::Disabled:
            bgColor = glm::vec4(0.3f, 0.3f, 0.3f, 0.5f);  // Gray, semi-transparent
            textColor = glm::vec4(0.5f, 0.5f, 0.5f, 1.0f);  // Dark gray
            break;
    }
    
    if (m_toggled) {
        bgColor = glm::vec4(0.2f, 0.8f, 0.3f, 1.0f);  // Green when toggled
    }
    
    // Render button background
    if (m_renderer) {
        m_renderer->drawRect(bounds.x, bounds.y, bounds.z, bounds.w, bgColor);
        
        // Draw border if enabled
        if (m_borderWidth > 0) {
            m_renderer->drawRectBorder(bounds.x, bounds.y, bounds.z, bounds.w, 
                                      m_borderWidth, m_borderColor);
        }
        
        // Render text centered in button
        float textX = bounds.x + bounds.z * 0.5f;
        float textY = bounds.y + bounds.w * 0.5f;
        m_renderer->drawText(m_text, textX, textY, textColor, m_fontSize, 
                            TextAlignment::Center);
    }
}

bool Button::handleInput(float mouseX, float mouseY, bool mouseDown) {
    glm::vec4 bounds = getBounds();
    
    bool isInside = mouseX >= bounds.x && mouseX <= bounds.x + bounds.z &&
                    mouseY >= bounds.y && mouseY <= bounds.y + bounds.w;
    
    ElementState newState = m_state;
    
    if (isInside) {
        if (mouseDown) {
            newState = ElementState::Pressed;
        } else {
            newState = ElementState::Hover;
        }
    } else {
        newState = ElementState::Normal;
    }
    
    if (newState != m_state) {
        m_state = newState;
        
        // Trigger events
        if (m_state == ElementState::Hover && onHover) {
            onHover();
        }
        if (m_state == ElementState::Pressed && mouseDown && onClick) {
            if (m_isToggle) {
                m_toggled = !m_toggled;
            }
            onClick();
        }
    }
    
    return isInside && mouseDown;
}

// Label implementation
Label::Label(const std::string& text) : UIElement(ElementType::Label), m_text(text) {}

void Label::render() {
    glm::vec4 bounds = getBounds();
    
    if (m_renderer) {
        // Render text at the label position with specified alignment
        float textX = bounds.x;
        float textY = bounds.y;
        
        switch (m_textAlignment) {
            case TextAlignment::Left:
                textX = bounds.x;
                break;
            case TextAlignment::Center:
                textX = bounds.x + bounds.z * 0.5f;
                break;
            case TextAlignment::Right:
                textX = bounds.x + bounds.z;
                break;
        }
        
        textY = bounds.y + bounds.w * 0.5f;  // Center vertically
        
        m_renderer->drawText(m_text, textX, textY, m_textColor, m_fontSize, m_textAlignment);
    }
}

// Panel implementation
Panel::Panel() : UIElement(ElementType::Panel) {}

void Panel::setColor(const glm::vec4& color) {
    m_color = color;
}

void Panel::setBorder(float width, const glm::vec4& color) {
    m_borderWidth = width;
    m_borderColor = color;
}

void Panel::setRoundedCorners(float radius) {
    m_cornerRadius = radius;
}

void Panel::setScrollable(bool scrollable) {
    m_scrollable = scrollable;
}

void Panel::render() {
    glm::vec4 bounds = getBounds();
    
    if (m_renderer) {
        // Render panel background
        if (m_color.a > 0.0f) {
            if (m_cornerRadius > 0.0f) {
                m_renderer->drawRoundedRect(bounds.x, bounds.y, bounds.z, bounds.w, 
                                           m_cornerRadius, m_color);
            } else {
                m_renderer->drawRect(bounds.x, bounds.y, bounds.z, bounds.w, m_color);
            }
        }
        
        // Render border if enabled
        if (m_borderWidth > 0.0f) {
            if (m_cornerRadius > 0.0f) {
                m_renderer->drawRoundedRectBorder(bounds.x, bounds.y, bounds.z, bounds.w,
                                                 m_cornerRadius, m_borderWidth, m_borderColor);
            } else {
                m_renderer->drawRectBorder(bounds.x, bounds.y, bounds.z, bounds.w,
                                          m_borderWidth, m_borderColor);
            }
        }
        
        // Set up scissor rect for clipping children
        if (m_clipChildren) {
            m_renderer->setScissorRect(bounds.x, bounds.y, bounds.z, bounds.w);
        }
    }
    
    // Render children
    for (auto& child : m_children) {
        child->render();
    }
    
    // Restore scissor rect
    if (m_clipChildren && m_renderer) {
        m_renderer->resetScissorRect();
    }
}

bool Panel::handleInput(float mouseX, float mouseY, bool mouseDown) {
    // Handle scrolling if scrollable
    if (m_scrollable && mouseDown) {
        // Calculate scroll delta based on mouse movement
        static float lastMouseY = mouseY;
        float scrollDelta = mouseY - lastMouseY;
        lastMouseY = mouseY;
        
        // Update scroll position
        m_scrollPosition.y -= scrollDelta;
        
        // Clamp scroll position
        float maxScroll = std::max(0.0f, m_contentHeight - m_size.y);
        m_scrollPosition.y = std::clamp(m_scrollPosition.y, 0.0f, maxScroll);
        
        // Update child positions based on scroll
        for (auto& child : m_children) {
            glm::vec2 childPos = child->getPosition();
            child->setPosition(glm::vec2(childPos.x, childPos.y - scrollDelta));
        }
    }
    
    // Pass input to children
    for (auto& child : m_children) {
        if (child->handleInput(mouseX, mouseY, mouseDown)) {
            return true;
        }
    }
    
    return false;
}

// ProgressBar implementation
ProgressBar::ProgressBar() : UIElement(ElementType::ProgressBar) {}

void ProgressBar::setValue(float value) {
    m_value = std::clamp(value, 0.0f, 1.0f);
}

void ProgressBar::setRange(float min, float max) {
    m_minValue = min;
    m_maxValue = max;
}

void ProgressBar::setColor(const glm::vec4& color) {
    m_color = color;
}

void ProgressBar::setBackgroundColor(const glm::vec4& color) {
    m_backgroundColor = color;
}

void ProgressBar::render() {
    glm::vec4 bounds = getBounds();
    float fillWidth = bounds.z * ((m_value - m_minValue) / (m_maxValue - m_minValue));
    
    if (m_renderer) {
        // Render background
        m_renderer->drawRect(bounds.x, bounds.y, bounds.z, bounds.w, m_backgroundColor);
        
        // Render fill
        if (fillWidth > 0.0f) {
            m_renderer->drawRect(bounds.x, bounds.y, fillWidth, bounds.w, m_color);
        }
        
        // Render border if enabled
        if (m_borderWidth > 0.0f) {
            m_renderer->drawRectBorder(bounds.x, bounds.y, bounds.z, bounds.w,
                                      m_borderWidth, m_borderColor);
        }
        
        // Render text if provided
        if (!m_text.empty()) {
            float percentage = ((m_value - m_minValue) / (m_maxValue - m_minValue)) * 100.0f;
            std::string progressText = m_text + " " + std::to_string(static_cast<int>(percentage)) + "%";
            
            float textX = bounds.x + bounds.z * 0.5f;
            float textY = bounds.y + bounds.w * 0.5f;
            m_renderer->drawText(progressText, textX, textY, m_textColor, 
                                m_fontSize, TextAlignment::Center);
        }
    }
}

// UIManager implementation
UIManager::UIManager() = default;

UIManager::~UIManager() {
    shutdown();
}

bool UIManager::initialize(int width, int height) {
    std::cout << "[UI] Initializing UI manager\n";
    std::cout << "[UI] Resolution: " << width << "x" << height << "\n";
    
    m_width = width;
    m_height = height;
    
    // Set default color scheme
    setColorScheme(Presets::createClassicColorScheme());
    
    // Set default font config
    setFontConfig(Presets::createDefaultFontConfig());
    
    // Set default UI scale based on resolution
    if (width >= 1920) {
        setUIScale(1.5f);
    } else if (width >= 1280) {
        setUIScale(1.25f);
    } else {
        setUIScale(1.0f);
    }
    
    m_initialized = true;
    std::cout << "[UI] UI scale: " << m_uiScale << "x\n";
    std::cout << "[UI] High contrast: " << (m_highContrastMode ? "ENABLED" : "DISABLED") << "\n";
    std::cout << "[UI] Color blind mode: " << m_colorBlindMode << "\n";
    
    return true;
}

void UIManager::shutdown() {
    if (!m_initialized) return;
    
    std::cout << "[UI] Shutting down UI manager\n";
    clearElements();
    m_initialized = false;
}

void UIManager::resize(int width, int height) {
    m_width = width;
    m_height = height;
    
    // Update UI scale based on new resolution
    if (width >= 1920) {
        setUIScale(1.5f);
    } else if (width >= 1280) {
        setUIScale(1.25f);
    } else {
        setUIScale(1.0f);
    }
    
    updateLayout();
}

void UIManager::addElement(std::shared_ptr<UIElement> element) {
    m_elements.push_back(element);
    updateLayout();
}

void UIManager::removeElement(std::shared_ptr<UIElement> element) {
    auto it = std::remove(m_elements.begin(), m_elements.end(), element);
    if (it != m_elements.end()) {
        m_elements.erase(it, m_elements.end());
        updateLayout();
    }
}

void UIManager::clearElements() {
    m_elements.clear();
    m_focusedElement.reset();
}

void UIManager::update(float deltaTime) {
    if (!m_initialized) return;
    
    // Update all elements
    for (auto& element : m_elements) {
        element->update(deltaTime);
    }
    
    // Update animations
    for (auto& anim : m_animations) {
        anim.currentTime += deltaTime;
        if (anim.currentTime >= anim.duration) {
            anim.currentTime = anim.duration;
            anim.completed = true;
        }
        
        // Calculate animation progress (0.0 to 1.0)
        float progress = anim.currentTime / anim.duration;
        
        // Apply easing function
        float easedProgress = 0.0f;
        switch (anim.easing) {
            case AnimationEasing::Linear:
                easedProgress = progress;
                break;
            case AnimationEasing::EaseIn:
                easedProgress = progress * progress;
                break;
            case AnimationEasing::EaseOut:
                easedProgress = 1.0f - (1.0f - progress) * (1.0f - progress);
                break;
            case AnimationEasing::EaseInOut:
                easedProgress = progress < 0.5f 
                    ? 2.0f * progress * progress 
                    : 1.0f - 2.0f * (1.0f - progress) * (1.0f - progress);
                break;
        }
        
        // Apply animation to target element
        if (auto element = anim.targetElement.lock()) {
            switch (anim.property) {
                case AnimationProperty::Position:
                    element->setPosition(anim.startValue + (anim.endValue - anim.startValue) * easedProgress);
                    break;
                case AnimationProperty::Scale:
                    element->setScale(anim.startValue + (anim.endValue - anim.startValue) * easedProgress);
                    break;
                case AnimationProperty::Opacity:
                    element->setOpacity(anim.startValue + (anim.endValue - anim.startValue) * easedProgress);
                    break;
            }
        }
    }
    
    // Remove completed animations
    m_animations.erase(
        std::remove_if(m_animations.begin(), m_animations.end(),
                      [](const Animation& anim) { return anim.completed; }),
        m_animations.end());
}

void UIManager::render() {
    if (!m_initialized) return;
    
    // Render all elements
    for (auto& element : m_elements) {
        if (element->isVisible()) {
            renderElement(element);
        }
    }
}

bool UIManager::handleMouseInput(float x, float y, bool leftButton, bool rightButton) {
    if (!m_initialized) return false;
    
    m_mousePosition = glm::vec2(x, y);
    m_mouseLeftButton = leftButton;
    m_mouseRightButton = rightButton;
    
    // Update focus
    updateFocus(x, y);
    
    // Handle input for all elements
    for (auto& element : m_elements) {
        if (element->isEnabled() && element->handleInput(x, y, leftButton)) {
            return true;
        }
    }
    
    return false;
}

bool UIManager::handleKeyInput(int key, bool pressed) {
    if (!m_initialized || !m_keyboardNavigation) return false;
    
    // Handle keyboard navigation
    switch (key) {
        case SDLK_TAB:
            if (pressed) {
                navigateNext();
            }
            return true;
            
        case SDLK_RETURN:
        case SDLK_SPACE:
            if (pressed && m_focusedElement) {
                if (auto button = std::dynamic_pointer_cast<Button>(m_focusedElement)) {
                    button->click();
                    return true;
                }
            }
            break;
            
        case SDLK_UP:
        case SDLK_LEFT:
            if (pressed) {
                navigatePrevious();
                return true;
            }
            break;
            
        case SDLK_DOWN:
        case SDLK_RIGHT:
            if (pressed) {
                navigateNext();
                return true;
            }
            break;
    }
    
    return false;
}

void UIManager::setColorScheme(const ColorScheme& scheme) {
    m_colorScheme = scheme;
    std::cout << "[UI] Color scheme updated\n";
}

void UIManager::setFontConfig(const FontConfig& config) {
    m_fontConfig = config;
    std::cout << "[UI] Font configuration updated\n";
}

void UIManager::setUIScale(float scale) {
    m_uiScale = std::clamp(scale, 0.5f, 3.0f);
    std::cout << "[UI] UI scale set to: " << m_uiScale << "x\n";
}

void UIManager::setHighContrastMode(bool enabled) {
    m_highContrastMode = enabled;
    std::cout << "[UI] High contrast mode: " << (enabled ? "ENABLED" : "DISABLED") << "\n";
}

void UIManager::setColorBlindMode(int mode) {
    m_colorBlindMode = std::clamp(mode, 0, 3);
    const char* modes[] = {"None", "Protanopia", "Deuteranopia", "Tritanopia"};
    std::cout << "[UI] Color blind mode: " << modes[m_colorBlindMode] << "\n";
}

void UIManager::enableScreenReader(bool enabled) {
    m_screenReaderEnabled = enabled;
    std::cout << "[UI] Screen reader: " << (enabled ? "ENABLED" : "DISABLED") << "\n";
}

void UIManager::setKeyboardNavigation(bool enabled) {
    m_keyboardNavigation = enabled;
    std::cout << "[UI] Keyboard navigation: " << (enabled ? "ENABLED" : "DISABLED") << "\n";
}

void UIManager::setReducedMotion(bool enabled) {
    m_reducedMotion = enabled;
    std::cout << "[UI] Reduced motion: " << (enabled ? "ENABLED" : "DISABLED") << "\n";
}

void UIManager::setLayout(LayoutType type) {
    m_layoutType = type;
    updateLayout();
}

void UIManager::updateLayout() {
    switch (m_layoutType) {
        case LayoutType::Absolute:
            // Elements use their absolute positions
            break;
            
        case LayoutType::Vertical:
            {
                float currentY = 20.0f * m_uiScale;
                float centerX = static_cast<float>(m_width) * 0.5f;
                
                for (auto& element : m_elements) {
                    glm::vec2 size = element->getSize() * m_uiScale;
                    element->setPosition(glm::vec2(centerX - size.x * 0.5f, currentY));
                    element->setSize(size);
                    currentY += size.y + (10.0f * m_uiScale);
                }
            }
            break;
            
        case LayoutType::Horizontal:
            {
                float currentX = 20.0f * m_uiScale;
                float centerY = static_cast<float>(m_height) * 0.5f;
                
                for (auto& element : m_elements) {
                    glm::vec2 size = element->getSize() * m_uiScale;
                    element->setPosition(glm::vec2(currentX, centerY - size.y * 0.5f));
                    element->setSize(size);
                    currentX += size.x + (10.0f * m_uiScale);
                }
            }
            break;
            
        case LayoutType::Grid:
            {
                const int columns = 3;
                const float padding = 20.0f * m_uiScale;
                float cellWidth = (static_cast<float>(m_width) - padding * (columns + 1)) / columns;
                float cellHeight = 100.0f * m_uiScale;
                
                int col = 0, row = 0;
                for (auto& element : m_elements) {
                    float x = padding + col * (cellWidth + padding);
                    float y = padding + row * (cellHeight + padding);
                    
                    element->setPosition(glm::vec2(x, y));
                    element->setSize(glm::vec2(cellWidth, cellHeight));
                    
                    col++;
                    if (col >= columns) {
                        col = 0;
                        row++;
                    }
                }
            }
            break;
    }
    
    std::cout << "[UI] Layout updated (" << static_cast<int>(m_layoutType) << ")\n";
}

void UIManager::updateFocus(float mouseX, float mouseY) {
    std::shared_ptr<UIElement> newFocusedElement;
    
    // Find element under mouse
    for (auto& element : m_elements) {
        if (element->isEnabled()) {
            glm::vec4 bounds = element->getBounds();
            if (mouseX >= bounds.x && mouseX <= bounds.x + bounds.z &&
                mouseY >= bounds.y && mouseY <= bounds.y + bounds.w) {
                newFocusedElement = element;
                break;
            }
        }
    }
    
    // Update focus state
    if (newFocusedElement != m_focusedElement) {
        if (m_focusedElement) {
            m_focusedElement->setState(ElementState::Normal);
            if (m_focusedElement->onFocusChanged) {
                m_focusedElement->onFocusChanged(false);
            }
        }
        
        m_focusedElement = newFocusedElement;
        
        if (m_focusedElement) {
            m_focusedElement->setState(ElementState::Focused);
            if (m_focusedElement->onFocusChanged) {
                m_focusedElement->onFocusChanged(true);
            }
        }
    }
}

void UIManager::renderElement(std::shared_ptr<UIElement> element) {
    // Apply color blind correction if needed
    if (m_colorBlindMode > 0) {
        // Store original colors and apply correction
        if (auto button = std::dynamic_pointer_cast<Button>(element)) {
            glm::vec4 correctedBgColor = button->getBackgroundColor();
            glm::vec4 correctedTextColor = button->getTextColor();
            
            applyColorBlindCorrection(correctedBgColor);
            applyColorBlindCorrection(correctedTextColor);
            
            button->setBackgroundColor(correctedBgColor);
            button->setTextColor(correctedTextColor);
        }
    }
    
    // Apply high contrast if needed
    if (m_highContrastMode) {
        if (auto button = std::dynamic_pointer_cast<Button>(element)) {
            glm::vec4 highContrastBg = getHighContrastColor(button->getBackgroundColor());
            glm::vec4 highContrastText = getHighContrastColor(button->getTextColor());
            
            button->setBackgroundColor(highContrastBg);
            button->setTextColor(highContrastText);
        }
    }
    
    element->render();
}

void UIManager::applyColorBlindCorrection(glm::vec4& color) const {
    switch (m_colorBlindMode) {
        case 1: // Protanopia
            // Red-blind: convert reds to grays
            color.r = (color.g + color.b) * 0.5f;
            break;
        case 2: // Deuteranopia
            // Green-blind: convert greens to yellows
            color.g = (color.r + color.b) * 0.5f;
            break;
        case 3: // Tritanopia
            // Blue-blind: convert blues to cyans
            color.b = (color.r + color.g) * 0.5f;
            break;
        default:
            break;
    }
}

glm::vec4 UIManager::getHighContrastColor(const glm::vec4& baseColor) const {
    // Convert to high contrast colors
    float luminance = 0.299f * baseColor.r + 0.587f * baseColor.g + 0.114f * baseColor.b;
    
    if (luminance > 0.5f) {
        return glm::vec4(1.0f, 1.0f, 1.0f, baseColor.a);  // White
    } else {
        return glm::vec4(0.0f, 0.0f, 0.0f, baseColor.a);  // Black
    }
}

// Preset implementations
namespace Presets {

ColorScheme createClassicColorScheme() {
    ColorScheme scheme;
    scheme.primary = glm::vec4(0.2f, 0.4f, 0.8f, 1.0f);      // Blue
    scheme.secondary = glm::vec4(0.6f, 0.6f, 0.6f, 1.0f);    // Gray
    scheme.background = glm::vec4(0.1f, 0.1f, 0.1f, 0.9f);    // Dark gray
    scheme.text = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);        // White
    scheme.textDisabled = glm::vec4(0.5f, 0.5f, 0.5f, 1.0f);  // Medium gray
    scheme.accent = glm::vec4(0.8f, 0.4f, 0.2f, 1.0f);      // Orange
    scheme.border = glm::vec4(0.4f, 0.4f, 0.4f, 1.0f);      // Medium gray
    scheme.shadow = glm::vec4(0.0f, 0.0f, 0.0f, 0.5f);      // Transparent black
    return scheme;
}

ColorScheme createModernColorScheme() {
    ColorScheme scheme;
    scheme.primary = glm::vec4(0.0f, 0.7f, 1.0f, 1.0f);      // Cyan
    scheme.secondary = glm::vec4(0.8f, 0.8f, 0.8f, 1.0f);    // Light gray
    scheme.background = glm::vec4(0.05f, 0.05f, 0.1f, 1.0f);  // Very dark blue
    scheme.text = glm::vec4(0.95f, 0.95f, 0.95f, 1.0f);  // Off-white
    scheme.textDisabled = glm::vec4(0.4f, 0.4f, 0.4f, 1.0f);  // Medium gray
    scheme.accent = glm::vec4(1.0f, 0.5f, 0.0f, 1.0f);      // Yellow
    scheme.border = glm::vec4(0.3f, 0.3f, 0.3f, 1.0f);      // Dark gray
    scheme.shadow = glm::vec4(0.0f, 0.0f, 0.0f, 0.3f);      // Transparent black
    return scheme;
}

ColorScheme createHighContrastScheme() {
    ColorScheme scheme;
    scheme.primary = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);      // Black
    scheme.secondary = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);    // White
    scheme.background = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);  // Black
    scheme.text = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);        // White
    scheme.textDisabled = glm::vec4(0.5f, 0.5f, 0.5f, 1.0f);  // Gray
    scheme.accent = glm::vec4(1.0f, 1.0f, 0.0f, 1.0f);      // Yellow
    scheme.border = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);      // White
    scheme.shadow = glm::vec4(0.0f, 0.0f, 0.0f, 0.5f);      // Transparent black
    return scheme;
}

ColorScheme createColorBlindScheme(int type) {
    ColorScheme base = createClassicColorScheme();
    
    // Adjust colors for color blindness
    switch (type) {
        case 1: // Protanopia
            base.primary.g = (base.primary.r + base.primary.b) * 0.5f;
            break;
        case 2: // Deuteranopia
            base.primary.r = (base.primary.g + base.primary.b) * 0.5f;
            break;
        case 3: // Tritanopia
            base.primary.b = (base.primary.r + base.primary.g) * 0.5f;
            break;
    }
    
    return base;
}

FontConfig createDefaultFontConfig() {
    FontConfig config;
    config.baseSize = 16.0f;
    config.scaleFactor = 1.0f;
    config.useSDF = true;
    config.sdfSpread = 4.0f;
    config.regularPath = "fonts/default.ttf";
    config.boldPath = "fonts/default_bold.ttf";
    config.italicPath = "fonts/default_italic.ttf";
    return config;
}

FontConfig createLargeFontConfig() {
    FontConfig config = createDefaultFontConfig();
    config.baseSize = 20.0f;
    config.scaleFactor = 1.25f;
    return config;
}

FontConfig createAccessibilityFontConfig() {
    FontConfig config = createDefaultFontConfig();
    config.baseSize = 18.0f;
    config.scaleFactor = 1.5f;
    config.regularPath = "fonts/accessibility.ttf";
    return config;
}

} // namespace Presets

// UIManagerManager implementation
UIManager& UIManagerManager::getInstance() {
    std::lock_guard<std::mutex> lock(s_mutex);
    
    if (!s_instance) {
        s_instance = std::make_unique<UIManager>();
    }
    
    return *s_instance;
}

void UIManagerManager::initialize(int width, int height) {
    std::lock_guard<std::mutex> lock(s_mutex);
    
    if (s_instance) {
        std::cout << "[UI] Already initialized\n";
        return;
    }
    
    s_instance = std::make_unique<UIManager>();
    s_instance->initialize(width, height);
}

void UIManagerManager::shutdown() {
    std::lock_guard<std::mutex> lock(s_mutex);
    
    if (s_instance) {
        s_instance->shutdown();
        s_instance.reset();
    }
}

// Convenience functions
void initializeUI(int width, int height) {
    UIManagerManager::getInstance().initialize(width, height);
}

void shutdownUI() {
    UIManagerManager::getInstance().shutdown();
}

void addUIElement(std::shared_ptr<UIElement> element) {
    UIManagerManager::getInstance().addElement(element);
}

void renderUI() {
    UIManagerManager::getInstance().render();
}

bool handleUIMouseInput(float x, float y, bool leftButton, bool rightButton) {
    return UIManagerManager::getInstance().handleMouseInput(x, y, leftButton, rightButton);
}

void setUIScale(float scale) {
    UIManagerManager::getInstance().setUIScale(scale);
}

void enableHighContrastMode(bool enabled) {
    UIManagerManager::getInstance().setHighContrastMode(enabled);
}

void setColorBlindMode(int mode) {
    UIManagerManager::getInstance().setColorBlindMode(mode);
}

} // namespace tyrian::ui