add_library(nexora_platform STATIC
    src/platform.cpp
)

add_library(NEXORA::Platform ALIAS nexora_platform)

target_include_directories(nexora_platform
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

target_compile_features(nexora_platform PUBLIC cxx_std_20)

target_link_libraries(nexora_platform
    PUBLIC
        NEXORA::BuildOptions
        NEXORA::Runtime
        NEXORA::CPlatform
)

if(NEXORA_BUILD_TESTS)
    add_executable(nexora_platform_tests
        tests/platform_tests.cpp
    )
    nexora_enable_test_assertions(add_executable(nexora_platform_tests
        tests/platform_tests.cpp
    ))

    target_link_libraries(nexora_platform_tests
        PRIVATE
            NEXORA::Platform
            NEXORA::BuildOptions
    )

    add_test(
        NAME NEXORA.Platform.CppBridge
        COMMAND nexora_platform_tests
    )
endif()

message(STATUS "NEXORA C++ Platform bridge configuration loaded")
