option(NEXORA_ENABLE_OPENSSL_PROVIDER
    "Build the optional OpenSSL 3.5+ cryptography provider" OFF
)
add_library(nexora_cryptography STATIC
    src/crypto_registry.cpp
    src/key_lifecycle.cpp
)
add_library(NEXORA::Cryptography ALIAS nexora_cryptography)
target_include_directories(nexora_cryptography PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_compile_features(nexora_cryptography PUBLIC cxx_std_20)
target_link_libraries(nexora_cryptography PUBLIC NEXORA::BuildOptions NEXORA::Runtime)
if(NEXORA_ENABLE_OPENSSL_PROVIDER)
    find_package(OpenSSL 3.5.10 REQUIRED COMPONENTS Crypto SSL)
    target_sources(nexora_cryptography PRIVATE
        src/openssl_provider.cpp
        src/openssl_kem.cpp
        src/openssl_signature.cpp
        src/openssl_tls.cpp
        src/secure_bytes.cpp
    )
    target_link_libraries(nexora_cryptography PUBLIC OpenSSL::Crypto OpenSSL::SSL)
    target_compile_definitions(nexora_cryptography PUBLIC NEXORA_ENABLE_OPENSSL_PROVIDER=1)
endif()
if(NEXORA_BUILD_TESTS)
    find_package(Threads REQUIRED)
    function(nexora_enable_test_assertions target_name)
        # The test suite uses assert(); keep assertions active in Release CI too.
        if(MSVC)
            target_compile_options(${target_name} PRIVATE /UNDEBUG)
        else()
            target_compile_options(${target_name} PRIVATE -UNDEBUG)
        endif()
    endfunction()

    add_executable(nexora_cryptography_key_lifecycle_tests tests/key_lifecycle_tests.cpp)
    target_link_libraries(nexora_cryptography_key_lifecycle_tests
        PRIVATE NEXORA::Cryptography NEXORA::BuildOptions Threads::Threads)
    nexora_enable_test_assertions(nexora_cryptography_key_lifecycle_tests)
    add_test(NAME NEXORA.Cryptography.KeyLifecycle
        COMMAND nexora_cryptography_key_lifecycle_tests)
    foreach(test_case IN ITEMS algorithm policy registry)
        add_executable(nexora_cryptography_${test_case}_tests tests/${test_case}_tests.cpp)
        target_link_libraries(nexora_cryptography_${test_case}_tests
            PRIVATE NEXORA::Cryptography NEXORA::BuildOptions)
        nexora_enable_test_assertions(nexora_cryptography_${test_case}_tests)
        add_test(NAME NEXORA.Cryptography.${test_case}
            COMMAND nexora_cryptography_${test_case}_tests)
    endforeach()
    if(NEXORA_ENABLE_OPENSSL_PROVIDER)
        add_executable(nexora_cryptography_secure_bytes_tests tests/secure_bytes_tests.cpp)
        target_link_libraries(nexora_cryptography_secure_bytes_tests
            PRIVATE NEXORA::Cryptography NEXORA::BuildOptions)
        nexora_enable_test_assertions(nexora_cryptography_secure_bytes_tests)
        add_test(NAME NEXORA.Cryptography.SecureBytes
            COMMAND nexora_cryptography_secure_bytes_tests)

        add_executable(nexora_cryptography_openssl_tests tests/openssl_provider_tests.cpp)
        target_link_libraries(nexora_cryptography_openssl_tests
            PRIVATE NEXORA::Cryptography NEXORA::BuildOptions)
        nexora_enable_test_assertions(nexora_cryptography_openssl_tests)
        add_test(NAME NEXORA.Cryptography.OpenSSLProvider
            COMMAND nexora_cryptography_openssl_tests)
        add_executable(nexora_cryptography_kem_tests tests/openssl_kem_tests.cpp)
        target_link_libraries(nexora_cryptography_kem_tests
            PRIVATE NEXORA::Cryptography NEXORA::BuildOptions)
        nexora_enable_test_assertions(nexora_cryptography_kem_tests)
        add_test(NAME NEXORA.Cryptography.MLKEM768
            COMMAND nexora_cryptography_kem_tests)
        add_executable(nexora_cryptography_signature_tests tests/openssl_signature_tests.cpp)
        target_link_libraries(nexora_cryptography_signature_tests
            PRIVATE NEXORA::Cryptography NEXORA::BuildOptions)
        nexora_enable_test_assertions(nexora_cryptography_signature_tests)
        add_test(NAME NEXORA.Cryptography.MLDSA65
            COMMAND nexora_cryptography_signature_tests)
        add_executable(nexora_cryptography_tls_tests tests/openssl_tls_tests.cpp)
        target_link_libraries(nexora_cryptography_tls_tests
            PRIVATE NEXORA::Cryptography NEXORA::BuildOptions)
        nexora_enable_test_assertions(nexora_cryptography_tls_tests)
        add_test(NAME NEXORA.Cryptography.HybridTLS
            COMMAND nexora_cryptography_tls_tests)
        add_executable(nexora_cryptography_tls_handshake_tests tests/openssl_tls_handshake_tests.cpp)
        target_link_libraries(nexora_cryptography_tls_handshake_tests
            PRIVATE NEXORA::Cryptography NEXORA::BuildOptions)
        nexora_enable_test_assertions(nexora_cryptography_tls_handshake_tests)
        add_test(NAME NEXORA.Cryptography.HybridTLS.Handshake
            COMMAND nexora_cryptography_tls_handshake_tests)
        add_executable(nexora_cryptography_mlkem_kat_tests tests/openssl_mlkem_kat_tests.cpp)
        target_link_libraries(nexora_cryptography_mlkem_kat_tests
            PRIVATE NEXORA::Cryptography NEXORA::BuildOptions)
        nexora_enable_test_assertions(nexora_cryptography_mlkem_kat_tests)
        add_test(NAME NEXORA.Cryptography.MLKEM768.NISTSampleKAT
            COMMAND nexora_cryptography_mlkem_kat_tests)

        add_executable(nexora_cryptography_mldsa_kat_tests tests/openssl_mldsa_kat_tests.cpp)
        target_link_libraries(nexora_cryptography_mldsa_kat_tests
            PRIVATE NEXORA::Cryptography NEXORA::BuildOptions)
        nexora_enable_test_assertions(nexora_cryptography_mldsa_kat_tests)
        add_test(NAME NEXORA.Cryptography.MLDSA65.NISTSampleKAT
            COMMAND nexora_cryptography_mldsa_kat_tests)

        add_executable(nexora_cryptography_mlkem_keygen_kat_tests tests/openssl_mlkem_keygen_kat_tests.cpp)
        target_link_libraries(nexora_cryptography_mlkem_keygen_kat_tests
            PRIVATE NEXORA::Cryptography NEXORA::BuildOptions)
        nexora_enable_test_assertions(nexora_cryptography_mlkem_keygen_kat_tests)
        add_test(NAME NEXORA.Cryptography.MLKEM768.NISTKeyGenKAT
            COMMAND nexora_cryptography_mlkem_keygen_kat_tests)

        add_executable(nexora_cryptography_mlkem_encap_kat_tests tests/openssl_mlkem_encap_kat_tests.cpp)
        target_link_libraries(nexora_cryptography_mlkem_encap_kat_tests
            PRIVATE NEXORA::Cryptography NEXORA::BuildOptions)
        nexora_enable_test_assertions(nexora_cryptography_mlkem_encap_kat_tests)
        add_test(NAME NEXORA.Cryptography.MLKEM768.NISTEncapsulationKAT
            COMMAND nexora_cryptography_mlkem_encap_kat_tests)

        add_executable(nexora_cryptography_mldsa_keygen_kat_tests tests/openssl_mldsa_keygen_kat_tests.cpp)
        target_link_libraries(nexora_cryptography_mldsa_keygen_kat_tests
            PRIVATE NEXORA::Cryptography NEXORA::BuildOptions)
        nexora_enable_test_assertions(nexora_cryptography_mldsa_keygen_kat_tests)
        add_test(NAME NEXORA.Cryptography.MLDSA65.NISTKeyGenKAT
            COMMAND nexora_cryptography_mldsa_keygen_kat_tests)
    endif()
    get_property(nexora_crypto_tests DIRECTORY PROPERTY TESTS)
    if(nexora_crypto_tests)
        set_tests_properties(${nexora_crypto_tests}
            PROPERTIES
                LABELS "security;cryptography"
                TIMEOUT 300
        )
    endif()
endif()
message(STATUS "NEXORA Cryptography foundation configuration loaded")
