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
foreach(module_name IN ITEMS __init__ paths configuration events threading)
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/src/nexora/${module_name}.py"
        "${NEXORA_PYTHON_PACKAGE_DIR}/${module_name}.py"
        COPYONLY
    )
endforeach()

Python3_add_library(
    nexora_python_native
    MODULE
    WITH_SOABI
    src/nexora_native.c
)

set_target_properties(nexora_python_native PROPERTIES
    PREFIX ""
    OUTPUT_NAME "_native"
    # A generator expression prevents Visual Studio and other multi-config
    # generators from appending a configuration subdirectory (for example,
    # Release/) that is not included in the test PYTHONPATH.
    LIBRARY_OUTPUT_DIRECTORY "$<1:${NEXORA_PYTHON_PACKAGE_DIR}>"
    RUNTIME_OUTPUT_DIRECTORY "$<1:${NEXORA_PYTHON_PACKAGE_DIR}>"
)

target_compile_features(nexora_python_native PRIVATE c_std_17)
target_link_libraries(nexora_python_native PRIVATE NEXORA::CFoundation NEXORA::CFilesystem NEXORA::Runtime)

if(NEXORA_BUILD_TESTS)
    foreach(test_name IN ITEMS native paths configuration events threading runtime import_without_native)
        add_test(
            NAME NEXORA.Python.${test_name}
            COMMAND
                "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_${test_name}.py"
        )
        set_tests_properties(NEXORA.Python.${test_name} PROPERTIES
            ENVIRONMENT "PYTHONPATH=${CMAKE_CURRENT_BINARY_DIR}/python"
        )
    endforeach()
endif()

message(STATUS "NEXORA CPython native bindings configured")
