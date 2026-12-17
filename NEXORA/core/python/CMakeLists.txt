# ============================================================
# NEXORA CPython Native Bindings
# ============================================================

if(NOT Python3_Interpreter_FOUND OR NOT Python3_Development.Module_FOUND)
    message(FATAL_ERROR
        "NEXORA Python bindings require the CPython interpreter and Development.Module."
    )
endif()

set(NEXORA_PYTHON_PACKAGE_DIR
    "${CMAKE_CURRENT_BINARY_DIR}/python/nexora"
)

file(MAKE_DIRECTORY "${NEXORA_PYTHON_PACKAGE_DIR}")
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/src/nexora/__init__.py"
    "${NEXORA_PYTHON_PACKAGE_DIR}/__init__.py"
    COPYONLY
)
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/src/nexora/paths.py"
    "${NEXORA_PYTHON_PACKAGE_DIR}/paths.py"
    COPYONLY
)
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/src/nexora/configuration.py"
    "${NEXORA_PYTHON_PACKAGE_DIR}/configuration.py"
    COPYONLY
)

Python3_add_library(
    nexora_python_native
    MODULE
    WITH_SOABI
    src/nexora_native.c
)

set_target_properties(nexora_python_native PROPERTIES
    PREFIX ""
    OUTPUT_NAME "_native"
    LIBRARY_OUTPUT_DIRECTORY "${NEXORA_PYTHON_PACKAGE_DIR}"
    RUNTIME_OUTPUT_DIRECTORY "${NEXORA_PYTHON_PACKAGE_DIR}"
)

target_compile_features(nexora_python_native PRIVATE c_std_17)
target_link_libraries(nexora_python_native PRIVATE NEXORA::CFoundation NEXORA::CFilesystem NEXORA::Runtime)

if(NEXORA_BUILD_TESTS)
    add_test(
        NAME NEXORA.Python.ByteBuffer
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_native.py"
    )

    set_tests_properties(NEXORA.Python.ByteBuffer PROPERTIES
        ENVIRONMENT "PYTHONPATH=${CMAKE_CURRENT_BINARY_DIR}/python"
    )

    add_test(
        NAME NEXORA.Python.Paths
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_paths.py"
    )

    set_tests_properties(NEXORA.Python.Paths PROPERTIES
        ENVIRONMENT "PYTHONPATH=${CMAKE_CURRENT_BINARY_DIR}/python"
    )

    add_test(
        NAME NEXORA.Python.Configuration
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_configuration.py"
    )

    set_tests_properties(NEXORA.Python.Configuration PROPERTIES
        ENVIRONMENT "PYTHONPATH=${CMAKE_CURRENT_BINARY_DIR}/python"
    )

    add_test(
        NAME NEXORA.Python.Runtime
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_runtime.py"
    )

    set_tests_properties(NEXORA.Python.Runtime PROPERTIES
        ENVIRONMENT "PYTHONPATH=${CMAKE_CURRENT_BINARY_DIR}/python"
    )
endif()

message(STATUS "NEXORA CPython native bindings configured")
