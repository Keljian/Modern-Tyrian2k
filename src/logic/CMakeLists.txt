add_library(OpenTyrianLogic STATIC
    # Placeholder - will add files as we implement
)

target_include_directories(OpenTyrianLogic PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(OpenTyrianLogic PUBLIC OpenTyrianCore)

# Create placeholder file so library can build
file(WRITE ${CMAKE_CURRENT_SOURCE_DIR}/placeholder.cpp "// Placeholder\n")
target_sources(OpenTyrianLogic PRIVATE placeholder.cpp)
