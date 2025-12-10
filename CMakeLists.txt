cmake_minimum_required(VERSION 3.25)
project(OpenTyrianModern VERSION 1.0.0 LANGUAGES CXX)

# C++20 required
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# MSVC-specific flags
if(MSVC)
    add_compile_options(
        /W4                    # Warning level 4
        /WX-                   # Warnings NOT as errors (for now)
        /MP                    # Multi-processor compilation
        /permissive-           # Conformance mode
        /Zc:__cplusplus        # Correct __cplusplus macro
        /arch:AVX512           # Enable AVX-512
        /fp:fast               # Fast floating point
    )

    # Release optimizations
    add_compile_options(
        $<$<CONFIG:Release>:/O2>      # Maximize speed
        $<$<CONFIG:Release>:/Oi>      # Intrinsics
        $<$<CONFIG:Release>:/Ot>      # Favor speed
        $<$<CONFIG:Release>:/GL>      # Whole program optimization
    )

    # Linker optimizations
    add_link_options(
        $<$<CONFIG:Release>:/LTCG>    # Link-time code generation
        $<$<CONFIG:Release>:/OPT:REF> # Eliminate unused
        $<$<CONFIG:Release>:/OPT:ICF> # COMDAT folding
    )

    # Debug configuration
    add_compile_options(
        $<$<CONFIG:Debug>:/Od>        # No optimization
        $<$<CONFIG:Debug>:/ZI>        # Edit and continue
        $<$<CONFIG:Debug>:/RTC1>      # Runtime checks
    )
endif()

# Feature flags (all default to OFF for safety)
option(ENABLE_VULKAN "Enable Vulkan renderer" OFF)
option(ENABLE_MODERN_AUDIO "Enable modern audio synthesis" OFF)
option(ENABLE_FRAME_INTERPOLATION "Enable high refresh rate interpolation" OFF)
option(ENABLE_MULTITHREADING "Enable multi-threaded systems" OFF)
option(ENABLE_SIMD "Enable SIMD optimizations" ON)
option(ENABLE_TESTS "Build test suite" ON)
option(ENABLE_BENCHMARKS "Build benchmarks" ON)

# SDL3 local installation path (x64)
set(SDL3_DIR "${CMAKE_SOURCE_DIR}/SDL3/cmake" CACHE PATH "Path to SDL3 CMake config")
list(APPEND CMAKE_PREFIX_PATH "${CMAKE_SOURCE_DIR}/SDL3")

# Find packages
find_package(SDL3 CONFIG REQUIRED)
message(STATUS "Found SDL3: ${SDL3_DIR}")

# Optional dependencies - make them truly optional
find_package(glm CONFIG)
if(NOT glm_FOUND)
    message(WARNING "GLM not found - some math features may be disabled")
endif()

find_package(ZLIB)
if(NOT ZLIB_FOUND)
    message(WARNING "ZLIB not found - compression features may be disabled")
endif()

find_package(nlohmann_json CONFIG)
if(NOT nlohmann_json_FOUND)
    message(WARNING "nlohmann_json not found - JSON features may be disabled")
endif()

find_package(stb CONFIG)
if(NOT stb_FOUND)
    message(WARNING "stb not found - some image loading features may be disabled")
endif()

find_package(OpenAL CONFIG)
if(NOT OpenAL_FOUND)
    message(WARNING "OpenAL not found - spatial audio features may be disabled")
endif()

if(ENABLE_VULKAN)
    find_package(Vulkan)
    if(Vulkan_FOUND)
        add_compile_definitions(TYRIAN_VULKAN_ENABLED)
    else()
        message(WARNING "Vulkan not found, disabling Vulkan renderer")
        set(ENABLE_VULKAN OFF)
    endif()
endif()

if(ENABLE_TESTS)
    find_package(Catch2 3 CONFIG)
    if(NOT Catch2_FOUND)
        message(WARNING "Catch2 not found, tests will be disabled")
        set(ENABLE_TESTS OFF)
    endif()
endif()

if(ENABLE_BENCHMARKS)
    find_package(benchmark CONFIG)
    if(NOT benchmark_FOUND)
        message(WARNING "Google Benchmark not found, benchmarks will be disabled")
        set(ENABLE_BENCHMARKS OFF)
    endif()
endif()

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/src)
include_directories(${CMAKE_SOURCE_DIR}/SDL3/include)

if(ENABLE_VULKAN AND Vulkan_FOUND)
    include_directories(${Vulkan_INCLUDE_DIRS})
endif()

# Add subdirectories
add_subdirectory(src/core)
add_subdirectory(src/logic)
add_subdirectory(src/graphics)
add_subdirectory(src/audio)
add_subdirectory(src/threading)
add_subdirectory(src/ui)
add_subdirectory(src/save)
add_subdirectory(src/legacy)

if(ENABLE_TESTS)
    enable_testing()
    add_subdirectory(test)
endif()

# Main executable
add_executable(OpenTyrian
    src/main.cpp
)

target_link_libraries(OpenTyrian PRIVATE
    OpenTyrianCore
    OpenTyrianLogic
    GraphicsEngine
    AudioEngine
    Threading
    OpenTyrianUI
    OpenTyrianSave
    Legacy
    SDL3::SDL3
)

# Link optional dependencies if found
if(glm_FOUND)
    target_link_libraries(OpenTyrian PRIVATE glm::glm)
endif()

if(ZLIB_FOUND)
    target_link_libraries(OpenTyrian PRIVATE ZLIB::ZLIB)
endif()

if(nlohmann_json_FOUND)
    target_link_libraries(OpenTyrian PRIVATE nlohmann_json::nlohmann_json)
endif()

if(stb_FOUND)
    target_link_libraries(OpenTyrian PRIVATE stb::stb)
endif()

if(OpenAL_FOUND)
    target_link_libraries(OpenTyrian PRIVATE OpenAL::OpenAL)
endif()

if(ENABLE_VULKAN AND Vulkan_FOUND)
    target_link_libraries(OpenTyrian PRIVATE Vulkan::Vulkan)
endif()

# Set subsystem to Windows (no console) for Release
if(MSVC)
    set_target_properties(OpenTyrian PROPERTIES
        WIN32_EXECUTABLE $<CONFIG:Release>
    )
endif()

# Copy assets to build directory
add_custom_command(TARGET OpenTyrian POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
        $<TARGET_FILE_DIR:OpenTyrian>/assets
    COMMENT "Creating assets directory"
)

# Copy config directory
add_custom_command(TARGET OpenTyrian POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
        $<TARGET_FILE_DIR:OpenTyrian>/config
    COMMENT "Creating config directory"
)

# Copy SDL3 DLL to output directory (x64)
add_custom_command(TARGET OpenTyrian POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/SDL3/lib/x64/SDL3.dll"
        $<TARGET_FILE_DIR:OpenTyrian>
    COMMENT "Copying SDL3 DLL from local x64 installation"
)

# Status messages
message(STATUS "OpenTyrian Modern Configuration:")
message(STATUS "  C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "  Vulkan: ${ENABLE_VULKAN}")
message(STATUS "  Modern Audio: ${ENABLE_MODERN_AUDIO}")
message(STATUS "  Frame Interpolation: ${ENABLE_FRAME_INTERPOLATION}")
message(STATUS "  Multithreading: ${ENABLE_MULTITHREADING}")
message(STATUS "  SIMD: ${ENABLE_SIMD}")
message(STATUS "  Tests: ${ENABLE_TESTS}")
message(STATUS "  Benchmarks: ${ENABLE_BENCHMARKS}")
