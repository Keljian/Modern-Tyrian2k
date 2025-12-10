add_library(AudioEngine STATIC
    audio_engine.cpp
)

target_include_directories(AudioEngine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(AudioEngine PUBLIC OpenTyrianCore SDL3::SDL3)

if(ENABLE_MODERN_AUDIO)
    target_compile_definitions(AudioEngine PUBLIC TYRIAN_MODERN_AUDIO_ENABLED)
endif()
