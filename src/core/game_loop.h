#pragma once

#include <chrono>
#include <thread>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <memory>
#include <functional>
#include <queue>
#include "core/feature_flags.h"
#include "threading/job_system.h"
#include "graphics/vulkan/vulkan_renderer.h"
#include "graphics/postprocess/post_process_system.h"
#include "audio/audio_engine.h"
#include "logic/authentic_game_logic.h"

namespace tyrian::core {

// Fixed timing constants (SACRED - NEVER MODIFY)
constexpr int LOGIC_HZ = 70;
constexpr double LOGIC_TIMESTEP = 1.0 / 70.0;  // 14.285714ms
constexpr auto LOGIC_DURATION = std::chrono::microseconds(14285);  // 14.285ms

// Modern rendering targets
constexpr int RENDER_HZ_MIN = 60;
constexpr int RENDER_HZ_MAX = 144;
constexpr auto RENDER_MIN_DURATION = std::chrono::microseconds(16666);  // 16.666ms

class FrameTimer {
public:
    using TimePoint = std::chrono::high_resolution_clock::time_point;
    using Duration = std::chrono::nanoseconds;

    FrameTimer() = default;
    
    void start() { m_start = std::chrono::high_resolution_clock::now(); }
    void reset() { m_start = std::chrono::high_resolution_clock::now(); }
    
    [[nodiscard]] Duration elapsed() const {
        return std::chrono::high_resolution_clock::now() - m_start;
    }
    
    [[nodiscard]] double elapsedSeconds() const {
        return std::chrono::duration<double>(elapsed()).count();
    }
    
    [[nodiscard]] bool hasElapsed(Duration target) const {
        return elapsed() >= target;
    }
    
    void sleepUntil(Duration target) const {
        auto remaining = target - elapsed();
        if (remaining.count() > 0) {
            std::this_thread::sleep_for(remaining);
        }
    }

    [[nodiscard]] TimePoint getStartTime() const { return m_start; }

private:
    TimePoint m_start;
};

enum class ThreadState {
    Stopped,
    Starting,
    Running,
    Stopping
};

template<typename T>
class ThreadSafeQueue {
public:
    void push(T value) {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_queue.push(std::move(value));
        }
        m_condition.notify_one();
    }
    
    bool tryPop(T& value) {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_queue.empty()) {
            return false;
        }
        value = std::move(m_queue.front());
        m_queue.pop();
        return true;
    }
    
    bool waitAndPop(T& value) {
        std::unique_lock<std::mutex> lock(m_mutex);
        m_condition.wait(lock, [this] { return !m_queue.empty() || m_shutdown; });
        
        if (m_shutdown && m_queue.empty()) {
            return false;
        }
        
        value = std::move(m_queue.front());
        m_queue.pop();
        return true;
    }
    
    void shutdown() {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_shutdown = true;
        }
        m_condition.notify_all();
    }

private:
    std::queue<T> m_queue;
    std::mutex m_mutex;
    std::condition_variable m_condition;
    bool m_shutdown = false;
};

struct GameState {
    // Game state snapshot for rendering
    uint64_t frameNumber = 0;
    double interpolationAlpha = 0.0;
    
    // Player state
    struct Player {
        float x = 160.0f;
        float y = 100.0f;
        float velocityX = 0.0f;
        float velocityY = 0.0f;
        int health = 100;
        int score = 0;
    } player;
    
    // Enemy state (simplified)
    struct Enemy {
        float x, y;
        int type;
        bool active;
    };
    std::vector<Enemy> enemies;
    
    // Bullet state
    struct Bullet {
        float x, y;
        float velocityX, velocityY;
        bool isPlayer;
        int damage;
    };
    std::vector<Bullet> bullets;
    
    // Input state
    struct Input {
        bool up = false;
        bool down = false;
        bool left = false;
        bool right = false;
        bool fire = false;
        bool bomb = false;
    } input, previousInput;
    
    // Game state
    bool gameOver = false;
    bool paused = false;
    int level = 1;
    double gameTime = 0.0;
};

class GameLoop {
public:
    GameLoop();
    ~GameLoop();
    
    // Lifecycle
    bool initialize();
    void run();
    void shutdown();
    
    // State access
    [[nodiscard]] const GameState& getCurrentState() const { return m_currentState; }
    [[nodiscard]] const GameState& getPreviousState() const { return m_previousState; }
    
    // Control
    void requestShutdown() { m_shutdownRequested = true; }
    [[nodiscard]] bool isRunning() const { return m_running; }

private:
    // Thread functions
    void logicThreadFunction();
    void renderThreadFunction();
    
    // Logic updates (70Hz fixed)
    void updateLogic(double deltaTime);
    void processInput();
    void updatePhysics(double deltaTime);
    void updateAI(double deltaTime);
    void updateCollisions();
    void updateGamestate();
    
    // Rendering (variable Hz)
    void render(double interpolationAlpha);
    void renderFrame(const GameState& state, double alpha);
    
    // State management
    void captureState();
    void interpolateStates(double alpha);
    
    // Threading
    std::thread m_logicThread;
    std::thread m_renderThread;
    
    std::atomic<ThreadState> m_logicState{ThreadState::Stopped};
    std::atomic<ThreadState> m_renderState{ThreadState::Stopped};
    std::atomic<bool> m_shutdownRequested{false};
    std::atomic<bool> m_running{false};
    
    // State synchronization
    GameState m_currentState;
    GameState m_previousState;
    mutable std::mutex m_stateMutex;
    
    // Frame timing
    FrameTimer m_logicTimer;
    FrameTimer m_renderTimer;
    
    // Performance monitoring
    struct PerformanceStats {
        uint64_t logicFrames = 0;
        uint64_t renderFrames = 0;
        double logicFPS = 0.0;
        double renderFPS = 0.0;
        double logicFrameTime = 0.0;
        double renderFrameTime = 0.0;
        FrameTimer fpsTimer;
    } m_stats;
    
    // Rendering
    std::unique_ptr<tyrian::graphics::vulkan::VulkanRenderer> m_renderer;
    
    // Post-processing
    std::unique_ptr<tyrian::graphics::postprocess::PostProcessManager> m_postProcessManager;
    
    // Audio
    tyrian::audio::AudioConfig m_audioConfig;
    
    // Feature flags reference
    const FeatureFlags& m_features = g_features;
};

// Factory function
std::unique_ptr<GameLoop> createGameLoop();

} // namespace tyrian::core