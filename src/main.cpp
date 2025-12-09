#include "core/feature_flags.h"
#include "core/platform_win32.h"
#include <SDL.h>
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

    // Memory info
    auto memInfo = tyrian::platform::getMemoryInfo();
    std::cout << "[Platform] Physical Memory: "
              << memInfo.availablePhysicalMB << " MB / "
              << memInfo.totalPhysicalMB << " MB\n\n";

    // Load feature flags
    tyrian::core::g_features.loadFromFile("config/features.cfg");
    std::cout << "[Core] Preset: " << tyrian::core::g_features.getPresetName() << "\n\n";

    // Initialize SDL
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) < 0) {
        std::cerr << "[SDL] Failed to initialize: " << SDL_GetError() << "\n";
        return 1;
    }
    std::cout << "[SDL] Initialized successfully\n";

    // Create window
    SDL_Window* window = SDL_CreateWindow(
        "OpenTyrian Modern",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        1280, 720,
        SDL_WINDOW_SHOWN
    );

    if (!window) {
        std::cerr << "[SDL] Failed to create window: " << SDL_GetError() << "\n";
        SDL_Quit();
        return 1;
    }
    std::cout << "[SDL] Window created: 1280x720\n\n";

    // Main loop placeholder
    std::cout << "========================================\n";
    std::cout << "Press ESC to exit\n";
    std::cout << "========================================\n\n";

    bool running = true;
    SDL_Event event;

    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            }
            else if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_ESCAPE) {
                    running = false;
                }
            }
        }

        SDL_Delay(16);  // ~60 FPS placeholder
    }

    // Cleanup
    SDL_DestroyWindow(window);
    SDL_Quit();

    std::cout << "\n[Core] Shutting down\n";
    return 0;
}
