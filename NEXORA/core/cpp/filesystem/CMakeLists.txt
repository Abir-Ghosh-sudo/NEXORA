add_library(nexora_filesystem STATIC
    src/filesystem.cpp
    src/sandbox_root.cpp
)

add_library(NEXORA::Filesystem ALIAS nexora_filesystem)

target_include_directories(nexora_filesystem
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

target_compile_features(nexora_filesystem PUBLIC cxx_std_20)

target_link_libraries(nexora_filesystem
    PUBLIC
        NEXORA::BuildOptions
        NEXORA::Runtime
        NEXORA::CFilesystem
)

if(NEXORA_BUILD_TESTS)
    add_executable(nexora_filesystem_tests
        tests/filesystem_tests.cpp
    )
    nexora_enable_test_assertions(add_executable(nexora_filesystem_tests
        tests/filesystem_tests.cpp
    ))

    target_link_libraries(nexora_filesystem_tests
        PRIVATE
            NEXORA::Filesystem
            NEXORA::BuildOptions
    )

    add_test(
        NAME NEXORA.Filesystem.CppBridge
        COMMAND nexora_filesystem_tests
    )

    add_executable(nexora_sandbox_root_tests
        tests/sandbox_root_tests.cpp
    )
    nexora_enable_test_assertions(add_executable(nexora_sandbox_root_tests
        tests/sandbox_root_tests.cpp
    ))

    target_link_libraries(nexora_sandbox_root_tests
        PRIVATE
            NEXORA::Filesystem
            NEXORA::BuildOptions
    )

    add_test(
        NAME NEXORA.Filesystem.SandboxPathPolicy
        COMMAND nexora_sandbox_root_tests
    )
endif()

message(STATUS "NEXORA C++ Filesystem bridge configuration loaded")
