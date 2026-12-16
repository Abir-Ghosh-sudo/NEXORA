find_package(Threads REQUIRED)

add_library(nexora_threading INTERFACE)
add_library(NEXORA::Threading ALIAS nexora_threading)

target_include_directories(nexora_threading
    INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

target_compile_features(nexora_threading INTERFACE cxx_std_20)
target_link_libraries(nexora_threading INTERFACE NEXORA::BuildOptions Threads::Threads)

if(NEXORA_BUILD_TESTS)
    add_executable(nexora_thread_tests tests/thread_tests.cpp)

        nexora_enable_test_assertions(nexora_thread_tests)
    target_link_libraries(nexora_thread_tests PRIVATE NEXORA::Threading NEXORA::BuildOptions)
    add_test(NAME NEXORA.Threading.Thread COMMAND nexora_thread_tests)
endif()

message(STATUS "NEXORA Threading System configuration loaded")
