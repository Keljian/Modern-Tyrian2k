add_library(OpenTyrianCore STATIC
    feature_flags.cpp
    platform_win32.cpp
)

target_include_directories(OpenTyrianCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(OpenTyrianCore PUBLIC glm::glm)
