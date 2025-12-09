add_library(GraphicsEngine STATIC
    # Placeholder - will add files as we implement
)

target_include_directories(GraphicsEngine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(GraphicsEngine PUBLIC OpenTyrianCore SDL2::SDL2)

if(ENABLE_VULKAN AND Vulkan_FOUND)
    target_link_libraries(GraphicsEngine PUBLIC Vulkan::Vulkan)
    target_compile_definitions(GraphicsEngine PUBLIC TYRIAN_VULKAN_ENABLED)
endif()

# Create placeholder file so library can build
file(WRITE ${CMAKE_CURRENT_SOURCE_DIR}/placeholder.cpp "// Placeholder\n")
target_sources(GraphicsEngine PRIVATE placeholder.cpp)
