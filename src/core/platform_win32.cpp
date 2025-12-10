#include "platform_win32.h"
#include <Windows.h>
#include <iostream>
#include <thread>
#include <intrin.h>
#include <SDL3/SDL.h>

namespace tyrian::platform {

// Timer implementation
Timer::Timer() {
    LARGE_INTEGER freq;
    QueryPerformanceFrequency(&freq);
    m_frequency = static_cast<double>(freq.QuadPart);
    reset();
}

void Timer::reset() {
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    m_startTime = now.QuadPart;
}

double Timer::getElapsedSeconds() const {
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return static_cast<double>(now.QuadPart - m_startTime) / m_frequency;
}

double Timer::getElapsedMilliseconds() const {
    return getElapsedSeconds() * 1000.0;
}

int64_t Timer::getElapsedMicroseconds() const {
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return static_cast<int64_t>(
        (static_cast<double>(now.QuadPart - m_startTime) / m_frequency) * 1000000.0
    );
}

// CPU feature detection
CPUFeatures detectCPUFeatures() {
    CPUFeatures features;

    // Get CPU info using __cpuid
    int cpuInfo[4] = {0};

    // Get brand string
    char brandString[64] = {0};
    __cpuid(cpuInfo, 0x80000000);
    if (static_cast<unsigned int>(cpuInfo[0]) >= 0x80000004) {
        __cpuid(reinterpret_cast<int*>(brandString), 0x80000002);
        __cpuid(reinterpret_cast<int*>(brandString + 16), 0x80000003);
        __cpuid(reinterpret_cast<int*>(brandString + 32), 0x80000004);
        features.brandString = brandString;
        // Trim leading/trailing spaces
        size_t start = features.brandString.find_first_not_of(" \t");
        size_t end = features.brandString.find_last_not_of(" \t");
        if (start != std::string::npos && end != std::string::npos) {
            features.brandString = features.brandString.substr(start, end - start + 1);
        }
    }

    // Get feature flags
    __cpuid(cpuInfo, 1);
    features.hasSSE2 = (cpuInfo[3] & (1 << 26)) != 0;
    features.hasFMA = (cpuInfo[2] & (1 << 12)) != 0;

    // Check AVX
    features.hasAVX = (cpuInfo[2] & (1 << 28)) != 0;

    // Check extended features (leaf 7)
    __cpuidex(cpuInfo, 7, 0);
    features.hasAVX2 = (cpuInfo[1] & (1 << 5)) != 0;
    features.hasAVX512 = (cpuInfo[1] & (1 << 16)) != 0;  // AVX512F

    // Get core/thread count
    features.threadCount = static_cast<int>(std::thread::hardware_concurrency());

    // Try to get physical core count via Windows API
    DWORD length = 0;
    GetLogicalProcessorInformation(nullptr, &length);
    if (length > 0) {
        auto buffer = std::make_unique<SYSTEM_LOGICAL_PROCESSOR_INFORMATION[]>(
            length / sizeof(SYSTEM_LOGICAL_PROCESSOR_INFORMATION)
        );
        if (GetLogicalProcessorInformation(buffer.get(), &length)) {
            int coreCount = 0;
            DWORD offset = 0;
            while (offset + sizeof(SYSTEM_LOGICAL_PROCESSOR_INFORMATION) <= length) {
                auto* info = reinterpret_cast<SYSTEM_LOGICAL_PROCESSOR_INFORMATION*>(
                    reinterpret_cast<uint8_t*>(buffer.get()) + offset
                );
                if (info->Relationship == RelationProcessorCore) {
                    ++coreCount;
                }
                offset += sizeof(SYSTEM_LOGICAL_PROCESSOR_INFORMATION);
            }
            features.coreCount = coreCount;
        }
    }

    // Fallback if we couldn't get core count
    if (features.coreCount == 0) {
        features.coreCount = features.threadCount;
    }

    return features;
}

// Memory info
MemoryInfo getMemoryInfo() {
    MemoryInfo info;

    MEMORYSTATUSEX memStatus;
    memStatus.dwLength = sizeof(memStatus);
    if (GlobalMemoryStatusEx(&memStatus)) {
        info.totalPhysicalMB = memStatus.ullTotalPhys / (1024 * 1024);
        info.availablePhysicalMB = memStatus.ullAvailPhys / (1024 * 1024);
        info.totalVirtualMB = memStatus.ullTotalVirtual / (1024 * 1024);
        info.availableVirtualMB = memStatus.ullAvailVirtual / (1024 * 1024);
    }

    return info;
}

// Process priority
void setHighPriorityProcess() {
    SetPriorityClass(GetCurrentProcess(), HIGH_PRIORITY_CLASS);
    std::cout << "[Platform] Set process priority to HIGH\n";
}

void setRealtimeThread() {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    std::cout << "[Platform] Set thread priority to TIME_CRITICAL\n";
}

// Console helpers
void enableVirtualTerminal() {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD dwMode = 0;
        if (GetConsoleMode(hOut, &dwMode)) {
            dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
            SetConsoleMode(hOut, dwMode);
        }
    }
}

// SDL3-specific platform functions
namespace sdl3_platform {

// Initialize SDL3 with proper error handling
bool initializeSDL3() {
    // Set SDL3 hints for optimal performance (SDL3 API)
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "direct3d11");
    SDL_SetHint(SDL_HINT_RENDER_VSYNC, "1");
    // Note: SDL3 removed some hints - using only those that exist

    // Initialize SDL3
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) {
        std::cerr << "[SDL3] Failed to initialize: " << SDL_GetError() << "\n";
        return false;
    }

    std::cout << "[SDL3] Initialized successfully\n";
    return true;
}

// Get SDL3 video driver info
std::string getVideoDriverInfo() {
    const char* driver = SDL_GetCurrentVideoDriver();
    std::cout << "[SDL3] Video driver: " << (driver ? driver : "Unknown") << "\n";
    
    // List available drivers
    int numDrivers = SDL_GetNumVideoDrivers();
    std::cout << "[SDL3] Available drivers:\n";
    for (int i = 0; i < numDrivers; i++) {
        std::cout << "  " << i << ": " << SDL_GetVideoDriver(i) << "\n";
    }
    
    return driver ? std::string(driver) : "Unknown";
}

// Get SDL3 audio driver info
std::string getAudioDriverInfo() {
    const char* driver = SDL_GetCurrentAudioDriver();
    std::cout << "[SDL3] Audio driver: " << (driver ? driver : "Unknown") << "\n";
    
    // List available drivers
    int numDrivers = SDL_GetNumAudioDrivers();
    std::cout << "[SDL3] Available drivers:\n";
    for (int i = 0; i < numDrivers; i++) {
        std::cout << "  " << i << ": " << SDL_GetAudioDriver(i) << "\n";
    }
    
    return driver ? std::string(driver) : "Unknown";
}

// Get display information
void getDisplayInfo() {
    SDL_DisplayID primaryDisplay = SDL_GetPrimaryDisplay();
    const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(primaryDisplay);
    
    if (mode) {
        std::cout << "[SDL3] Primary display: " << mode->w << "x" << mode->h 
                  << " @ " << mode->refresh_rate << "Hz\n";
        std::cout << "[SDL3] Display format: " << SDL_GetPixelFormatName(mode->format) << "\n";
    }
}

// Check for SDL3 features
void checkSDL3Features() {
    std::cout << "[SDL3] Feature checking (placeholder - SDL3 API changed)\n";
    // Note: SDL3 removed many of these functions
    // TODO: Update to use SDL3's new GPU API when implementing Vulkan renderer
}

// Cleanup SDL3
void cleanupSDL3() {
    SDL_Quit();
    std::cout << "[SDL3] Shutdown complete\n";
}

} // namespace sdl3_platform

} // namespace tyrian::platform
