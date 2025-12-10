add_library(GraphicsEngine STATIC
    vulkan/vulkan_renderer.cpp
    sprite_manager.cpp
    postprocess/post_process_system.cpp
)

target_include_directories(GraphicsEngine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(GraphicsEngine PUBLIC OpenTyrianCore SDL3::SDL3)

if(ENABLE_VULKAN AND Vulkan_FOUND)
    target_link_libraries(GraphicsEngine PUBLIC Vulkan::Vulkan)
    target_compile_definitions(GraphicsEngine PUBLIC TYRIAN_VULKAN_ENABLED)
endif()

# Find nlohmann/json for sprite metadata
find_package(nlohmann_json QUIET)
if(nlohmann_json_FOUND)
    target_link_libraries(GraphicsEngine PUBLIC nlohmann_json::nlohmann_json)
else()
    # Fallback: assume header is available
    target_compile_definitions(GraphicsEngine PUBLIC NLOHMANN_JSON_HEADER_ONLY)
endif()
