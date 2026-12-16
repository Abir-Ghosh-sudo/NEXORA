add_library(nexora_memory INTERFACE)
add_library(NEXORA::Memory ALIAS nexora_memory)
target_include_directories(nexora_memory INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_compile_features(nexora_memory INTERFACE cxx_std_20)
target_link_libraries(nexora_memory INTERFACE NEXORA::BuildOptions)
if(NEXORA_BUILD_TESTS)
    find_package(Threads REQUIRED)
    add_executable(nexora_memory_tests tests/memory_tests.cpp)

        nexora_enable_test_assertions(nexora_memory_tests)
    target_link_libraries(nexora_memory_tests PRIVATE NEXORA::Memory NEXORA::BuildOptions Threads::Threads)
    add_test(NAME NEXORA.Memory.MemoryManagement COMMAND nexora_memory_tests)
endif()
message(STATUS "NEXORA Memory Management configuration loaded")
