add_library(nexora_c_platform
    src/environment.c
    src/system_info.c
)
add_library(NEXORA::CPlatform ALIAS nexora_c_platform)
target_include_directories(nexora_c_platform PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_compile_features(nexora_c_platform PUBLIC c_std_17)
target_link_libraries(nexora_c_platform PUBLIC NEXORA::BuildOptions NEXORA::CFoundation)
if(NEXORA_BUILD_TESTS)
    add_executable(nexora_c_platform_tests tests/platform_tests.c)
    nexora_enable_test_assertions(nexora_c_platform_tests)
    target_link_libraries(nexora_c_platform_tests PRIVATE NEXORA::CPlatform NEXORA::BuildOptions)
    add_test(NAME NEXORA.C.Platform.SystemInfo COMMAND nexora_c_platform_tests)
endif()
message(STATUS "NEXORA C Platform configuration loaded")
