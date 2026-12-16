add_library(nexora_task_scheduler INTERFACE)
add_library(NEXORA::TaskScheduler ALIAS nexora_task_scheduler)

target_include_directories(nexora_task_scheduler
    INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

target_compile_features(nexora_task_scheduler INTERFACE cxx_std_20)
target_link_libraries(
    nexora_task_scheduler
    INTERFACE
        NEXORA::BuildOptions
        NEXORA::Threading
)

if(NEXORA_BUILD_TESTS)
    add_executable(nexora_task_scheduler_tests tests/task_scheduler_tests.cpp)
    target_link_libraries(
        nexora_task_scheduler_tests
        PRIVATE
            NEXORA::TaskScheduler
            NEXORA::BuildOptions
    )
    nexora_enable_test_assertions(add_executable(nexora_task_scheduler_tests tests/task_scheduler_tests.cpp)
    target_link_libraries(
        nexora_task_scheduler_tests
        PRIVATE
            NEXORA::TaskScheduler
            NEXORA::BuildOptions
    ))
    add_test(
        NAME NEXORA.Threading.TaskScheduler
        COMMAND nexora_task_scheduler_tests
    )
endif()

message(STATUS "NEXORA Task Scheduler configuration loaded")
