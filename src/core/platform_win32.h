#pragma once

#include <cstdint>
#include <string>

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

} // namespace tyrian::platform
