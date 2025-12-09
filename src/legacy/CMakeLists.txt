add_library(Legacy STATIC
    # Placeholder - will add files as we implement
)

target_include_directories(Legacy PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(Legacy PUBLIC OpenTyrianCore SDL2::SDL2)

# Create placeholder file so library can build
file(WRITE ${CMAKE_CURRENT_SOURCE_DIR}/placeholder.cpp "// Placeholder\n")
target_sources(Legacy PRIVATE placeholder.cpp)
