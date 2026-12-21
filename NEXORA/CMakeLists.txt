cmake_minimum_required(VERSION 3.25)

project(
    NEXORA
    VERSION 0.1.0
    DESCRIPTION "NEXORA Universal Developer Platform"
    LANGUAGES C CXX
)

# ============================================================
# Project Standards
# ============================================================

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Static core libraries are also linked into the optional CPython shared module.
# Build position-independent objects so sanitizer builds can link them safely.
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ============================================================
# Build Options
# ============================================================

option(
    NEXORA_BUILD_TESTS
    "Build NEXORA tests"
    ON
)

option(
    NEXORA_ENABLE_SANITIZERS
    "Enable AddressSanitizer and UndefinedBehaviorSanitizer"
    OFF
)

option(
    NEXORA_ENABLE_THREAD_SANITIZER
    "Enable ThreadSanitizer"
    OFF
)

if(NEXORA_ENABLE_SANITIZERS AND NEXORA_ENABLE_THREAD_SANITIZER)
    message(FATAL_ERROR
        "Address/UndefinedBehavior sanitizers and ThreadSanitizer cannot be enabled together.")
endif()

option(
    NEXORA_WARNINGS_AS_ERRORS
    "Treat compiler warnings as errors"
    OFF
)

set(
    NEXORA_TEST_TIMEOUT
    "120"
    CACHE STRING "Default timeout in seconds for NEXORA tests"
)
if(NOT NEXORA_TEST_TIMEOUT MATCHES "^[1-9][0-9]*$")
    message(FATAL_ERROR "NEXORA_TEST_TIMEOUT must be a positive integer.")
endif()

# ============================================================
# Build Configuration
# ============================================================

if(CMAKE_CONFIGURATION_TYPES)
    message(STATUS "Multi-configuration generator detected")
else()
    if(NOT CMAKE_BUILD_TYPE)
        set(
            CMAKE_BUILD_TYPE Debug
            CACHE STRING "Build type" FORCE
        )
    endif()

    set_property(
        CACHE CMAKE_BUILD_TYPE
        PROPERTY STRINGS
            Debug
            Release
            RelWithDebInfo
            MinSizeRel
    )

    if(NOT CMAKE_BUILD_TYPE MATCHES "^(Debug|Release|RelWithDebInfo|MinSizeRel)$")
        message(FATAL_ERROR
            "Unsupported CMAKE_BUILD_TYPE='${CMAKE_BUILD_TYPE}'. "
            "Choose Debug, Release, RelWithDebInfo, or MinSizeRel."
        )
    endif()
endif()

# ============================================================
# Shared Build Options
# ============================================================

add_library(nexora_build_options INTERFACE)

add_library(
    NEXORA::BuildOptions
    ALIAS nexora_build_options
)

target_compile_features(
    nexora_build_options
    INTERFACE
        c_std_17
        cxx_std_20
)

# ============================================================
# Compiler Configuration
# ============================================================

if(MSVC)
    target_compile_options(
        nexora_build_options
        INTERFACE
            /W4
            /utf-8
            "$<$<COMPILE_LANGUAGE:CXX>:/permissive->"
            "$<$<COMPILE_LANGUAGE:CXX>:/Zc:preprocessor>"
            "$<$<COMPILE_LANGUAGE:CXX>:/Zc:__cplusplus>"
    )

    if(NEXORA_WARNINGS_AS_ERRORS)
        target_compile_options(
            nexora_build_options
            INTERFACE
                /WX
        )
    endif()

elseif(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang|AppleClang|IntelLLVM" AND
       CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang|IntelLLVM")
    include(CheckCCompilerFlag)
    include(CheckCXXCompilerFlag)
    include(CMakePushCheckState)

    cmake_push_check_state(RESET)
    set(CMAKE_REQUIRED_FLAGS "-Werror")

    function(nexora_add_checked_warning_flag flag)
        string(MAKE_C_IDENTIFIER "${flag}" flag_id)
        check_c_compiler_flag("${flag}" "NEXORA_C_SUPPORTS_${flag_id}")
        if(NEXORA_C_SUPPORTS_${flag_id})
            target_compile_options(nexora_build_options INTERFACE
                "$<$<COMPILE_LANGUAGE:C>:${flag}>")
        endif()
        check_cxx_compiler_flag("${flag}" "NEXORA_CXX_SUPPORTS_${flag_id}")
        if(NEXORA_CXX_SUPPORTS_${flag_id})
            target_compile_options(nexora_build_options INTERFACE
                "$<$<COMPILE_LANGUAGE:CXX>:${flag}>")
        endif()
    endfunction()

    foreach(warning_flag IN ITEMS
        -Wall -Wextra -Wpedantic -Wconversion
        -Wsign-conversion -Wshadow -Wformat=2
    )
        nexora_add_checked_warning_flag("${warning_flag}")
    endforeach()
    cmake_pop_check_state()

    if(NEXORA_WARNINGS_AS_ERRORS)
        target_compile_options(nexora_build_options INTERFACE -Werror)
    endif()
endif()

# ============================================================
# Sanitizers
# ============================================================

if(NEXORA_ENABLE_SANITIZERS)
    if(MSVC OR
       NOT CMAKE_C_COMPILER_ID MATCHES "GNU|Clang|AppleClang" OR
       NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
        message(FATAL_ERROR
            "NEXORA_ENABLE_SANITIZERS requires GCC, Clang, or AppleClang for both C and C++."
        )
    endif()

    include(CheckCCompilerFlag)
    include(CheckCXXCompilerFlag)
    include(CheckLinkerFlag)
    include(CMakePushCheckState)

    cmake_push_check_state(RESET)
    set(CMAKE_REQUIRED_LINK_OPTIONS "-fsanitize=address,undefined")
    check_c_compiler_flag("-fsanitize=address,undefined"
        NEXORA_C_HAS_ADDRESS_UNDEFINED_SANITIZERS)
    check_cxx_compiler_flag("-fsanitize=address,undefined"
        NEXORA_CXX_HAS_ADDRESS_UNDEFINED_SANITIZERS)
    cmake_pop_check_state()

    check_c_compiler_flag("-fno-omit-frame-pointer"
        NEXORA_C_HAS_FRAME_POINTER_FLAG)
    check_cxx_compiler_flag("-fno-omit-frame-pointer"
        NEXORA_CXX_HAS_FRAME_POINTER_FLAG)
    check_linker_flag(C "-fsanitize=address,undefined"
        NEXORA_C_LINKER_HAS_ADDRESS_UNDEFINED_SANITIZERS)
    check_linker_flag(CXX "-fsanitize=address,undefined"
        NEXORA_CXX_LINKER_HAS_ADDRESS_UNDEFINED_SANITIZERS)

    if(NOT NEXORA_C_HAS_ADDRESS_UNDEFINED_SANITIZERS OR
       NOT NEXORA_CXX_HAS_ADDRESS_UNDEFINED_SANITIZERS OR
       NOT NEXORA_C_HAS_FRAME_POINTER_FLAG OR
       NOT NEXORA_CXX_HAS_FRAME_POINTER_FLAG OR
       NOT NEXORA_C_LINKER_HAS_ADDRESS_UNDEFINED_SANITIZERS OR
       NOT NEXORA_CXX_LINKER_HAS_ADDRESS_UNDEFINED_SANITIZERS)
        message(FATAL_ERROR
            "The selected C/C++ compiler or linker does not support "
            "the required AddressSanitizer/UndefinedBehaviorSanitizer flags."
        )
    endif()

    target_compile_options(nexora_build_options INTERFACE
        -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(nexora_build_options INTERFACE
        -fsanitize=address,undefined)
endif()

if(NEXORA_ENABLE_THREAD_SANITIZER)
    if(MSVC OR
       NOT CMAKE_C_COMPILER_ID MATCHES "GNU|Clang|AppleClang" OR
       NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
        message(FATAL_ERROR
            "ThreadSanitizer currently requires GCC or Clang for both C and C++.")
    endif()
    target_compile_options(nexora_build_options INTERFACE
        -fsanitize=thread -fno-omit-frame-pointer)
    target_link_options(nexora_build_options INTERFACE -fsanitize=thread)
endif()

# ============================================================
# Testing Configuration
# ============================================================

if(NEXORA_BUILD_TESTS)
    include(CTest)
    enable_testing()

    # Keep assert()-based checks enabled only in test executables.
    # This avoids leaking /UNDEBUG or -UNDEBUG into production targets.
    function(nexora_enable_test_assertions target_name)
        if(CMAKE_C_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
            target_compile_options(${target_name} PRIVATE
                "$<$<COMPILE_LANGUAGE:C>:/UNDEBUG>")
        elseif(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang|AppleClang|IntelLLVM")
            target_compile_options(${target_name} PRIVATE
                "$<$<COMPILE_LANGUAGE:C>:-UNDEBUG>")
        else()
            message(FATAL_ERROR
                "Cannot guarantee enabled assert() checks for C compiler '${CMAKE_C_COMPILER_ID}'.")
        endif()

        if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
            target_compile_options(${target_name} PRIVATE
                "$<$<COMPILE_LANGUAGE:CXX>:/UNDEBUG>")
        elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang|IntelLLVM")
            target_compile_options(${target_name} PRIVATE
                "$<$<COMPILE_LANGUAGE:CXX>:-UNDEBUG>")
        else()
            message(FATAL_ERROR
                "Cannot guarantee enabled assert() checks for C++ compiler '${CMAKE_CXX_COMPILER_ID}'.")
        endif()
    endfunction()

    message(STATUS "NEXORA testing enabled (assertions enabled per test target)")
else()
    message(STATUS "NEXORA testing disabled")
endif()

# ============================================================
# Project Information
# ============================================================

message(STATUS "======================================")
message(STATUS "          NEXORA BUILD SYSTEM         ")
message(STATUS "======================================")

message(STATUS "Version       : ${PROJECT_VERSION}")
message(STATUS "C Standard    : C${CMAKE_C_STANDARD}")
message(STATUS "C++ Standard  : C++${CMAKE_CXX_STANDARD}")
message(STATUS "Build Type    : ${CMAKE_BUILD_TYPE}")
message(STATUS "Generator     : ${CMAKE_GENERATOR}")
message(STATUS "C Compiler    : ${CMAKE_C_COMPILER_ID} ${CMAKE_C_COMPILER_VERSION}")
message(STATUS "C++ Compiler  : ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "Tests         : ${NEXORA_BUILD_TESTS}")
message(STATUS "Sanitizers    : ${NEXORA_ENABLE_SANITIZERS}")

message(STATUS "======================================")

# ============================================================
# Core Components
# ============================================================

# C17 core targets must exist before C++20 Runtime consumes them.
add_subdirectory(core/c)

# Runtime exposes Logger in its public C++ API.
add_subdirectory(core/cpp/logging)
add_subdirectory(core/cpp/diagnostics)
add_subdirectory(core/cpp/runtime)
add_subdirectory(core/cpp/configuration)
add_subdirectory(core/cpp/events)
add_subdirectory(core/cpp/threading)
add_subdirectory(core/cpp/task_scheduler)
add_subdirectory(core/cpp/memory)
add_subdirectory(core/cpp/ipc)
add_subdirectory(core/cpp/platform)
add_subdirectory(core/cpp/filesystem)
add_subdirectory(core/cpp/cryptography)

# ============================================================
# Optional Python Native Bindings
# ============================================================

option(
    NEXORA_BUILD_PYTHON
    "Build the optional CPython native bindings"
    ON
)

if(NEXORA_BUILD_PYTHON)
    find_package(
        Python3 3.12
        COMPONENTS Interpreter Development.Module
        QUIET
    )

    if(Python3_Interpreter_FOUND AND Python3_Development.Module_FOUND)
        add_subdirectory(core/python)
    else()
        message(STATUS
            "CPython 3.12+ development files not found; skipping Python bindings"
        )
    endif()
endif()

# ============================================================
# Build Options Propagation Audit
# ============================================================

function(nexora_verify_build_options_dependency target_name)
    get_target_property(target_links ${target_name} INTERFACE_LINK_LIBRARIES)
    if(NOT target_links OR NOT "NEXORA::BuildOptions" IN_LIST target_links)
        message(FATAL_ERROR
            "Core target '${target_name}' must publicly propagate NEXORA::BuildOptions.")
    endif()
endfunction()

set(NEXORA_CORE_PUBLIC_TARGETS
    nexora_c_foundation nexora_c_platform nexora_c_filesystem
    nexora_logging nexora_runtime nexora_diagnostics nexora_configuration
    nexora_events nexora_threading nexora_task_scheduler nexora_memory
    nexora_ipc nexora_platform nexora_filesystem nexora_cryptography
)

foreach(core_target IN LISTS NEXORA_CORE_PUBLIC_TARGETS)
    if(NOT TARGET ${core_target})
        message(FATAL_ERROR "Expected NEXORA core target was not created: ${core_target}")
    endif()
    nexora_verify_build_options_dependency(${core_target})
endforeach()

if(NEXORA_BUILD_TESTS)
    get_property(NEXORA_REGISTERED_TESTS DIRECTORY PROPERTY TESTS)
    foreach(test_name IN LISTS NEXORA_REGISTERED_TESTS)
        get_property(test_timeout TEST ${test_name} PROPERTY TIMEOUT)
        if(NOT test_timeout)
            set_tests_properties(${test_name} PROPERTIES TIMEOUT ${NEXORA_TEST_TIMEOUT})
        endif()
    endforeach()
endif()

# ============================================================
# Future Components
# ============================================================

# Future integration:
# - Python AI Services
# - TypeScript Desktop Platform
# - Mojo Compute Engine
