#include "core/feature_flags.h"
#include "core/platform_win32.h"
#include "core/game_loop.h"
#include <SDL3/SDL.h>
#include <iostream>

int main(int argc, char* argv[]) {
    // Enable ANSI colors in Windows console
    tyrian::platform::enableVirtualTerminal();

    std::cout << "========================================\n";
    std::cout << "OpenTyrian Modern v1.0.0\n";
    std::cout << "========================================\n\n";

    // Detect CPU features
    auto cpuFeatures = tyrian::platform::detectCPUFeatures();
    std::cout << "[Platform] CPU: " << cpuFeatures.brandString << "\n";
    std::cout << "[Platform] Cores: " << cpuFeatures.coreCount
              << " (Threads: " << cpuFeatures.threadCount << ")\n";
    std::cout << "[Platform] SSE2: " << (cpuFeatures.hasSSE2 ? "Yes" : "No") << "\n";
    std::cout << "[Platform] AVX: " << (cpuFeatures.hasAVX ? "Yes" : "No") << "\n";
    std::cout << "[Platform] AVX2: " << (cpuFeatures.hasAVX2 ? "Yes" : "No") << "\n";
    std::cout << "[Platform] AVX-512: " << (cpuFeatures.hasAVX512 ? "Yes" : "No") << "\n";
    std::cout << "[Platform] FMA: " << (cpuFeatures.hasFMA ? "Yes" : "No") << "\n\n";
    
    // Display SDL3 platform information
    std::cout << "[SDL3] Platform Information:\n";
    tyrian::platform::sdl3_platform::getVideoDriverInfo();
    tyrian::platform::sdl3_platform::getAudioDriverInfo();
    tyrian::platform::sdl3_platform::getDisplayInfo();
    tyrian::platform::sdl3_platform::checkSDL3Features();
    std::cout << "\n";

    // Memory info
    auto memInfo = tyrian::platform::getMemoryInfo();
    std::cout << "[Platform] Physical Memory: "
              << memInfo.availablePhysicalMB << " MB / "
              << memInfo.totalPhysicalMB << " MB\n\n";

    // Load feature flags
    tyrian::core::g_features.loadFromFile("config/features.cfg");
    std::cout << "[Core] Preset: " << tyrian::core::g_features.getPresetName() << "\n\n";

    // Initialize SDL3
    if (!tyrian::platform::sdl3_platform::initializeSDL3()) {
        std::cerr << "[SDL3] Failed to initialize\n";
        return 1;
    }

    // Create window with SDL3
    SDL_Window* window = SDL_CreateWindow(
        "OpenTyrian Modern",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        1280, 720,
        SDL_WINDOW_SHOWN | SDL_WINDOW_ALLOW_HIGHDPI
    );

    if (!window) {
        std::cerr << "[SDL3] Failed to create window: " << SDL_GetError() << "\n";
        tyrian::platform::sdl3_platform::cleanupSDL3();
        return 1;
    }
    std::cout << "[SDL3] Window created: 1280x720\n\n";

    // Create and initialize game loop
    auto gameLoop = tyrian::core::createGameLoop();
    if (!gameLoop->initialize()) {
        std::cerr << "[Core] Failed to initialize game loop\n";
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    std::cout << "========================================\n";
    std::cout << "Game Controls:\n";
    std::cout << "  Arrow Keys - Move ship\n";
    std::cout << "  Space - Fire weapons\n";
    std::cout << "  P - Pause game\n";
    std::cout << "  ESC - Exit game\n";
    std::cout << "========================================\n\n";

    // Run the game loop
    gameLoop->run();

    // Cleanup
    gameLoop.reset();
    SDL_DestroyWindow(window);
    tyrian::platform::sdl3_platform::cleanupSDL3();

    std::cout << "\n[Core] Shutting down\n";
    return 0;
}
