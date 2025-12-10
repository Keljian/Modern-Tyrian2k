add_library(OpenTyrianLogic STATIC
    authentic_game_logic.cpp
)

target_include_directories(OpenTyrianLogic PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(OpenTyrianLogic PUBLIC OpenTyrianCore Threading)

# Game logic preserves original behavior
target_compile_definitions(OpenTyrianLogic PUBLIC TYRIAN_AUTHENTIC_LOGIC)
