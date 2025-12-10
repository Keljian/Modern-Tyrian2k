#include "audio_engine.h"
#include <iostream>
#include <algorithm>
#include <fstream>
#include <cstring>
#include <SDL3/SDL.h>

namespace tyrian::audio {

// SDL3AudioEngine implementation
SDL3AudioEngine::SDL3AudioEngine() {
    std::cout << "[Audio] SDL3 Audio Engine constructor\n";
}

SDL3AudioEngine::~SDL3AudioEngine() {
    shutdown();
}

bool SDL3AudioEngine::initialize(const AudioConfig& config) {
    if (m_initialized) {
        return true;
    }
    
    // Set up audio spec
    SDL_AudioSpec want{};
    want.freq = config.sampleRate;
    want.format = SDL_AUDIO_F32;
    want.channels = config.channels;
    want.samples = config.bufferSize;
    
    // Open audio device
    m_device = SDL_OpenAudioDevice(nullptr, 0, &want, &m_spec, 0);
    if (m_device == 0) {
        std::cerr << "[Audio] Failed to open audio device: " << SDL_GetError() << "\n";
        return false;
    }
    
    // Set audio callback
    SDL_SetAudioDeviceCallback(m_device, audioCallbackStatic, this);
    
    // Start audio playback
    SDL_PlayAudioDevice(m_device);
    
    m_initialized = true;
    std::cout << "[Audio] SDL3 Audio Engine initialized\n";
    std::cout << "[Audio] Device: " << SDL_GetAudioDeviceName(m_device) << "\n";
    std::cout << "[Audio] Format: " << SDL_GetAudioFormatName(m_spec.format) << "\n";
    std::cout << "[Audio] Frequency: " << m_spec.freq << "Hz\n";
    std::cout << "[Audio] Channels: " << static_cast<int>(m_spec.channels) << "\n";
    
    return true;
}

void SDL3AudioEngine::shutdown() {
    if (!m_initialized) {
        return;
    }
    
    if (m_device != 0) {
        SDL_PauseAudioDevice(m_device);
        SDL_CloseAudioDevice(m_device);
        m_device = 0;
    }
    
    if (m_musicStream) {
        SDL_DestroyAudioStream(m_musicStream);
        m_musicStream = nullptr;
    }
    
    m_sounds.clear();
    m_music.clear();
    m_activeSounds.clear();
    m_musicBuffer.clear();
    
    m_initialized = false;
    std::cout << "[Audio] SDL3 Audio Engine shutdown\n";
}

bool SDL3AudioEngine::isInitialized() const {
    return m_initialized;
}

uint32_t SDL3AudioEngine::loadSound(const void* data, size_t size, int sampleRate, int channels) {
    if (!m_initialized || !data || size == 0) {
        return 0;
    }
    
    SoundData sound;
    sound.data.resize(size);
    std::memcpy(sound.data.data(), data, size);
    
    sound.spec.format = SDL_AUDIO_F32;
    sound.spec.freq = sampleRate;
    sound.spec.channels = channels;
    sound.loaded = true;
    
    m_sounds.push_back(std::move(sound));
    m_activeSounds.push_back(false);
    
    uint32_t soundId = static_cast<uint32_t>(m_sounds.size());
    std::cout << "[Audio] Loaded sound ID: " << soundId << " (" << size << " bytes)\n";
    
    return soundId;
}

void SDL3AudioEngine::playSound(uint32_t soundId, float volume, float pan) {
    if (!m_initialized || soundId == 0 || soundId > m_sounds.size()) {
        return;
    }
    
    if (soundId <= m_activeSounds.size()) {
        m_activeSounds[soundId - 1] = true;
    }
    
    std::cout << "[Audio] Playing sound ID: " << soundId 
              << " volume: " << volume << " pan: " << pan << "\n";
}

void SDL3AudioEngine::playSound3D(uint32_t soundId, float x, float y, float z, float volume) {
    if (!m_initialized || soundId == 0 || soundId > m_sounds.size()) {
        return;
    }
    
    float calculatedVolume = calculate3DVolume(x, y, z, volume);
    float calculatedPan = calculate3DPan(x, y, z);
    
    playSound(soundId, calculatedVolume, calculatedPan);
    
    std::cout << "[Audio] Playing 3D sound ID: " << soundId 
              << " at (" << x << "," << y << "," << z << ")"
              << " volume: " << calculatedVolume << "\n";
}

void SDL3AudioEngine::stopSound(uint32_t soundId) {
    if (!m_initialized || soundId == 0 || soundId > m_sounds.size()) {
        return;
    }
    
    if (soundId <= m_activeSounds.size()) {
        m_activeSounds[soundId - 1] = false;
    }
    
    std::cout << "[Audio] Stopped sound ID: " << soundId << "\n";
}

void SDL3AudioEngine::releaseSound(uint32_t soundId) {
    if (!m_initialized || soundId == 0 || soundId > m_sounds.size()) {
        return;
    }
    
    stopSound(soundId);
    
    if (soundId - 1 < m_sounds.size()) {
        m_sounds[soundId - 1].data.clear();
        m_sounds[soundId - 1].loaded = false;
    }
    
    std::cout << "[Audio] Released sound ID: " << soundId << "\n";
}

uint32_t SDL3AudioEngine::loadMusic(const void* data, size_t size) {
    if (!m_initialized || !data || size == 0) {
        return 0;
    }
    
    MusicData music;
    music.data.resize(size);
    std::memcpy(music.data.data(), data, size);
    
    music.spec.format = SDL_AUDIO_F32;
    music.spec.freq = m_spec.freq;
    music.spec.channels = m_spec.channels;
    music.loaded = true;
    music.looping = true;
    music.position = 0;
    
    m_music.push_back(std::move(music));
    
    uint32_t musicId = static_cast<uint32_t>(m_music.size());
    std::cout << "[Audio] Loaded music ID: " << musicId << " (" << size << " bytes)\n";
    
    return musicId;
}

void SDL3AudioEngine::playMusic(uint32_t musicId, bool loop) {
    if (!m_initialized || musicId == 0 || musicId > m_music.size()) {
        return;
    }
    
    m_currentMusic = musicId;
    if (musicId - 1 < m_music.size()) {
        m_music[musicId - 1].looping = loop;
        m_music[musicId - 1].position = 0;
    }
    
    std::cout << "[Audio] Playing music ID: " << musicId << " loop: " << loop << "\n";
}

void SDL3AudioEngine::stopMusic() {
    if (m_currentMusic != 0) {
        std::cout << "[Audio] Stopped music ID: " << m_currentMusic << "\n";
        m_currentMusic = 0;
    }
}

void SDL3AudioEngine::setMusicPosition(double seconds) {
    if (!m_initialized || m_currentMusic == 0 || m_currentMusic > m_music.size()) {
        return;
    }
    
    if (m_currentMusic - 1 < m_music.size()) {
        size_t bytePosition = static_cast<size_t>(seconds * m_spec.freq * m_spec.channels * sizeof(float));
        m_music[m_currentMusic - 1].position = std::min(bytePosition, m_music[m_currentMusic - 1].data.size());
        
        std::cout << "[Audio] Set music position to: " << seconds << " seconds\n";
    }
}

void SDL3AudioEngine::setListenerPosition(float x, float y, float z) {
    m_listener.x = x;
    m_listener.y = y;
    m_listener.z = z;
    
    std::cout << "[Audio] Listener position: (" << x << "," << y << "," << z << ")\n";
}

void SDL3AudioEngine::setListenerOrientation(float forwardX, float forwardY, float forwardZ,
                                       float upX, float upY, float upZ) {
    m_listener.forwardX = forwardX;
    m_listener.forwardY = forwardY;
    m_listener.forwardZ = forwardZ;
    m_listener.upX = upX;
    m_listener.upY = upY;
    m_listener.upZ = upZ;
    
    std::cout << "[Audio] Listener orientation - Forward: (" 
              << forwardX << "," << forwardY << "," << forwardZ << ") "
              << "Up: (" << upX << "," << upY << "," << upZ << ")\n";
}

void SDL3AudioEngine::setMasterVolume(float volume) {
    m_masterVolume = std::clamp(volume, 0.0f, 1.0f);
}

void SDL3AudioEngine::setMusicVolume(float volume) {
    m_musicVolume = std::clamp(volume, 0.0f, 1.0f);
}

void SDL3AudioEngine::setSFXVolume(float volume) {
    m_sfxVolume = std::clamp(volume, 0.0f, 1.0f);
}

void SDL3AudioEngine::pause() {
    if (m_initialized && m_device != 0) {
        SDL_PauseAudioDevice(m_device);
        m_paused = true;
    }
}

void SDL3AudioEngine::resume() {
    if (m_initialized && m_device != 0) {
        SDL_ResumeAudioDevice(m_device);
        m_paused = false;
    }
}

AudioConfig SDL3AudioEngine::getConfig() const {
    AudioConfig config;
    config.sampleRate = m_spec.freq;
    config.channels = static_cast<int>(m_spec.channels);
    config.bufferSize = m_spec.samples;
    config.enableSpatialAudio = true;
    config.enableEffects = true;
    config.masterVolume = m_masterVolume;
    config.sfxVolume = m_sfxVolume;
    config.musicVolume = m_musicVolume;
    return config;
}

std::string SDL3AudioEngine::getLastError() const {
    return SDL_GetError();
}

// Game-specific convenience methods
void SDL3AudioEngine::playSound(SoundType type, float volume) {
    uint32_t soundId = 0;
    
    // Map SoundType to sound IDs (simplified for now)
    switch (type) {
        case SoundType::PlayerShoot: soundId = 1; break;
        case SoundType::EnemyShoot: soundId = 2; break;
        case SoundType::Explosion: soundId = 3; break;
        case SoundType::Powerup: soundId = 4; break;
        case SoundType::Hit: soundId = 5; break;
        default: return;
    }
    
    playSound(soundId, volume * m_sfxVolume * m_masterVolume);
}

void SDL3AudioEngine::playSound3D(SoundType type, float x, float y, float z, float volume) {
    uint32_t soundId = 0;
    
    // Map SoundType to sound IDs (simplified for now)
    switch (type) {
        case SoundType::PlayerShoot: soundId = 1; break;
        case SoundType::EnemyShoot: soundId = 2; break;
        case SoundType::Explosion: soundId = 3; break;
        case SoundType::Powerup: soundId = 4; break;
        case SoundType::Hit: soundId = 5; break;
        default: return;
    }
    
    playSound3D(soundId, x, y, z, volume * m_sfxVolume * m_masterVolume);
}

void SDL3AudioEngine::playMusic(const std::string& filename) {
    // For now, just play the first loaded music
    if (!m_music.empty()) {
        playMusic(1, true);
    }
}

void SDL3AudioEngine::pauseAll() {
    pause();
}

void SDL3AudioEngine::resumeAll() {
    resume();
}

void SDL3AudioEngine::update() {
    // Update audio processing, handle streaming, etc.
}

// Audio processing methods
void SDL3AudioEngine::audioCallback(void* userdata, Uint8* stream, int len) {
    auto* audio = static_cast<SDL3AudioEngine*>(userdata);
    if (audio && stream && len > 0) {
        audio->mixAudio(stream, len);
    }
}

void SDL3AudioEngine::audioCallbackStatic(void* userdata, Uint8* stream, int len) {
    auto* audio = static_cast<SDL3AudioEngine*>(userdata);
    if (audio && stream && len > 0) {
        audio->mixAudio(stream, len);
    }
}

void SDL3AudioEngine::mixAudio(Uint8* stream, int len) {
    // Clear the output buffer
    std::memset(stream, 0, len);
    
    if (m_paused) {
        return;
    }
    
    // Mix music
    if (m_currentMusic != 0 && m_currentMusic <= m_music.size()) {
        const auto& music = m_music[m_currentMusic - 1];
        if (music.loaded && !music.data.empty()) {
            size_t bytesToCopy = std::min(static_cast<size_t>(len), 
                                         music.data.size() - music.position);
            
            if (bytesToCopy > 0) {
                const float* musicSamples = reinterpret_cast<const float*>(music.data.data() + music.position);
                float* outputSamples = reinterpret_cast<float*>(stream);
                size_t samplesToMix = bytesToCopy / sizeof(float);
                
                for (size_t i = 0; i < samplesToMix; ++i) {
                    outputSamples[i] += musicSamples[i] * m_musicVolume * m_masterVolume;
                }
                
                music.position += bytesToCopy;
                
                // Handle looping
                if (music.looping && music.position >= music.data.size()) {
                    music.position = 0;
                }
            }
        }
    }
    
    // Mix active sounds
    for (size_t i = 0; i < m_sounds.size() && i < m_activeSounds.size(); ++i) {
        if (m_activeSounds[i] && m_sounds[i].loaded) {
            const auto& sound = m_sounds[i];
            if (!sound.data.empty()) {
                const float* soundSamples = reinterpret_cast<const float*>(sound.data.data());
                float* outputSamples = reinterpret_cast<float*>(stream);
                size_t samplesToMix = std::min(static_cast<size_t>(len) / sizeof(float), 
                                             sound.data.size() / sizeof(float));
                
                for (size_t j = 0; j < samplesToMix; ++j) {
                    outputSamples[j] += soundSamples[j] * m_sfxVolume * m_masterVolume;
                }
                
                // Mark sound as inactive after playing once
                m_activeSounds[i] = false;
            }
        }
    }
    
    // Clamp output to prevent clipping
    float* outputSamples = reinterpret_cast<float*>(stream);
    size_t sampleCount = len / sizeof(float);
    for (size_t i = 0; i < sampleCount; ++i) {
        outputSamples[i] = std::clamp(outputSamples[i], -1.0f, 1.0f);
    }
}

float SDL3AudioEngine::calculate3DVolume(float x, float y, float z, float baseVolume) {
    // Calculate distance from listener
    float dx = x - m_listener.x;
    float dy = y - m_listener.y;
    float dz = z - m_listener.z;
    float distance = std::sqrt(dx * dx + dy * dy + dz * dz);
    
    // Simple distance attenuation (inverse square law with minimum distance)
    float minDistance = 1.0f;
    float maxDistance = 100.0f;
    float attenuation = std::clamp(1.0f - (distance - minDistance) / (maxDistance - minDistance), 0.0f, 1.0f);
    
    return baseVolume * attenuation;
}

float SDL3AudioEngine::calculate3DPan(float x, float y, float z) {
    // Calculate pan based on relative position to listener
    float dx = x - m_listener.x;
    float dy = y - m_listener.y;
    float dz = z - m_listener.z;
    
    // Use forward vector to determine pan
    float dot = dx * m_listener.forwardX + dy * m_listener.forwardY + dz * m_listener.forwardZ;
    float cross = dx * m_listener.upX + dy * m_listener.upY + dz * m_listener.upZ;
    
    // Simple pan calculation (-1.0 = left, 0.0 = center, 1.0 = right)
    return std::clamp(cross / 10.0f, -1.0f, 1.0f);
}

// Factory method
std::unique_ptr<AudioEngine> AudioEngine::create(const AudioConfig& config) {
    auto engine = std::make_unique<SDL3AudioEngine>();
    if (engine->initialize(config)) {
        return engine;
    }
    return std::make_unique<NullAudioEngine>();
}

// AudioManager implementation
AudioManager::AudioManager() = default;

AudioManager::~AudioManager() {
    shutdown();
}

bool AudioManager::initialize(const AudioConfig& config) {
    m_config = config;
    m_engine = AudioEngine::create(config);
    
    if (m_engine && m_engine->isInitialized()) {
        loadSounds();
        loadMusic();
        return true;
    }
    
    return false;
}

void AudioManager::shutdown() {
    if (m_engine) {
        m_engine->shutdown();
        m_engine.reset();
    }
    
    m_soundIds.clear();
    m_musicIds.clear();
}

void AudioManager::playSound(SoundType type, float volume) {
    if (m_engine) {
        m_engine->playSound(type, volume);
    }
}

void AudioManager::playSound3D(SoundType type, float x, float y, float z, float volume) {
    if (m_engine) {
        m_engine->playSound3D(type, x, y, z, volume);
    }
}

void AudioManager::playLevelMusic(int level) {
    if (m_engine) {
        // Play appropriate music for level
        if (!m_musicIds.empty()) {
            size_t musicIndex = (level - 1) % m_musicIds.size();
            m_engine->playMusic(m_musicIds[musicIndex]);
        }
    }
}

void AudioManager::playMenuMusic() {
    if (m_engine && !m_musicIds.empty()) {
        m_engine->playMusic(m_musicIds[0]);
    }
}

void AudioManager::stopMusic() {
    if (m_engine) {
        m_engine->stopMusic();
    }
}

void AudioManager::updateListener(float x, float y, float z) {
    m_listenerX = x;
    m_listenerY = y;
    m_listenerZ = z;
    
    if (m_engine) {
        m_engine->setListenerPosition(x, y, z);
    }
}

void AudioManager::setMasterVolume(float volume) {
    if (m_engine) {
        m_engine->setMasterVolume(volume);
    }
}

void AudioManager::setSFXVolume(float volume) {
    if (m_engine) {
        m_engine->setSFXVolume(volume);
    }
}

void AudioManager::setMusicVolume(float volume) {
    if (m_engine) {
        m_engine->setMusicVolume(volume);
    }
}

void AudioManager::loadSounds() {
    // Placeholder sound data (would load from actual game assets)
    float silenceData[1024] = {0};
    
    for (int i = 0; i < 5; ++i) {
        uint32_t soundId = m_engine->loadSound(silenceData, sizeof(silenceData), 44100, 2);
        if (soundId != 0) {
            m_soundIds.push_back(soundId);
        }
    }
}

void AudioManager::loadMusic() {
    // Placeholder music data (would load from actual game assets)
    float silenceData[44100 * 2 * 10] = {0}; // 10 seconds of silence
    
    uint32_t musicId = m_engine->loadMusic(silenceData, sizeof(silenceData));
    if (musicId != 0) {
        m_musicIds.push_back(musicId);
    }
}

// Singleton implementation
std::unique_ptr<AudioManager> AudioManagerManager::s_instance;
std::mutex AudioManagerManager::s_mutex;

AudioManager& AudioManagerManager::getInstance() {
    std::lock_guard<std::mutex> lock(s_mutex);
    if (!s_instance) {
        s_instance = std::make_unique<AudioManager>();
    }
    return *s_instance;
}

void AudioManagerManager::initialize(const AudioConfig& config) {
    std::lock_guard<std::mutex> lock(s_mutex);
    if (!s_instance) {
        s_instance = std::make_unique<AudioManager>();
    }
    s_instance->initialize(config);
}

void AudioManagerManager::shutdown() {
    std::lock_guard<std::mutex> lock(s_mutex);
    s_instance.reset();
}

// Convenience functions
void playGameSound(SoundType type, float volume) {
    AudioManagerManager::getInstance().playSound(type, volume);
}

void playGameSound3D(SoundType type, float x, float y, float z, float volume) {
    AudioManagerManager::getInstance().playSound3D(type, x, y, z, volume);
}

void updateAudioListener(float x, float y, float z) {
    AudioManagerManager::getInstance().updateListener(x, y, z);
}

} // namespace tyrian::audio