# ============================================================
# NEXORA Runtime Library
# ============================================================

add_library(nexora_runtime STATIC
    src/runtime.cpp
    src/c_api.cpp
)

add_library(NEXORA::Runtime ALIAS nexora_runtime)

target_compile_features(nexora_runtime
    PUBLIC cxx_std_20
)

target_include_directories(nexora_runtime
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

target_link_libraries(nexora_runtime
    PUBLIC
        NEXORA::BuildOptions
        NEXORA::CFoundation
        NEXORA::Logging
)

set_target_properties(nexora_runtime PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
    OUTPUT_NAME nexora_runtime
)

target_compile_definitions(nexora_runtime
    PRIVATE NEXORA_RUNTIME_BUILD
)

# ============================================================
# Runtime Tests
# ============================================================

if(NEXORA_BUILD_TESTS)

    function(add_nexora_runtime_test target source test_name)

        add_executable(${target}
            ${source}
        )
    nexora_enable_test_assertions(add_executable(${target}
            ${source}
        ))

        target_link_libraries(${target}
            PRIVATE
                NEXORA::Runtime
                NEXORA::BuildOptions
        )

        add_test(
            NAME ${test_name}
            COMMAND ${target}
        )

    endfunction()

    add_nexora_runtime_test(
        nexora_runtime_tests
        tests/runtime_tests.cpp
        NEXORA.Runtime.Lifecycle
    )

    find_package(Threads REQUIRED)
    add_executable(
        nexora_runtime_concurrency_tests
        tests/runtime_concurrency_tests.cpp
    )
    nexora_enable_test_assertions(add_executable(
        nexora_runtime_concurrency_tests
        tests/runtime_concurrency_tests.cpp
    ))
    target_link_libraries(
        nexora_runtime_concurrency_tests
        PRIVATE
            NEXORA::Runtime
            NEXORA::BuildOptions
            Threads::Threads
    )
    add_test(
        NAME NEXORA.Runtime.ConcurrentLifecycle
        COMMAND nexora_runtime_concurrency_tests
    )

    add_nexora_runtime_test(
        nexora_runtime_info_tests
        tests/runtime_info_tests.cpp
        NEXORA.Runtime.Information
    )

    add_nexora_runtime_test(
        nexora_error_tests
        tests/error_tests.cpp
        NEXORA.Runtime.Errors
    )

    add_nexora_runtime_test(
        nexora_result_tests
        tests/result_tests.cpp
        NEXORA.Runtime.Result
    )

    add_nexora_runtime_test(
        nexora_exception_tests
        tests/exception_tests.cpp
        NEXORA.Runtime.Exceptions
    )

    add_nexora_runtime_test(
        nexora_status_tests
        tests/status_tests.cpp
        NEXORA.Runtime.Status
    )

    add_nexora_runtime_test(
        nexora_config_validator_tests
        tests/config_validator_tests.cpp
        NEXORA.Runtime.ConfigValidator
    )

    add_nexora_runtime_test(
        nexora_config_manager_tests
        tests/config_manager_tests.cpp
        NEXORA.Runtime.ConfigManager
    )

    add_nexora_runtime_test(
        nexora_config_defaults_tests
        tests/config_defaults_tests.cpp
        NEXORA.Runtime.ConfigDefaults
    )

    add_executable(
        nexora_runtime_c_api_tests
        tests/runtime_c_api_tests.c
    )
    nexora_enable_test_assertions(add_executable(
        nexora_runtime_c_api_tests
        tests/runtime_c_api_tests.c
    ))

    target_link_libraries(
        nexora_runtime_c_api_tests
        PRIVATE
            NEXORA::Runtime
            NEXORA::BuildOptions
    )

    set_target_properties(
        nexora_runtime_c_api_tests
        PROPERTIES LINKER_LANGUAGE CXX
    )

    add_test(
        NAME NEXORA.Runtime.C17ABI
        COMMAND nexora_runtime_c_api_tests
    )

endif()

message(STATUS "NEXORA Runtime configuration loaded")
