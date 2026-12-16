add_library(nexora_c_foundation
    src/allocator.c
    src/byte_buffer.c
    src/string.c
    src/utf8.c
    src/path.c
)

add_library(NEXORA::CFoundation ALIAS nexora_c_foundation)

target_include_directories(nexora_c_foundation
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

target_compile_features(nexora_c_foundation PUBLIC c_std_17)
target_link_libraries(nexora_c_foundation PUBLIC NEXORA::BuildOptions)

if(NEXORA_BUILD_TESTS)
    add_executable(nexora_c_foundation_tests
        tests/byte_buffer_tests.c
    )
    nexora_enable_test_assertions(nexora_c_foundation_tests)
    target_link_libraries(nexora_c_foundation_tests
        PRIVATE NEXORA::CFoundation NEXORA::BuildOptions
    )
    add_test(
        NAME NEXORA.C.Foundation.ByteBuffer
        COMMAND nexora_c_foundation_tests
    )

    add_executable(nexora_c_allocator_tests
        tests/allocator_tests.c
    )
    nexora_enable_test_assertions(nexora_c_allocator_tests)
    target_link_libraries(nexora_c_allocator_tests
        PRIVATE NEXORA::CFoundation NEXORA::BuildOptions
    )
    add_test(
        NAME NEXORA.C.Foundation.Allocator
        COMMAND nexora_c_allocator_tests
    )

    add_executable(nexora_c_string_tests
        tests/string_tests.c
    )
    nexora_enable_test_assertions(nexora_c_string_tests)
    target_link_libraries(nexora_c_string_tests
        PRIVATE NEXORA::CFoundation NEXORA::BuildOptions
    )
    add_test(
        NAME NEXORA.C.Foundation.String
        COMMAND nexora_c_string_tests
    )

    add_executable(nexora_c_utf8_tests
        tests/utf8_tests.c
    )
    nexora_enable_test_assertions(nexora_c_utf8_tests)
    target_link_libraries(nexora_c_utf8_tests
        PRIVATE NEXORA::CFoundation NEXORA::BuildOptions
    )
    add_test(
        NAME NEXORA.C.Foundation.Utf8
        COMMAND nexora_c_utf8_tests
    )

    add_executable(nexora_c_path_tests
        tests/path_tests.c
    )
    nexora_enable_test_assertions(nexora_c_path_tests)
    target_link_libraries(nexora_c_path_tests
        PRIVATE NEXORA::CFoundation NEXORA::BuildOptions
    )
    add_test(
        NAME NEXORA.C.Foundation.Path
        COMMAND nexora_c_path_tests
    )
endif()

message(STATUS "NEXORA C Foundation configuration loaded")
