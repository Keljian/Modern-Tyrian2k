add_library(OpenTyrianCore STATIC
    feature_flags.cpp
    platform_win32.cpp
    game_loop.cpp
)

target_include_directories(OpenTyrianCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# Link glm only if found
find_package(glm CONFIG QUIET)
if(glm_FOUND)
    target_link_libraries(OpenTyrianCore PUBLIC glm::glm)
endif()

# Threading support
if(ENABLE_MULTITHREADING)
    target_compile_definitions(OpenTyrianCore PUBLIC TYRIAN_MULTITHREADING_ENABLED)
endif()
