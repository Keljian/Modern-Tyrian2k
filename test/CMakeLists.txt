if(NOT ENABLE_TESTS)
    return()
endif()

# Unit tests
add_executable(UnitTests
    unit/src/test_main.cpp
)

target_link_libraries(UnitTests PRIVATE
    Catch2::Catch2WithMain
    OpenTyrianCore
)

# Register tests with CTest
include(Catch)
catch_discover_tests(UnitTests)
