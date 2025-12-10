add_library(OpenTyrianSave STATIC
    save_system.cpp
)

target_include_directories(OpenTyrianSave PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(OpenTyrianSave PUBLIC
    OpenTyrianCore
)

# Save system with backward compatibility
target_compile_definitions(OpenTyrianSave PUBLIC TYRIAN_SAVE_SYSTEM)

# Add optional dependencies
find_package(ZLIB QUIET)
if(ZLIB_FOUND)
    target_link_libraries(OpenTyrianSave PUBLIC ZLIB::ZLIB)
else()
    message(WARNING "ZLIB not found, save compression will be disabled")
endif()

find_package(nlohmann_json CONFIG QUIET)
if(nlohmann_json_FOUND)
    target_link_libraries(OpenTyrianSave PUBLIC nlohmann_json::nlohmann_json)
else()
    message(WARNING "nlohmann_json not found, JSON save features will be disabled")
endif()