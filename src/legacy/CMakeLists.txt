# Legacy library - placeholder for future legacy OpenTyrian code
# Will contain: sdl_renderer.cpp, xbrz_scaler.cpp, lds_play.cpp, loudness.cpp

add_library(Legacy STATIC
    placeholder.cpp
)

target_include_directories(Legacy PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(Legacy PUBLIC OpenTyrianCore SDL3::SDL3)
