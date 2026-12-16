add_library(nexora_c_filesystem
    src/filesystem.c
)

add_library(NEXORA::CFilesystem ALIAS nexora_c_filesystem)

target_include_directories(nexora_c_filesystem
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

target_compile_features(nexora_c_filesystem PUBLIC c_std_17)

target_link_libraries(nexora_c_filesystem
    PUBLIC
        NEXORA::BuildOptions
        NEXORA::CFoundation
)

if(NEXORA_BUILD_TESTS)
    add_executable(nexora_c_filesystem_tests
        tests/filesystem_tests.c
    )

    nexora_enable_test_assertions(nexora_c_filesystem_tests)

    target_link_libraries(nexora_c_filesystem_tests
        PRIVATE
            NEXORA::CFilesystem
            NEXORA::BuildOptions
    )

    add_test(
        NAME NEXORA.C.Filesystem
        COMMAND nexora_c_filesystem_tests
    )
endif()

message(STATUS "NEXORA C Filesystem configuration loaded")
