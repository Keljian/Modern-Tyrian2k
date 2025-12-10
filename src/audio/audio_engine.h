#pragma once

#include <memory>
#include <vector>
#include <atomic>
#include <mutex>
#include <functional>
#include <cstdint>

namespace tyrian::audio {

struct AudioConfig {
    int sampleRate = 44100;
    int channels = 2;
    int bufferSize = 512;
    bool enableSpatialAudio = false;
    bool enableEffects = false;
    float masterVolume = 1.0f;
    float sfxVolume = 0.8f;
    float musicVolume = 0.6f;
};

class AudioEngine {
public:
    AudioEngine() = default;
    virtual ~AudioEngine() = default;
    
    // Lifecycle
    virtual bool initialize(const AudioConfig& config) = 0;
    virtual void shutdown() = 0;
    virtual bool isInitialized() const = 0;
    
    // Audio control
    virtual void setMasterVolume(float volume) = 0;
    virtual void setSFXVolume(float volume) = 0;
    virtual void setMusicVolume(float volume) = 0;
    virtual void pause() = 0;
    virtual void resume() = 0;
    
    // Sound playback
    virtual uint32_t loadSound(const void* data, size_t size, int sampleRate, int channels) = 0;
    virtual void playSound(uint32_t soundId, float volume = 1.0f, float pan = 0.0f) = 0;
    virtual void playSound3D(uint32_t soundId, float x, float y, float z, float volume = 1.0f) = 0;
    virtual void stopSound(uint32_t soundId) = 0;
    virtual void releaseSound(uint32_t soundId) = 0;
    
    // Music playback
    virtual uint32_t loadMusic(const void* data, size_t size) = 0;
    virtual void playMusic(uint32_t musicId, bool loop = true) = 0;
    virtual void stopMusic() = 0;
    virtual void setMusicPosition(double seconds) = 0;
    
    // 3D audio
    virtual void setListenerPosition(float x, float y, float z) = 0;
    virtual void setListenerOrientation(float forwardX, float forwardY, float forwardZ,
                                   float upX, float upY, float upZ) = 0;
    
    // Status
    virtual AudioConfig getConfig() const = 0;
    virtual std::string getLastError() const = 0;
    
    // Factory
    static std::unique_ptr<AudioEngine> create(const AudioConfig& config);
};

// SDL3 Audio Engine implementation
class SDL3AudioEngine : public AudioEngine {
public:
    SDL3AudioEngine();
    ~SDL3AudioEngine() override;
    
    // AudioEngine interface implementation
    bool initialize(const AudioConfig& config) override;
    void shutdown() override;
    bool isInitialized() const override;
    
    void setMasterVolume(float volume) override;
    void setSFXVolume(float volume) override;
    void setMusicVolume(float volume) override;
    void pause() override;
    void resume() override;
    
    uint32_t loadSound(const void* data, size_t size, int sampleRate, int channels) override;
    void playSound(uint32_t soundId, float volume = 1.0f, float pan = 0.0f) override;
    void playSound3D(uint32_t soundId, float x, float y, float z, float volume = 1.0f) override;
    void stopSound(uint32_t soundId) override;
    void releaseSound(uint32_t soundId) override;
    
    uint32_t loadMusic(const void* data, size_t size) override;
    void playMusic(uint32_t musicId, bool loop = true) override;
    void stopMusic() override;
    void setMusicPosition(double seconds) override;
    
    void setListenerPosition(float x, float y, float z) override;
    void setListenerOrientation(float forwardX, float forwardY, float forwardZ,
                           float upX, float upY, float upZ) override;
    
    AudioConfig getConfig() const override;
    std::string getLastError() const override;
    
    // Game-specific convenience methods
    void playSound(SoundType type, float volume = 1.0f);
    void playSound3D(SoundType type, float x, float y, float z, float volume = 1.0f);
    void playMusic(const std::string& filename);
    void pauseAll();
    void resumeAll();
    void update();
    
private:
    SDL_AudioDeviceID m_device = 0;
    SDL_AudioSpec m_spec{};
    SDL_AudioStream* m_musicStream = nullptr;
    std::vector<Uint8> m_musicBuffer;
    bool m_initialized = false;
    bool m_paused = false;
    float m_masterVolume = 1.0f;
    float m_musicVolume = 1.0f;
    float m_sfxVolume = 1.0f;
    
    // Sound and music management
    struct SoundData {
        std::vector<Uint8> data;
        SDL_AudioSpec spec;
        bool loaded = false;
    };
    
    struct MusicData {
        std::vector<Uint8> data;
        SDL_AudioSpec spec;
        bool loaded = false;
        bool looping = false;
        size_t position = 0;
    };
    
    std::vector<SoundData> m_sounds;
    std::vector<MusicData> m_music;
    std::vector<bool> m_activeSounds;
    uint32_t m_currentMusic = 0;
    
    // 3D audio listener
    struct Listener {
        float x = 0.0f, y = 0.0f, z = 0.0f;
        float forwardX = 0.0f, forwardY = 1.0f, forwardZ = 0.0f;
        float upX = 0.0f, upY = 0.0f, upZ = 1.0f;
    } m_listener;
    
    // Audio processing
    void audioCallback(void* userdata, Uint8* stream, int len);
    static void audioCallbackStatic(void* userdata, Uint8* stream, int len);
    void mixAudio(Uint8* stream, int len);
    float calculate3DVolume(float x, float y, float z, float baseVolume);
    float calculate3DPan(float x, float y, float z);
};

// Null audio engine for when audio is disabled
class NullAudioEngine : public AudioEngine {
public:
    bool initialize(const AudioConfig& config) override { return true; }
    void shutdown() override {}
    bool isInitialized() const override { return true; }
    void setMasterVolume(float volume) override {}
    void setSFXVolume(float volume) override {}
    void setMusicVolume(float volume) override {}
    void pause() override {}
    void resume() override {}
    uint32_t loadSound(const void* data, size_t size, int sampleRate, int channels) override { return 1; }
    void playSound(uint32_t soundId, float volume, float pan) override {}
    void playSound3D(uint32_t soundId, float x, float y, float z, float volume) override {}
    void stopSound(uint32_t soundId) override {}
    uint32_t loadMusic(const void* data, size_t size) override { return 1; }
    void playMusic(uint32_t musicId, bool loop) override {}
    void stopMusic() override {}
    void releaseSound(uint32_t soundId) override {}
    uint32_t loadMusic(const std::string& filename) override { return 1; }
    void playMusic(uint32_t musicId, bool loop) override {}
    void stopMusic() override {}
    void setMusicPosition(double seconds) override {}
    void setListenerPosition(float x, float y, float z) override {}
    void setListenerOrientation(float forwardX, float forwardY, float forwardZ,
                           float upX, float upY, float upZ) override {}
    AudioConfig getConfig() const override { return AudioConfig{}; }
    std::string getLastError() const override { return ""; }
};

// Sound effect types for Tyrian
enum class SoundType {
    PlayerShoot,
    EnemyShoot,
    Explosion,
    Powerup,
    Hit,
    Music
};

// Audio manager for game-specific sounds
class AudioManager {
public:
    AudioManager();
    ~AudioManager();
    
    bool initialize(const AudioConfig& config);
    void shutdown();
    
    // Game-specific sound playback
    void playSound(SoundType type, float volume = 1.0f);
    void playSound3D(SoundType type, float x, float y, float z, float volume = 1.0f);
    
    // Music control
    void playLevelMusic(int level);
    void playMenuMusic();
    void stopMusic();
    
    // 3D audio
    void updateListener(float x, float y, float z);
    
    // Volume control
    void setMasterVolume(float volume);
    void setSFXVolume(float volume);
    void setMusicVolume(float volume);
    
private:
    std::unique_ptr<AudioEngine> m_engine;
    AudioConfig m_config;
    
    // Sound IDs
    std::vector<uint32_t> m_soundIds;
    std::vector<uint32_t> m_musicIds;
    
    // Listener position
    float m_listenerX = 0.0f;
    float m_listenerY = 0.0f;
    float m_listenerZ = 0.0f;
    
    void loadSounds();
    void loadMusic();
};

// Singleton access
class AudioManagerManager {
public:
    static AudioManager& getInstance();
    static void initialize(const AudioConfig& config);
    static void shutdown();
    
private:
    static std::unique_ptr<AudioManager> s_instance;
    static std::mutex s_mutex;
};

// Convenience functions
void playGameSound(SoundType type, float volume = 1.0f);
void playGameSound3D(SoundType type, float x, float y, float z, float volume = 1.0f);
void updateAudioListener(float x, float y, float z);

} // namespace tyrian::audio