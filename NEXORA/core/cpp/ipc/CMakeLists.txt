add_library(nexora_ipc
    src/frame_codec.cpp
)
add_library(NEXORA::IPC ALIAS nexora_ipc)
target_include_directories(nexora_ipc
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_compile_features(nexora_ipc PUBLIC cxx_std_20)
target_link_libraries(nexora_ipc PUBLIC NEXORA::BuildOptions)

if(NEXORA_BUILD_TESTS)
    add_executable(nexora_ipc_tests tests/ipc_tests.cpp)

        nexora_enable_test_assertions(nexora_ipc_tests)
    target_link_libraries(nexora_ipc_tests PRIVATE NEXORA::IPC NEXORA::BuildOptions)
    add_test(NAME NEXORA.IPC.FrameCodec COMMAND nexora_ipc_tests)
endif()
message(STATUS "NEXORA IPC configuration loaded")
