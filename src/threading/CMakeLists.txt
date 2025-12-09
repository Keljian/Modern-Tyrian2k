add_library(Threading STATIC
    # Placeholder - will add files as we implement
)

target_include_directories(Threading PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(Threading PUBLIC OpenTyrianCore)

# Create placeholder file so library can build
file(WRITE ${CMAKE_CURRENT_SOURCE_DIR}/placeholder.cpp "// Placeholder\n")
target_sources(Threading PRIVATE placeholder.cpp)
