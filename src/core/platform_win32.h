#pragma once

#include <cstdint>
#include <string>

// Forward declare SDL3 types
struct SDL_Window;

namespace tyrian::platform {

// High-resolution timer
class Timer {
public:
    Timer();
    void reset();
    [[nodiscard]] double getElapsedSeconds() const;
    [[nodiscard]] double getElapsedMilliseconds() const;
    [[nodiscard]] int64_t getElapsedMicroseconds() const;

private:
    int64_t m_startTime;
    double m_frequency;
};

// CPU feature detection
struct CPUFeatures {
    bool hasSSE2 = false;
    bool hasAVX = false;
    bool hasAVX2 = false;
    bool hasAVX512 = false;
    bool hasFMA = false;
    std::string brandString;
    int coreCount = 0;
    int threadCount = 0;
};

[[nodiscard]] CPUFeatures detectCPUFeatures();

// Memory info
struct MemoryInfo {
    uint64_t totalPhysicalMB = 0;
    uint64_t availablePhysicalMB = 0;
    uint64_t totalVirtualMB = 0;
    uint64_t availableVirtualMB = 0;
};

[[nodiscard]] MemoryInfo getMemoryInfo();

// Process priority
void setHighPriorityProcess();
void setRealtimeThread();

// Console helpers
void enableVirtualTerminal();

// SDL3-specific platform functions
namespace sdl3_platform {
    bool initializeSDL3();
    std::string getVideoDriverInfo();
    std::string getAudioDriverInfo();
    void getDisplayInfo();
    void checkSDL3Features();
    void cleanupSDL3();
}

} // namespace tyrian::platform
