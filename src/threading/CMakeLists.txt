add_library(Threading STATIC
    job_system.cpp
)

target_include_directories(Threading PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(Threading PUBLIC OpenTyrianCore)

# Threading support
if(ENABLE_MULTITHREADING)
    target_compile_definitions(Threading PUBLIC TYRIAN_MULTITHREADING_ENABLED)
    target_compile_definitions(Threading PUBLIC TYRIAN_JOB_SYSTEM_ENABLED)
endif()
