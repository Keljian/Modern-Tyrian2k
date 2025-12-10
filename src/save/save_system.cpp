#include "save_system.h"
#include "core/feature_flags.h"
#include "logic/authentic_game_logic.h"
#include <iostream>
#include <filesystem>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <zlib.h>  // For compression

namespace tyrian::save {

// Static manager instance
std::unique_ptr<SaveManager> SaveManagerManager::s_instance;
std::mutex SaveManagerManager::s_mutex;

SaveManager::SaveManager() = default;

SaveManager::~SaveManager() {
    shutdown();
}

bool SaveManager::initialize(const std::string& saveDirectory) {
    std::cout << "[Save] Initializing save system\n";
    std::cout << "[Save] Directory: " << saveDirectory << "\n";
    
    m_saveDirectory = saveDirectory;
    
    // Create save directory if it doesn't exist
    if (!std::filesystem::exists(saveDirectory)) {
        try {
            std::filesystem::create_directories(saveDirectory);
            std::cout << "[Save] Created save directory\n";
        } catch (const std::exception& e) {
            m_lastError = "Failed to create save directory: " + std::string(e.what());
            return false;
        }
    }
    
    // Scan for existing save files
    if (!scanSaveSlots()) {
        m_lastError = "Failed to scan save slots";
        return false;
    }
    
    m_initialized = true;
    std::cout << "[Save] Found " << m_saveSlots.size() << " save slots\n";
    return true;
}

void SaveManager::shutdown() {
    if (!m_initialized) return;
    
    std::cout << "[Save] Shutting down save system\n";
    m_saveSlots.clear();
    m_initialized = false;
}

bool SaveManager::scanSaveSlots() {
    m_saveSlots.clear();
    
    // Look for save files in the directory
    for (const auto& entry : std::filesystem::directory_iterator(m_saveDirectory)) {
        if (!entry.is_regular_file()) continue;
        
        const std::string filename = entry.path().filename().string();
        
        // Check for save file patterns
        if (filename.find("save") == 0 && filename.find(".sav") != std::string::npos) {
            SaveSlot slot;
            slot.filename = entry.path().string();
            
            // Extract slot number from filename
            size_t slotNum = 0;
            if (sscanf(filename.c_str(), "save%zu.sav", &slotNum) == 1) {
                if (slotNum < m_saveSlots.size()) {
                    m_saveSlots.resize(std::max(m_saveSlots.size(), slotNum + 1));
                }
            }
            
            // Read save file header
            std::vector<uint8_t> data;
            if (readSaveFile(slot.filename, data)) {
                if (data.size() >= sizeof(OriginalSaveData)) {
                    const auto* saveData = reinterpret_cast<const OriginalSaveData*>(data.data());
                    
                    slot.occupied = true;
                    slot.version = static_cast<SaveVersion>(saveData->version);
                    slot.fileSize = static_cast<uint32_t>(data.size());
                    slot.displayName = saveData->playerName;
                    slot.timestamp = generateTimestamp();
                    
                    // Copy preview data
                    memcpy(&slot.preview, saveData, sizeof(OriginalSaveData));
                    
                    std::cout << "[Save] Found save slot " << slotNum 
                              << ": " << slot.displayName << "\n";
                }
            }
        }
    }
    
    return true;
}

bool SaveManager::saveGame(int slot, const std::string& playerName) {
    if (!m_initialized) {
        m_lastError = "Save system not initialized";
        return false;
    }
    
    if (slot < 0 || slot >= static_cast<int>(m_saveSlots.size())) {
        m_lastError = "Invalid save slot";
        return false;
    }
    
    std::cout << "[Save] Saving game to slot " << slot << "\n";
    
    // Create save data
    OriginalSaveData saveData = {};
    EnhancedSaveData enhancedData = {};
    
    // Fill original save data from game state
    if (tyrian::logic::g_gameState) {
        const auto& gameState = *tyrian::logic::g_gameState;
        const auto& player = gameState.players.empty() ? 
            tyrian::logic::Player{} : gameState.players[0];
        
        // Header
        saveData.version = SaveVersion::V1_0;
        strncpy(saveData.playerName, playerName.c_str(), sizeof(saveData.playerName) - 1);
        
        // Game state
        saveData.currentLevel = gameState.currentLevel;
        saveData.currentEpisode = gameState.currentEpisode;
        saveData.difficulty = static_cast<uint8_t>(gameState.difficulty);
        saveData.lives = gameState.lives;
        saveData.continues = gameState.continues;
        
        // Player data
        saveData.player.x = player.x;
        saveData.player.y = player.y;
        saveData.player.x_velocity = player.x_velocity;
        saveData.player.y_velocity = player.y_velocity;
        saveData.player.shield = player.shield;
        saveData.player.shield_max = player.shield_max;
        saveData.player.armor = player.armor;
        saveData.player.invulnerable_ticks = player.invulnerable_ticks;
        saveData.player.is_alive = player.is_alive;
        saveData.player.exploding_ticks = player.exploding_ticks;
        saveData.player.cash = player.cash;
        saveData.player.front_weapon_id = player.front_weapon.id;
        saveData.player.front_weapon_power = player.front_weapon.power;
        saveData.player.rear_weapon_id = player.rear_weapon.id;
        saveData.player.rear_weapon_power = player.rear_weapon.power;
        saveData.player.special_weapon = player.special_weapon;
        saveData.player.special_power = player.special_power;
        saveData.player.is_dragonwing = player.is_dragonwing;
        saveData.player.purple_balls_needed = player.purple_balls_needed;
        saveData.player.shot_hit_area_x = player.shot_hit_area_x;
        saveData.player.shot_hit_area_y = player.shot_hit_area_y;
        saveData.player.last_x_shot_move = player.last_x_shot_move;
        saveData.player.last_y_shot_move = player.last_y_shot_move;
        saveData.player.last_x_move = player.last_x_move;
        saveData.player.last_y_move = player.last_y_move;
        
        // Copy position history
        memcpy(saveData.player.old_x, player.old_x, sizeof(player.old_x));
        memcpy(saveData.player.old_y, player.old_y, sizeof(player.old_y));
        
        // Score and progress
        saveData.score = gameState.score;
        saveData.highScore = gameState.highScore;
        saveData.totalScore = gameState.totalScore;
        memset(saveData.levelsCompleted, 0, sizeof(saveData.levelsCompleted));
        memset(saveData.episodesCompleted, 0, sizeof(saveData.episodesCompleted));
        
        // Game settings
        saveData.soundEnabled = tyrian::core::g_features.useModernAudio ? 1 : 0;
        saveData.musicEnabled = gameState.musicEnabled;
        saveData.inputDevice = static_cast<uint8_t>(gameState.inputDevice);
        saveData.difficultySetting = static_cast<uint8_t>(gameState.difficulty);
        
        // Time played
        saveData.playTime = static_cast<uint32_t>(gameState.gameTime);
        
        // Calculate checksum
        saveData.checksum = calculateChecksum(&saveData, sizeof(saveData) - sizeof(saveData.checksum));
    }
    
    // Fill enhanced save data
    if (g_features.useModernSaveFormat) {
        enhancedData.original = saveData;
        enhancedData.enhancedVersion = SaveVersion::V2_0;
        enhancedData.modernFeatures = 0xFFFF;  // All features enabled
        
        // Modern settings
        enhancedData.modernSettings.uiScale = gameState.uiScale;
        enhancedData.modernSettings.postProcessing = tyrian::core::g_features.usePostProcessing ? 1 : 0;
        enhancedData.modernSettings.particleEffects = tyrian::core::g_features.useParticleEffects ? 1 : 0;
        enhancedData.modernSettings.enhancedSprites = g_features.useEnhancedSprites ? 1 : 0;
        enhancedData.modernSettings.modernAudio = g_features.useModernAudio ? 1 : 0;
        enhancedData.modernSettings.spatialAudio = g_features.useSpatialAudio ? 1 : 0;
        enhancedData.modernSettings.frameInterpolation = g_features.useFrameInterpolation ? 1 : 0;
        enhancedData.modernSettings.vulkanRenderer = g_features.useVulkanRenderer ? 1 : 0;
        enhancedData.modernSettings.highSampleRate = g_features.useHighSampleRate ? 1 : 0;
        
        // Video settings
        enhancedData.videoSettings.resolutionX = gameState.resolutionX;
        enhancedData.videoSettings.resolutionY = gameState.resolutionY;
        enhancedData.videoSettings.resolutionY = 720;
        enhancedData.videoSettings.fullscreen = 0;
        enhancedData.videoSettings.refreshRate = 60;
        enhancedData.videoSettings.vsync = 1;
        enhancedData.videoSettings.antiAliasing = 2;  // MSAA 2x
        enhancedData.videoSettings.textureFiltering = 1;  // Linear
        enhancedData.videoSettings.brightness = 1.0f;
        enhancedData.videoSettings.contrast = 1.0f;
        enhancedData.videoSettings.saturation = 1.0f;
        enhancedData.videoSettings.gamma = 1.0f;
        
        // Audio settings
        enhancedData.audioSettings.masterVolume = gameState.masterVolume;
        enhancedData.audioSettings.sfxVolume = 0.8f;
        enhancedData.audioSettings.musicVolume = 0.6f;
        enhancedData.audioSettings.audioQuality = 2;  // High
        enhancedData.audioSettings.speakerConfig = 0;  // Stereo
        enhancedData.audioSettings.reverbEnabled = g_features.useAudioEffects ? 1 : 0;
        enhancedData.audioSettings.reverbLevel = 0.3f;
        enhancedData.audioSettings.dynamicRange = 1;
        
        // Accessibility settings
        enhancedData.accessibilitySettings.highContrast = gameState.highContrast;
        enhancedData.accessibilitySettings.colorBlindMode = 0;
        enhancedData.accessibilitySettings.screenReader = 0;
        enhancedData.accessibilitySettings.keyboardNavigation = 0;
        enhancedData.accessibilitySettings.reducedMotion = 0;
        enhancedData.accessibilitySettings.largeFonts = 0;
        enhancedData.accessibilitySettings.uiScale = 1;
        enhancedData.accessibilitySettings.uiScaleFactor = 1.0f;
        
        // Statistics
        enhancedData.statistics.totalPlayTime = saveData.playTime;
        enhancedData.statistics.enemiesDestroyed = gameState.enemiesDestroyed;
        enhancedData.statistics.shotsFired = 0;
        enhancedData.statistics.powerupsCollected = 0;
        enhancedData.statistics.deaths = 0;
        enhancedData.statistics.continuesUsed = 0;
        enhancedData.statistics.accuracy = 0.0f;
        enhancedData.statistics.maxCombo = 0;
        enhancedData.statistics.perfectLevels = 0;
        memset(enhancedData.statistics.achievements, 0, sizeof(enhancedData.statistics.achievements));
        memset(enhancedData.statistics.achievementScores, 0, sizeof(enhancedData.statistics.achievementScores));
    }
    
    // Determine save format and write file
    std::string filename = generateSaveFilename(slot, tyrian::core::g_features.useModernSaveFormat ? 
        SaveVersion::V2_0 : SaveVersion::V1_0);
    
    bool success = false;
    if (g_features.useModernSaveFormat) {
        success = writeSaveFile(filename, &enhancedData, sizeof(enhancedData));
    } else {
        success = writeSaveFile(filename, &saveData, sizeof(saveData));
    }
    
    if (success) {
        updateSaveSlot(slot);
        std::cout << "[Save] Game saved successfully to " << filename << "\n";
    } else {
        m_lastError = "Failed to write save file";
        std::cerr << "[Save] Error: " << m_lastError << "\n";
    }
    
    return success;
}

bool SaveManager::loadGame(int slot) {
    if (!m_initialized) {
        m_lastError = "Save system not initialized";
        return false;
    }
    
    if (slot < 0 || slot >= static_cast<int>(m_saveSlots.size())) {
        m_lastError = "Invalid save slot";
        return false;
    }
    
    if (!m_saveSlots[slot].occupied) {
        m_lastError = "Save slot is empty";
        return false;
    }
    
    std::cout << "[Save] Loading game from slot " << slot << "\n";
    
    // Read save file
    std::vector<uint8_t> data;
    if (!readSaveFile(m_saveSlots[slot].filename, data)) {
        m_lastError = "Failed to read save file";
        return false;
    }
    
    // Validate save data
    if (!validateSaveData(data.data(), data.size())) {
        m_lastError = "Invalid save data";
        return false;
    }
    
    // Load based on version
    bool success = false;
    if (data.size() >= sizeof(EnhancedSaveData)) {
        const auto* enhancedData = reinterpret_cast<const EnhancedSaveData*>(data.data());
        
        if (enhancedData->enhancedVersion == SaveVersion::V2_0) {
            success = loadEnhancedGame(slot, *enhancedData);
        }
    }
    
    if (!success && data.size() >= sizeof(OriginalSaveData)) {
        const auto* originalData = reinterpret_cast<const OriginalSaveData*>(data.data());
        
        if (originalData->version == SaveVersion::V1_0) {
            success = loadOriginalGame(*originalData);
        }
    }
    
    if (success) {
        std::cout << "[Save] Game loaded successfully from slot " << slot << "\n";
    } else {
        m_lastError = "Failed to load save data";
        std::cerr << "[Save] Error: " << m_lastError << "\n";
    }
    
    return success;
}

bool SaveManager::loadOriginalGame(const OriginalSaveData& saveData) {
    if (!tyrian::logic::g_gameState) {
        m_lastError = "Game state not initialized";
        return false;
    }
    
    // Validate checksum
    uint16_t calculatedChecksum = calculateChecksum(&saveData, sizeof(saveData) - sizeof(saveData.checksum));
    if (calculatedChecksum != saveData.checksum) {
        m_lastError = "Save data checksum mismatch";
        return false;
    }
    
    auto& gameState = *tyrian::logic::g_gameState;
    
    // Restore game state
    gameState.currentLevel = saveData.currentLevel;
    gameState.currentEpisode = saveData.currentEpisode;
    gameState.difficulty = static_cast<tyrian::logic::DifficultyLevel>(saveData.difficulty);
    gameState.lives = saveData.lives;
    gameState.continues = saveData.continues;
    gameState.score = saveData.score;
    gameState.highScore = saveData.highScore;
    gameState.gameTime = saveData.playTime;
    
    // Restore player state
    if (!gameState.players.empty()) {
        auto& player = gameState.players[0];
        player.x = saveData.player.x;
        player.y = saveData.player.y;
        player.x_velocity = saveData.player.x_velocity;
        player.y_velocity = saveData.player.y_velocity;
        player.shield = saveData.player.shield;
        player.shield_max = saveData.player.shield_max;
        player.armor = saveData.player.armor;
        player.invulnerable_ticks = saveData.player.invulnerable_ticks;
        player.is_alive = saveData.player.is_alive;
        player.exploding_ticks = saveData.player.exploding_ticks;
        player.cash = saveData.player.cash;
        player.front_weapon.id = saveData.player.front_weapon_id;
        player.front_weapon.power = saveData.player.front_weapon_power;
        player.rear_weapon.id = saveData.player.rear_weapon_id;
        player.rear_weapon.power = saveData.player.rear_weapon_power;
        player.special_weapon = saveData.player.special_weapon;
        player.special_power = saveData.player.special_power;
        player.is_dragonwing = saveData.player.is_dragonwing;
        player.purple_balls_needed = saveData.player.purple_balls_needed;
        player.shot_hit_area_x = saveData.player.shot_hit_area_x;
        player.shot_hit_area_y = saveData.player.shot_hit_area_y;
        player.last_x_shot_move = saveData.player.last_x_shot_move;
        player.last_y_shot_move = saveData.player.last_y_shot_move;
        player.last_x_move = saveData.player.last_x_move;
        player.last_y_move = saveData.player.last_y_move;
        
        // Copy position history
        memcpy(player.old_x, saveData.player.old_x, sizeof(player.old_x));
        memcpy(player.old_y, saveData.player.old_y, sizeof(player.old_y));
    }
    
    // Restore level progress
    memcpy(gameState.levelsCompleted, saveData.levelsCompleted, sizeof(saveData.levelsCompleted));
    memcpy(gameState.episodesCompleted, saveData.episodesCompleted, sizeof(saveData.episodesCompleted));
    
    std::cout << "[Save] Loaded original save format\n";
    return true;
}

bool SaveManager::loadEnhancedGame(int slot, EnhancedSaveData& enhancedData) {
    // First load original data for backward compatibility
    if (!loadOriginalGame(enhancedData.original)) {
        return false;
    }
    
    // Apply enhanced settings
    g_features.usePostProcessing = enhancedData.modernSettings.postProcessing != 0;
    g_features.useParticleEffects = enhancedData.modernSettings.particleEffects != 0;
    g_features.useEnhancedSprites = enhancedData.modernSettings.enhancedSprites != 0;
    g_features.useModernAudio = enhancedData.modernSettings.modernAudio != 0;
    g_features.useSpatialAudio = enhancedData.modernSettings.spatialAudio != 0;
    g_features.useFrameInterpolation = enhancedData.modernSettings.frameInterpolation != 0;
    g_features.useVulkanRenderer = enhancedData.modernSettings.vulkanRenderer != 0;
    g_features.useHighSampleRate = enhancedData.modernSettings.highSampleRate != 0;
    
    std::cout << "[Save] Loaded enhanced save format with modern settings\n";
    return true;
}

bool SaveManager::quickSave() {
    // Save to auto-save slot (last slot)
    return saveGame(getSlotCount() - 1, "Auto-Save");
}

bool SaveManager::quickLoad() {
    // Load from auto-save slot (last occupied slot)
    for (int i = getSlotCount() - 1; i >= 0; i--) {
        if (isSlotOccupied(i)) {
            return loadGame(i);
        }
    }
    return false;
}

bool SaveManager::deleteSave(int slot) {
    if (!m_initialized || slot < 0 || slot >= getSlotCount()) {
        m_lastError = "Invalid slot";
        return false;
    }
    
    try {
        if (std::filesystem::remove(m_saveSlots[slot].filename)) {
            updateSaveSlot(slot);
            std::cout << "[Save] Deleted save slot " << slot << "\n";
            return true;
        }
    } catch (const std::exception& e) {
        m_lastError = "Failed to delete save file: " + std::string(e.what());
    }
    
    return false;
}

bool SaveManager::writeSaveFile(const std::string& filename, const void* data, size_t size) {
    try {
        std::ofstream file(filename, std::ios::binary);
        if (!file.is_open()) {
            return false;
        }
        
        // Compress data if enabled
        if (m_compressionEnabled) {
            std::vector<uint8_t> compressed;
            if (compressData(data, size, compressed)) {
                file.write(reinterpret_cast<const char*>(compressed.data()), compressed.size());
            } else {
                file.write(reinterpret_cast<const char*>(data), size);
            }
        } else {
            file.write(reinterpret_cast<const char*>(data), size);
        }
        
        file.close();
        return true;
    } catch (const std::exception& e) {
        m_lastError = "Failed to write save file: " + std::string(e.what());
        return false;
    }
}

bool SaveManager::readSaveFile(const std::string& filename, std::vector<uint8_t>& data) {
    try {
        std::ifstream file(filename, std::ios::binary | std::ios::ate);
        if (!file.is_open()) {
            return false;
        }
        
        size_t fileSize = file.tellg();
        file.seekg(0, std::ios::beg);
        
        data.resize(fileSize);
        file.read(reinterpret_cast<char*>(data.data()), fileSize);
        file.close();
        
        // Try to decompress if needed
        if (m_compressionEnabled) {
            std::vector<uint8_t> decompressed;
            if (decompressData(data, decompressed)) {
                data = decompressed;
            }
        }
        
        return true;
    } catch (const std::exception& e) {
        m_lastError = "Failed to read save file: " + std::string(e.what());
        return false;
    }
}

std::string SaveManager::generateSaveFilename(int slot, SaveVersion version) {
    std::ostringstream oss;
    oss << "save" << std::setfill('0') << std::setw(2) << slot << ".sav";
    return m_saveDirectory + "/" + oss.str();
}

std::string SaveManager::generateTimestamp() {
    auto now = std::time(nullptr);
    auto tm = *std::localtime(&now);
    
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d %H:%M");
    return oss.str();
}

uint16_t SaveManager::calculateChecksum(const void* data, size_t size) {
    const uint8_t* bytes = static_cast<const uint8_t*>(data);
    uint16_t checksum = 0;
    
    for (size_t i = 0; i < size; i++) {
        checksum = (checksum << 1) | (checksum >> 15);
        checksum += bytes[i];
    }
    
    return checksum;
}

bool SaveManager::compressData(const void* input, size_t inputSize, std::vector<uint8_t>& output) {
    uLongf compressedSize = compressBound(static_cast<uLong>(inputSize));
    output.resize(compressedSize + sizeof(uLongf));
    
    int result = compress2(
        reinterpret_cast<Bytef*>(output.data() + sizeof(uLongf)),
        &compressedSize,
        const_cast<Bytef*>(input),
        static_cast<uLong>(inputSize),
        9,  // Compression level
        Z_DEFAULT_STRATEGY
    );
    
    if (result != Z_OK) {
        return false;
    }
    
    // Store original size
    *reinterpret_cast<uLongf*>(output.data()) = static_cast<uLongf>(inputSize);
    output.resize(compressedSize + sizeof(uLongf));
    
    return true;
}

bool SaveManager::decompressData(const std::vector<uint8_t>& input, std::vector<uint8_t>& output) {
    if (input.size() < sizeof(uLongf)) {
        return false;
    }
    
    uLongf originalSize = *reinterpret_cast<const uLongf*>(input.data());
    output.resize(originalSize);
    
    uLongf decompressedSize = originalSize;
    int result = uncompress(
        reinterpret_cast<Bytef*>(output.data()),
        &decompressedSize,
        0,
        reinterpret_cast<const Bytef*>(input.data() + sizeof(uLongf)),
        static_cast<uLong>(input.size() - sizeof(uLongf))
    );
    
    return result == Z_OK && decompressedSize == originalSize;
}

void SaveManager::updateSaveSlot(int slot) {
    if (slot >= 0 && slot < getSlotCount()) {
        std::string filename = generateSaveFilename(slot, SaveVersion::V1_0);
        
        // Update slot information
        SaveSlot& saveSlot = m_saveSlots[slot];
        saveSlot.filename = filename;
        saveSlot.timestamp = generateTimestamp();
        
        // Try to read the file to update slot info
        std::vector<uint8_t> data;
        if (readSaveFile(filename, data) && data.size() >= sizeof(OriginalSaveData)) {
            const auto* saveData = reinterpret_cast<const OriginalSaveData*>(data.data());
            saveSlot.occupied = true;
            saveSlot.version = static_cast<SaveVersion>(saveData->version);
            saveSlot.fileSize = static_cast<uint32_t>(data.size());
            saveSlot.displayName = saveData->playerName;
            memcpy(&saveSlot.preview, saveData, sizeof(OriginalSaveData));
        } else {
            saveSlot.occupied = false;
            saveSlot.version = SaveVersion::V1_0;
            saveSlot.fileSize = 0;
            saveSlot.displayName = "";
            memset(&saveSlot.preview, 0, sizeof(saveSlot.preview));
        }
    }
}

bool SaveManager::validateSaveData(const void* data, size_t size) {
    if (size < sizeof(OriginalSaveData)) {
        return false;
    }
    
    const auto* saveData = static_cast<const OriginalSaveData*>(data);
    
    // Validate version
    if (saveData->version != SaveVersion::V1_0 && saveData->version != SaveVersion::V2_0) {
        return false;
    }
    
    // Validate checksum for original format
    if (saveData->version == SaveVersion::V1_0) {
        uint16_t calculatedChecksum = calculateChecksum(saveData, sizeof(*saveData) - sizeof(saveData->checksum));
        if (calculatedChecksum != saveData->checksum) {
            return false;
        }
    }
    
    return true;
}

const SaveSlot& SaveManager::getSaveSlot(int index) const {
    if (index >= 0 && index < getSlotCount()) {
        return m_saveSlots[index];
    }
    static SaveSlot emptySlot;
    return emptySlot;
}

bool SaveManager::isSlotOccupied(int index) const {
    if (index >= 0 && index < getSlotCount()) {
        return m_saveSlots[index].occupied;
    }
    return false;
}

// Manager implementation
SaveManager& SaveManagerManager::getInstance() {
    std::lock_guard<std::mutex> lock(s_mutex);
    
    if (!s_instance) {
        s_instance = std::make_unique<SaveManager>();
    }
    
    return *s_instance;
}

void SaveManagerManager::initialize(const std::string& saveDirectory) {
    std::lock_guard<std::mutex> lock(s_mutex);
    
    if (s_instance) {
        std::cout << "[Save] Already initialized\n";
        return;
    }
    
    s_instance = std::make_unique<SaveManager>();
    s_instance->initialize(saveDirectory);
}

void SaveManagerManager::shutdown() {
    std::lock_guard<std::mutex> lock(s_mutex);
    
    if (s_instance) {
        s_instance->shutdown();
        s_instance.reset();
    }
}

// Convenience functions
bool initializeSaveSystem(const std::string& saveDirectory) {
    return SaveManagerManager::getInstance().initialize(saveDirectory);
}

void shutdownSaveSystem() {
    SaveManagerManager::getInstance().shutdown();
}

bool saveGameToSlot(int slot, const std::string& playerName) {
    return SaveManagerManager::getInstance().saveGame(slot, playerName);
}

bool loadGameFromSlot(int slot) {
    return SaveManagerManager::getInstance().loadGame(slot);
}

bool quickSaveGame() {
    return SaveManagerManager::getInstance().quickSave();
}

bool quickLoadGame() {
    return SaveManagerManager::getInstance().quickLoad();
}

int getSaveSlotCount() {
    return SaveManagerManager::getInstance().getSlotCount();
}

bool isSaveSlotOccupied(int slot) {
    return SaveManagerManager::getInstance().isSlotOccupied(slot);
}

bool deleteSaveSlot(int slot) {
    return SaveManagerManager::getInstance().deleteSave(slot);
}

} // namespace tyrian::save