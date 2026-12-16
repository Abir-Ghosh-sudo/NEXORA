add_library(nexora_c_foundation
    src/byte_buffer.c
)

add_library(NEXORA::CFoundation ALIAS nexora_c_foundation)

# The optional CPython extension links this static library into a shared module.
set_target_properties(nexora_c_foundation PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)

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
endif()

message(STATUS "NEXORA C Foundation configuration loaded")
