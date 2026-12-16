add_library(nexora_events INTERFACE)
add_library(NEXORA::Events ALIAS nexora_events)

target_include_directories(nexora_events
    INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_compile_features(nexora_events INTERFACE cxx_std_20)
target_link_libraries(nexora_events INTERFACE NEXORA::BuildOptions)

if(NEXORA_BUILD_TESTS)
    add_executable(nexora_event_bus_tests tests/event_bus_tests.cpp)

        nexora_enable_test_assertions(nexora_event_bus_tests)
    target_link_libraries(nexora_event_bus_tests PRIVATE NEXORA::Events NEXORA::BuildOptions)
    add_test(NAME NEXORA.Events.EventBus COMMAND nexora_event_bus_tests)
endif()

message(STATUS "NEXORA Event System configuration loaded")
