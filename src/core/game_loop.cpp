#include "game_loop.h"
#include "platform_win32.h"
#include "threading/job_system.h"
#include "graphics/vulkan/vulkan_renderer.h"
#include "audio/audio_engine.h"
#include "logic/authentic_game_logic.h"
#include <SDL3/SDL.h>
#include <iostream>
#include <algorithm>
#include <cmath>

namespace tyrian::core {

GameLoop::GameLoop() = default;

GameLoop::~GameLoop() {
    shutdown();
}

bool GameLoop::initialize() {
    std::cout << "[GameLoop] Initializing modern game loop architecture\n";
    
    // Initialize job system if multithreading is enabled
    if (m_features.useMultithreading) {
        tyrian::threading::JobSystemManager::initialize();
        std::cout << "[GameLoop] Job system initialized\n";
    }
    
    // Initialize audio system
    m_audioConfig.sampleRate = m_features.useHighSampleRate ? 96000 : 44100;
    m_audioConfig.enableSpatialAudio = m_features.useSpatialAudio;
    m_audioConfig.enableEffects = m_features.useAudioEffects;
    
    if (m_features.useModernAudio) {
        tyrian::audio::AudioManagerManager::initialize(m_audioConfig);
        std::cout << "[GameLoop] Modern audio: ENABLED\n";
    } else {
        std::cout << "[GameLoop] Modern audio: DISABLED (legacy mode)\n";
    }
    
    // Initialize performance monitoring
    m_stats.fpsTimer.start();
    
    // Initialize renderer
    if (m_features.useVulkanRenderer) {
        m_renderer = tyrian::graphics::vulkan::VulkanRenderer::create();
        std::cout << "[GameLoop] Vulkan renderer: ENABLED\n";
    } else {
        m_renderer = std::make_unique<tyrian::graphics::vulkan::NullRenderer>();
        std::cout << "[GameLoop] Vulkan renderer: DISABLED (using null renderer)\n";
    }
    
    // Initialize post-processing
    if (m_features.usePostProcessing) {
        m_postProcessManager = std::make_unique<tyrian::graphics::postprocess::PostProcessManager>();
        if (m_postProcessManager->initialize(1280, 720)) {
            std::cout << "[GameLoop] Post-processing: ENABLED\n";
        } else {
            std::cout << "[GameLoop] Post-processing: FAILED\n";
        }
    } else {
        std::cout << "[GameLoop] Post-processing: DISABLED\n";
    }
    
    // Initialize authentic game logic if enabled
    if (m_features.useAuthenticLogic) {
        std::cout << "[GameLoop] Initializing authentic OpenTyrian game logic\n";
        tyrian::logic::createGameState();
    }
    
    // Initialize game state
    m_currentState.frameNumber = 0;
    m_currentState.gameTime = 0.0;
    m_currentState.player.x = 160.0f;
    m_currentState.player.y = 100.0f;
    
    // Initialize enemy and bullet arrays
    m_currentState.enemies.resize(50);  // Max 50 enemies
    m_currentState.bullets.resize(200);  // Max 200 bullets
    
    for (auto& enemy : m_currentState.enemies) {
        enemy.active = false;
    }
    
    m_previousState = m_currentState;
    
    std::cout << "[GameLoop] Logic thread: " << LOGIC_HZ << "Hz (" << LOGIC_TIMESTEP * 1000.0 << "ms)\n";
    std::cout << "[GameLoop] Render thread: " << RENDER_HZ_MIN << "-" << RENDER_HZ_MAX << "Hz (variable)\n";
    
    if (m_features.useMultithreading) {
        std::cout << "[GameLoop] Multithreading: ENABLED\n";
    } else {
        std::cout << "[GameLoop] Multithreading: DISABLED (single-threaded mode)\n";
    }
    
    return true;
}

void GameLoop::run() {
    std::cout << "[GameLoop] Starting game loop\n";
    
    m_running = true;
    
    if (m_features.useMultithreading) {
        // Start threads
        m_logicState = ThreadState::Starting;
        m_renderState = ThreadState::Starting;
        
        m_logicThread = std::thread(&GameLoop::logicThreadFunction, this);
        m_renderThread = std::thread(&GameLoop::renderThreadFunction, this);
        
        // Wait for threads to be ready
        while (m_logicState != ThreadState::Running || m_renderState != ThreadState::Running) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        
        std::cout << "[GameLoop] Both threads started successfully\n";
        
        // Main thread handles input and coordination
        while (!m_shutdownRequested) {
            processInput();
            
            // Update performance stats
            if (m_stats.fpsTimer.elapsedSeconds() >= 1.0) {
                m_stats.logicFPS = static_cast<double>(m_stats.logicFrames);
                m_stats.renderFPS = static_cast<double>(m_stats.renderFrames);
                
                if (m_features.enableProfiling) {
                    std::cout << "[GameLoop] Logic: " << m_stats.logicFPS 
                              << " FPS, Render: " << m_stats.renderFPS << " FPS\n";
                }
                
                m_stats.logicFrames = 0;
                m_stats.renderFrames = 0;
                m_stats.fpsTimer.reset();
            }
            
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        
        // Signal threads to stop
        m_logicState = ThreadState::Stopping;
        m_renderState = ThreadState::Stopping;
        
        // Wait for threads to finish
        if (m_logicThread.joinable()) {
            m_logicThread.join();
        }
        if (m_renderThread.joinable()) {
            m_renderThread.join();
        }
        
    } else {
        // Single-threaded mode (original behavior)
        std::cout << "[GameLoop] Running in single-threaded mode\n";
        
        FrameTimer frameTimer;
        double accumulator = 0.0;
        
        while (!m_shutdownRequested) {
            frameTimer.reset();
            
            processInput();
            
            // Fixed timestep logic updates
            accumulator += frameTimer.elapsedSeconds();
            while (accumulator >= LOGIC_TIMESTEP) {
                updateLogic(LOGIC_TIMESTEP);
                accumulator -= LOGIC_TIMESTEP;
            }
            
            // Render with interpolation
            double alpha = accumulator / LOGIC_TIMESTEP;
            render(alpha);
            
            // Frame rate limiting
            auto frameTime = frameTimer.elapsed();
            auto targetFrameTime = std::chrono::duration<double>(1.0 / RENDER_HZ_MIN);
            if (frameTime < targetFrameTime) {
                std::this_thread::sleep_for(targetFrameTime - frameTime);
            }
        }
    }
    
    m_running = false;
    std::cout << "[GameLoop] Game loop terminated\n";
}

void GameLoop::shutdown() {
    if (m_running) {
        requestShutdown();
        
        // Give threads time to shutdown gracefully
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    // Shutdown job system
    if (m_features.useMultithreading) {
        tyrian::threading::JobSystemManager::shutdown();
    }
    
    // Shutdown audio system
    if (m_features.useModernAudio) {
        tyrian::audio::AudioManagerManager::shutdown();
    }
    
    m_running = false;
}

void GameLoop::logicThreadFunction() {
    std::cout << "[GameLoop] Logic thread started\n";
    
    m_logicState = ThreadState::Running;
    m_logicTimer.start();
    
    FrameTimer fpsTimer;
    fpsTimer.start();
    
    while (m_logicState == ThreadState::Running && !m_shutdownRequested) {
        m_logicTimer.reset();
        
        // Fixed timestep update
        updateLogic(LOGIC_TIMESTEP);
        
        // Frame rate limiting to exactly 70Hz
        m_logicTimer.sleepUntil(LOGIC_DURATION);
        
        m_stats.logicFrames++;
        m_stats.logicFrameTime = m_logicTimer.elapsedSeconds() * 1000.0;
    }
    
    m_logicState = ThreadState::Stopped;
    std::cout << "[GameLoop] Logic thread stopped\n";
}

void GameLoop::renderThreadFunction() {
    std::cout << "[GameLoop] Render thread started\n";
    
    m_renderState = ThreadState::Running;
    m_renderTimer.start();
    
    while (m_renderState == ThreadState::Running && !m_shutdownRequested) {
        m_renderTimer.reset();
        
        // Calculate interpolation based on frame timing
        double alpha = 0.0;
        if (m_features.useFrameInterpolation) {
            // Interpolate between logic frames
            auto now = std::chrono::high_resolution_clock::now();
            auto sinceLastLogic = now - m_logicTimer.getStartTime();
            alpha = std::chrono::duration<double>(sinceLastLogic).count() / LOGIC_TIMESTEP;
            alpha = std::clamp(alpha, 0.0, 1.0);
        }
        
        render(alpha);
        
        m_stats.renderFrames++;
        m_stats.renderFrameTime = m_renderTimer.elapsedSeconds() * 1000.0;
        
        // Adaptive frame rate limiting
        auto frameTime = m_renderTimer.elapsed();
        auto targetTime = std::chrono::duration<double>(1.0 / RENDER_HZ_MAX);
        
        if (frameTime < targetTime) {
            std::this_thread::sleep_for(targetTime - frameTime);
        }
    }
    
    m_renderState = ThreadState::Stopped;
    std::cout << "[GameLoop] Render thread stopped\n";
}

void GameLoop::updateLogic(double deltaTime) {
    // Store previous state for interpolation
    std::lock_guard<std::mutex> lock(m_stateMutex);
    m_previousState = m_currentState;
    
    // Update game time
    m_currentState.gameTime += deltaTime;
    m_currentState.frameNumber++;
    
    // Game logic updates
    if (!m_currentState.paused && !m_currentState.gameOver) {
        updatePhysics(deltaTime);
        updateAI(deltaTime);
        updateCollisions();
        updateGamestate();
    }
}

void GameLoop::processInput() {
    SDL_Event event;
    
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT) {
            requestShutdown();
        }
        else if (event.type == SDL_EVENT_KEY_DOWN) {
            switch (event.key.key) {
                case SDLK_ESCAPE:
                    requestShutdown();
                    break;
                case SDLK_UP:
                    m_currentState.input.up = true;
                    break;
                case SDLK_DOWN:
                    m_currentState.input.down = true;
                    break;
                case SDLK_LEFT:
                    m_currentState.input.left = true;
                    break;
                case SDLK_RIGHT:
                    m_currentState.input.right = true;
                    break;
                case SDLK_SPACE:
                    m_currentState.input.fire = true;
                    break;
            }
        }
        else if (event.type == SDL_EVENT_KEY_UP) {
            switch (event.key.key) {
                case SDLK_UP:
                    m_currentState.input.up = false;
                    break;
                case SDLK_DOWN:
                    m_currentState.input.down = false;
                    break;
                case SDLK_LEFT:
                    m_currentState.input.left = false;
                    break;
                case SDLK_RIGHT:
                    m_currentState.input.right = false;
                    break;
                case SDLK_SPACE:
                    m_currentState.input.fire = false;
                    break;
            }
        }
    }
}

void GameLoop::updatePhysics(double deltaTime) {
    const float moveSpeed = 200.0f;  // pixels per second
    
    // Update player velocity based on input
    m_currentState.player.velocityX = 0.0f;
    m_currentState.player.velocityY = 0.0f;
    
    if (m_currentState.input.up) m_currentState.player.velocityY -= moveSpeed;
    if (m_currentState.input.down) m_currentState.player.velocityY += moveSpeed;
    if (m_currentState.input.left) m_currentState.player.velocityX -= moveSpeed;
    if (m_currentState.input.right) m_currentState.player.velocityX += moveSpeed;
    
    // Update player position
    m_currentState.player.x += m_currentState.player.velocityX * static_cast<float>(deltaTime);
    m_currentState.player.y += m_currentState.player.velocityY * static_cast<float>(deltaTime);
    
    // Clamp to screen bounds (320x200 original resolution)
    m_currentState.player.x = std::clamp(m_currentState.player.x, 0.0f, 320.0f);
    m_currentState.player.y = std::clamp(m_currentState.player.y, 0.0f, 200.0f);
    
    // Update bullets using job system if available
    if (m_features.useMultithreading && m_features.useJobSystem) {
        // Parallel bullet update
        tyrian::threading::parallelFor(size_t(0), m_currentState.bullets.size(), 
            [this, deltaTime](size_t i) {
                auto& bullet = m_currentState.bullets[i];
                bullet.x += bullet.velocityX * static_cast<float>(deltaTime);
                bullet.y += bullet.velocityY * static_cast<float>(deltaTime);
            });
        
        // Remove off-screen bullets (single-threaded for now)
        m_currentState.bullets.erase(
            std::remove_if(m_currentState.bullets.begin(), m_currentState.bullets.end(),
                [](const GameState::Bullet& b) {
                    return b.x < -50 || b.x > 370 || b.y < -50 || b.y > 250;
                }),
            m_currentState.bullets.end()
        );
    } else {
        // Single-threaded bullet update
        for (auto& bullet : m_currentState.bullets) {
            bullet.x += bullet.velocityX * static_cast<float>(deltaTime);
            bullet.y += bullet.velocityY * static_cast<float>(deltaTime);
        }
        
        // Remove off-screen bullets
        m_currentState.bullets.erase(
            std::remove_if(m_currentState.bullets.begin(), m_currentState.bullets.end(),
                [](const GameState::Bullet& b) {
                    return b.x < -50 || b.x > 370 || b.y < -50 || b.y > 250;
                }),
            m_currentState.bullets.end()
        );
    }
}

void GameLoop::updateAI(double deltaTime) {
    // Update enemy AI using job system if available
    if (m_features.useMultithreading && m_features.useJobSystem) {
        // Parallel enemy AI update
        tyrian::threading::parallelFor(size_t(0), m_currentState.enemies.size(),
            [this, deltaTime](size_t i) {
                auto& enemy = m_currentState.enemies[i];
                if (!enemy.active) return;
                
                // Simple sine wave movement
                enemy.x += std::sin(m_currentState.gameTime * 2.0) * 50.0f * static_cast<float>(deltaTime);
                enemy.y += 20.0f * static_cast<float>(deltaTime);
                
                // Remove if off screen
                if (enemy.y > 220) {
                    enemy.active = false;
                }
            });
    } else {
        // Single-threaded enemy AI update
        for (auto& enemy : m_currentState.enemies) {
            if (!enemy.active) continue;
            
            // Simple sine wave movement
            enemy.x += std::sin(m_currentState.gameTime * 2.0) * 50.0f * static_cast<float>(deltaTime);
            enemy.y += 20.0f * static_cast<float>(deltaTime);
            
            // Remove if off screen
            if (enemy.y > 220) {
                enemy.active = false;
            }
        }
    }
    
    // Spawn new enemies periodically
    static double spawnTimer = 0.0;
    spawnTimer += deltaTime;
    
    if (spawnTimer > 2.0) {  // Spawn every 2 seconds
        spawnTimer = 0.0;
        
        // Find inactive enemy slot
        for (auto& enemy : m_currentState.enemies) {
            if (!enemy.active) {
                enemy.active = true;
                enemy.x = static_cast<float>(rand() % 280 + 20);
                enemy.y = -20.0f;
                enemy.type = rand() % 3;
                break;
            }
        }
    }
}

void GameLoop::updateCollisions() {
    // Player bullets vs enemies
    for (auto& bullet : m_currentState.bullets) {
        if (!bullet.isPlayer) continue;
        
        for (auto& enemy : m_currentState.enemies) {
            if (!enemy.active) continue;
            
            float dx = bullet.x - enemy.x;
            float dy = bullet.y - enemy.y;
            float distance = std::sqrt(dx * dx + dy * dy);
            
            if (distance < 20.0f) {  // Simple circle collision
                enemy.active = false;
                bullet.x = -100;  // Mark for removal
                m_currentState.player.score += 100;
                
                // Play explosion sound
                if (m_features.useModernAudio) {
                    tyrian::audio::playGameSound3D(
                        tyrian::audio::SoundType::Explosion,
                        enemy.x, enemy.y, 0.0f
                    );
                }
                break;
            }
        }
    }
    
    // Enemy bullets vs player
    for (auto& bullet : m_currentState.bullets) {
        if (bullet.isPlayer) continue;
        
        float dx = bullet.x - m_currentState.player.x;
        float dy = bullet.y - m_currentState.player.y;
        float distance = std::sqrt(dx * dx + dy * dy);
        
        if (distance < 15.0f) {
            m_currentState.player.health -= 10;
            bullet.x = -100;  // Mark for removal
            
            // Play hit sound
            if (m_features.useModernAudio) {
                tyrian::audio::playGameSound(tyrian::audio::SoundType::Hit);
            }
            
            if (m_currentState.player.health <= 0) {
                m_currentState.gameOver = true;
            }
        }
    }
}

void GameLoop::updateGamestate() {
    // Handle shooting
    static double shootTimer = 0.0;
    shootTimer += LOGIC_TIMESTEP;
    
    if (m_currentState.input.fire && shootTimer > 0.1) {  // 10 shots per second
        shootTimer = 0.0;
        
        GameState::Bullet bullet;
        bullet.x = m_currentState.player.x;
        bullet.y = m_currentState.player.y - 10;
        bullet.velocityX = 0.0f;
        bullet.velocityY = -500.0f;  // Upward
        bullet.isPlayer = true;
        bullet.damage = 10;
        
        m_currentState.bullets.push_back(bullet);
        
        // Play shoot sound
        if (m_features.useModernAudio) {
            tyrian::audio::playGameSound(tyrian::audio::SoundType::PlayerShoot);
        }
    }
    
    // Store input for next frame
    m_currentState.previousInput = m_currentState.input;
}

void GameLoop::render(double interpolationAlpha) {
    // Get interpolated state
    GameState renderState;
    {
        std::lock_guard<std::mutex> lock(m_stateMutex);
        
        if (m_features.useFrameInterpolation) {
            // Interpolate between previous and current state
            renderState = m_previousState;
            
            float alpha = static_cast<float>(interpolationAlpha);
            
            // Interpolate player position
            renderState.player.x = m_previousState.player.x + 
                (m_currentState.player.x - m_previousState.player.x) * alpha;
            renderState.player.y = m_previousState.player.y + 
                (m_currentState.player.y - m_previousState.player.y) * alpha;
            
            // Copy other state directly
            renderState.frameNumber = m_currentState.frameNumber;
            renderState.player.health = m_currentState.player.health;
            renderState.player.score = m_currentState.player.score;
            renderState.enemies = m_currentState.enemies;
            renderState.bullets = m_currentState.bullets;
            renderState.gameOver = m_currentState.gameOver;
            renderState.paused = m_currentState.paused;
            renderState.level = m_currentState.level;
        } else {
            // No interpolation - use current state
            renderState = m_currentState;
        }
    }
    
    renderFrame(renderState, interpolationAlpha);
}

void GameLoop::renderFrame(const GameState& state, double alpha) {
    // Use renderer
    if (m_renderer && m_renderer->isInitialized()) {
        // Begin post-processing frame
        if (m_postProcessManager) {
            m_postProcessManager->getPipeline().beginFrame();
        }
        
        // Clear screen
        m_renderer->clear(0.0f, 0.0f, 0.1f, 1.0f);
        
        // Draw player (as a simple rectangle for now)
        m_renderer->drawSprite(1, state.player.x - 8, state.player.y - 8, 16, 16);
        
        // Draw enemies
        for (const auto& enemy : state.enemies) {
            if (enemy.active) {
                m_renderer->drawSprite(2, enemy.x - 8, enemy.y - 8, 16, 16);
            }
        }
        
        // Draw bullets
        for (const auto& bullet : state.bullets) {
            if (bullet.isPlayer) {
                m_renderer->drawSprite(3, bullet.x - 2, bullet.y - 4, 4, 8);
            } else {
                m_renderer->drawSprite(4, bullet.x - 2, bullet.y - 4, 4, 8);
            }
        }
        
        // End frame and apply post-processing
        if (m_postProcessManager) {
            m_postProcessManager->getPipeline().endFrame();
            m_postProcessManager->getPipeline().applyEffects();
            m_postProcessManager->getPipeline().renderToScreen();
        } else {
            // Present frame without post-processing
            m_renderer->present();
        }
    }
    
    // Debug output
    static int lastFrameCount = 0;
    if (state.frameNumber != lastFrameCount) {
        lastFrameCount = static_cast<int>(state.frameNumber);
        
        if (m_features.enableProfiling && (state.frameNumber % 70 == 0)) {
            std::cout << "[Render] Frame " << state.frameNumber 
                      << " | Player: (" << static_cast<int>(state.player.x) 
                      << "," << static_cast<int>(state.player.y) << ")"
                      << " | Score: " << state.player.score
                      << " | Health: " << state.player.health << "\n";
        }
    }
}

std::unique_ptr<GameLoop> createGameLoop() {
    return std::make_unique<GameLoop>();
}

} // namespace tyrian::core