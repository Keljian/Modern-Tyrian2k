add_library(AudioEngine STATIC
    # Placeholder - will add files as we implement
)

target_include_directories(AudioEngine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(AudioEngine PUBLIC OpenTyrianCore SDL2::SDL2)

# Create placeholder file so library can build
file(WRITE ${CMAKE_CURRENT_SOURCE_DIR}/placeholder.cpp "// Placeholder\n")
target_sources(AudioEngine PRIVATE placeholder.cpp)
