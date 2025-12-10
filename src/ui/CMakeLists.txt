add_library(OpenTyrianUI STATIC
    ui_system.cpp
)

target_include_directories(OpenTyrianUI PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(OpenTyrianUI PUBLIC
    OpenTyrianCore
)

# Link glm only if found
find_package(glm CONFIG QUIET)
if(glm_FOUND)
    target_link_libraries(OpenTyrianUI PUBLIC glm::glm)
endif()

# UI system with accessibility features
target_compile_definitions(OpenTyrianUI PUBLIC TYRIAN_MODERN_UI)