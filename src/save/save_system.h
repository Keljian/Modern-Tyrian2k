#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <memory>
#include <mutex>
#include <fstream>

namespace tyrian::save {

// Save file format versions
enum class SaveVersion : uint16_t {
    V1_0 = 0x0100,  // Original Tyrian save format
    V2_0 = 0x0200,  // Enhanced format with modern features
    Current = V2_0
};

// Comparison operators for SaveVersion
inline bool operator==(SaveVersion lhs, uint16_t rhs) { return static_cast<uint16_t>(lhs) == rhs; }
inline bool operator==(uint16_t lhs, SaveVersion rhs) { return lhs == static_cast<uint16_t>(rhs); }
inline bool operator!=(SaveVersion lhs, uint16_t rhs) { return !(lhs == rhs); }
inline bool operator!=(uint16_t lhs, SaveVersion rhs) { return !(lhs == rhs); }
inline bool operator==(SaveVersion lhs, SaveVersion rhs) { return static_cast<uint16_t>(lhs) == static_cast<uint16_t>(rhs); }
inline bool operator!=(SaveVersion lhs, SaveVersion rhs) { return !(lhs == rhs); }

// Save data structures (exact original format)
struct OriginalSaveData {
    // Header
    uint16_t version = static_cast<uint16_t>(SaveVersion::V1_0);
    uint16_t checksum = 0;
    char playerName[32] = {0};
    
    // Game state
    uint8_t currentLevel;
    uint8_t currentEpisode;
    uint8_t difficulty;
    uint8_t lives;
    uint8_t continues;
    
    // Player data (exact original structure)
    struct {
        int32_t x, y;
        int32_t x_velocity, y_velocity;
        uint8_t shield, shield_max;
        uint8_t armor;
        uint8_t invulnerable_ticks;
        uint8_t is_alive;
        uint8_t exploding_ticks;
        uint32_t cash;
        uint8_t front_weapon_id;
        uint8_t front_weapon_power;
        uint8_t rear_weapon_id;
        uint8_t rear_weapon_power;
        uint8_t special_weapon;
        uint8_t special_power;
        uint8_t is_dragonwing;
        uint8_t purple_balls_needed;
        uint8_t shot_hit_area_x, shot_hit_area_y;
        int32_t last_x_shot_move, last_y_shot_move;
        int32_t last_x_move, last_y_move;
        uint8_t old_x[20], old_y[20];
    } player;
    
    // Score and progress
    uint32_t score;
    uint32_t highScore;
    uint32_t totalScore;
    uint8_t levelsCompleted[20];  // 20 levels per episode
    uint8_t episodesCompleted[5];   // 5 episodes
    
    // Game settings
    uint8_t soundEnabled;
    uint8_t musicEnabled;
    uint8_t inputDevice;  // 0=keyboard, 1=joystick
    uint8_t difficultySetting;
    
    // Time played
    uint32_t playTime;  // Total seconds played
    
    // Reserved for future expansion
    uint8_t reserved[64];
};

// Enhanced save data with modern features
struct EnhancedSaveData {
    // Original data (for backward compatibility)
    OriginalSaveData original;
    
    // Enhanced header
    uint16_t enhancedVersion = static_cast<uint16_t>(SaveVersion::V2_0);
    uint16_t modernFeatures;
    
    // Modern game state
    struct {
        float uiScale;           // UI scaling factor
        uint8_t postProcessing;   // Post-processing effects enabled
        uint8_t particleEffects;   // Particle effects enabled
        uint8_t enhancedSprites;   // Enhanced sprites enabled
        uint8_t modernAudio;       // Modern audio enabled
        uint8_t spatialAudio;      // Spatial audio enabled
        uint8_t frameInterpolation; // Frame interpolation enabled
        uint8_t vulkanRenderer;    // Vulkan renderer enabled
        uint8_t highSampleRate;    // High sample rate enabled
    } modernSettings;
    
    // Visual settings
    struct {
        uint16_t resolutionX;
        uint16_t resolutionY;
        uint8_t fullscreen;
        uint8_t refreshRate;
        uint8_t vsync;
        uint8_t antiAliasing;
        uint8_t textureFiltering;
        float brightness;
        float contrast;
        float saturation;
        float gamma;
    } videoSettings;
    
    // Audio settings
    struct {
        float masterVolume;
        float sfxVolume;
        float musicVolume;
        uint8_t audioQuality;     // 0=low, 1=medium, 2=high
        uint8_t speakerConfig;     // 0=stereo, 1=headphones, 2=surround
        uint8_t reverbEnabled;
        float reverbLevel;
        uint8_t dynamicRange;
    } audioSettings;
    
    // Accessibility settings
    struct {
        uint8_t highContrast;
        uint8_t colorBlindMode;   // 0=none, 1=protanopia, 2=deuteranopia, 3=tritanopia
        uint8_t screenReader;
        uint8_t keyboardNavigation;
        uint8_t reducedMotion;
        uint8_t largeFonts;
        uint8_t uiScale;
        float uiScaleFactor;
    } accessibilitySettings;
    
    // Control settings
    struct {
        uint8_t inputType;        // 0=keyboard, 1=mouse, 2=gamepad, 3=touch
        uint8_t gamepadType;
        float mouseSensitivity;
        uint8_t invertY;
        uint8_t vibrationEnabled;
        uint8_t autoFire;
        float autoFireRate;
    } controlSettings;
    
    // Statistics and achievements
    struct {
        uint32_t totalPlayTime;
        uint32_t enemiesDestroyed;
        uint32_t shotsFired;
        uint32_t powerupsCollected;
        uint32_t deaths;
        uint32_t continuesUsed;
        float accuracy;
        uint32_t maxCombo;
        uint32_t perfectLevels;
        uint8_t achievements[50];  // Achievement flags
        uint32_t achievementScores[50];
    } statistics;
    
    // Modern reserved space
    uint8_t modernReserved[256];
};

// Save slot information
struct SaveSlot {
    bool occupied = false;
    std::string filename;
    std::string displayName;
    std::string timestamp;
    SaveVersion version = SaveVersion::V1_0;
    uint32_t fileSize = 0;
    uint8_t thumbnail[256];  // 64x64 RGB thumbnail
    OriginalSaveData preview;   // Quick preview data
};

// Save manager
class SaveManager {
public:
    SaveManager();
    ~SaveManager();
    
    // Lifecycle
    bool initialize(const std::string& saveDirectory);
    void shutdown();
    
    // Save slot management
    bool scanSaveSlots();
    [[nodiscard]] int getSlotCount() const { return static_cast<int>(m_saveSlots.size()); }
    [[nodiscard]] const SaveSlot& getSaveSlot(int index) const;
    [[nodiscard]] bool isSlotOccupied(int index) const;
    
    // Save operations
    bool saveGame(int slot, const std::string& playerName = "");
    bool saveEnhancedGame(int slot, const EnhancedSaveData& data);
    bool quickSave();
    bool autoSave();
    
    // Load operations
    bool loadGame(int slot);
    bool loadEnhancedGame(int slot, EnhancedSaveData& data);
    bool quickLoad();
    
    // Save management
    bool deleteSave(int slot);
    bool deleteAllSaves();
    bool exportSave(int slot, const std::string& filename);
    bool importSave(const std::string& filename, int targetSlot = -1);
    
    // Compatibility
    bool convertOriginalToEnhanced(const OriginalSaveData& original, EnhancedSaveData& enhanced);
    bool convertEnhancedToOriginal(const EnhancedSaveData& enhanced, OriginalSaveData& original);
    
    // Validation
    bool validateSaveFile(const std::string& filename);
    bool validateSaveData(const void* data, size_t size);
    
    // Settings
    void setAutoSaveInterval(int seconds);
    void setMaxAutoSaves(int count);
    void setCompressionEnabled(bool enabled);
    
    // Status
    [[nodiscard]] bool isInitialized() const { return m_initialized; }
    [[nodiscard]] std::string getSaveDirectory() const { return m_saveDirectory; }
    [[nodiscard]] std::string getLastError() const { return m_lastError; }

private:
    std::string m_saveDirectory;
    std::vector<SaveSlot> m_saveSlots;
    bool m_initialized = false;
    std::string m_lastError;
    
    // Auto-save settings
    int m_autoSaveInterval = 300;  // 5 minutes
    int m_maxAutoSaves = 10;
    bool m_compressionEnabled = true;
    double m_lastAutoSaveTime = 0.0;
    
    // Internal methods
    bool writeSaveFile(const std::string& filename, const void* data, size_t size);
    bool readSaveFile(const std::string& filename, std::vector<uint8_t>& data);
    std::string generateSaveFilename(int slot, SaveVersion version);
    std::string generateTimestamp();
    uint16_t calculateChecksum(const void* data, size_t size);
    bool compressData(const void* input, size_t inputSize, std::vector<uint8_t>& output);
    bool decompressData(const std::vector<uint8_t>& input, std::vector<uint8_t>& output);
    void updateSaveSlot(int slot);
    void generateThumbnail(SaveSlot& slot);
};

// Global save manager
class SaveManagerManager {
public:
    static SaveManager& getInstance();
    static void initialize(const std::string& saveDirectory);
    static void shutdown();
    
private:
    static std::unique_ptr<SaveManager> s_instance;
    static std::mutex s_mutex;
};

// Convenience functions
bool initializeSaveSystem(const std::string& saveDirectory);
void shutdownSaveSystem();
bool saveGameToSlot(int slot, const std::string& playerName = "");
bool loadGameFromSlot(int slot);
bool quickSaveGame();
bool quickLoadGame();
int getSaveSlotCount();
bool isSaveSlotOccupied(int slot);
bool deleteSaveSlot(int slot);

} // namespace tyrian::save