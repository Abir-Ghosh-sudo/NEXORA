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
    NEXORA_WARNINGS_AS_ERRORS
    "Treat compiler warnings as errors"
    OFF
)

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
            /permissive-
            /Zc:preprocessor
            /Zc:__cplusplus
            /utf-8
    )

    if(NEXORA_WARNINGS_AS_ERRORS)
        target_compile_options(
            nexora_build_options
            INTERFACE
                /WX
        )
    endif()

elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(
        nexora_build_options
        INTERFACE
            $<$<COMPILE_LANGUAGE:C,CXX>:-Wall>
            $<$<COMPILE_LANGUAGE:C,CXX>:-Wextra>
            $<$<COMPILE_LANGUAGE:C,CXX>:-Wpedantic>
            $<$<COMPILE_LANGUAGE:C,CXX>:-Wconversion>
            $<$<COMPILE_LANGUAGE:C,CXX>:-Wsign-conversion>
            $<$<COMPILE_LANGUAGE:C,CXX>:-Wshadow>
            $<$<COMPILE_LANGUAGE:C,CXX>:-Wformat=2>
    )

    if(NEXORA_WARNINGS_AS_ERRORS)
        target_compile_options(
            nexora_build_options
            INTERFACE
                -Werror
        )
    endif()
endif()

# ============================================================
# Sanitizers
# ============================================================

if(NEXORA_ENABLE_SANITIZERS)
    # The current sanitizer configuration is intentionally limited to
    # GCC/Clang toolchains using the GNU-style driver interface.
    if(MSVC OR
       NOT CMAKE_C_COMPILER_ID MATCHES "GNU|Clang" OR
       NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        message(FATAL_ERROR
            "NEXORA_ENABLE_SANITIZERS requires GCC or Clang for both C and C++."
        )
    endif()

    include(CheckCCompilerFlag)
    include(CheckCXXCompilerFlag)
    include(CheckLinkerFlag)

    check_c_compiler_flag("-fsanitize=address,undefined"
        NEXORA_C_HAS_ADDRESS_UNDEFINED_SANITIZERS)
    check_cxx_compiler_flag("-fsanitize=address,undefined"
        NEXORA_CXX_HAS_ADDRESS_UNDEFINED_SANITIZERS)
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
        -fsanitize=address,undefined
        -fno-omit-frame-pointer
    )
    target_link_options(nexora_build_options INTERFACE
        -fsanitize=address,undefined
    )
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
        if(MSVC)
            target_compile_options(${target_name} PRIVATE /UNDEBUG)
        else()
            if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
                target_compile_options(${target_name} PRIVATE
                    "$<$<COMPILE_LANGUAGE:C>:-UNDEBUG>"
                )
            endif()
            if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
                target_compile_options(${target_name} PRIVATE
                    "$<$<COMPILE_LANGUAGE:CXX>:-UNDEBUG>"
                )
            endif()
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
message(STATUS "Compiler      : ${CMAKE_CXX_COMPILER_ID}")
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
add_subdirectory(core/cpp/runtime)
add_subdirectory(core/cpp/diagnostics)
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
# Future Components
# ============================================================

# Future integration:
# - Python AI Services
# - TypeScript Desktop Platform
# - Mojo Compute Engine
