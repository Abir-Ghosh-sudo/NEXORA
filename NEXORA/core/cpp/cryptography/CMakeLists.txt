add_library(nexora_cryptography STATIC
    src/crypto_registry.cpp
)
add_library(NEXORA::Cryptography ALIAS nexora_cryptography)
target_include_directories(nexora_cryptography
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_compile_features(nexora_cryptography PUBLIC cxx_std_20)
target_link_libraries(nexora_cryptography
    PUBLIC
        NEXORA::BuildOptions
        NEXORA::Runtime
)
if(NEXORA_BUILD_TESTS)
    foreach(test_case IN ITEMS algorithm policy registry)
        add_executable(nexora_cryptography_${test_case}_tests
            tests/${test_case}_tests.cpp
        )
        target_link_libraries(nexora_cryptography_${test_case}_tests
            PRIVATE NEXORA::Cryptography NEXORA::BuildOptions
        )
        add_test(
            NAME NEXORA.Cryptography.${test_case}
            COMMAND nexora_cryptography_${test_case}_tests
        )
    endforeach()
endif()
message(STATUS "NEXORA Cryptography foundation configuration loaded")
