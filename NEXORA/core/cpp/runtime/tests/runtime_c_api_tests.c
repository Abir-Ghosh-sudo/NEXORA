#include <nexora/runtime/c_api.h>

#include <stdio.h>

static int failures = 0;

static void expect(int condition, const char* message) {
    if (condition) {
        (void)printf("[PASS] %s\n", message);
    } else {
        (void)printf("[FAIL] %s\n", message);
        ++failures;
    }
}

int main(void) {
    expect(nexora_runtime_is_initialized() == 0,
           "C API reports the runtime initially stopped");
    expect(nexora_runtime_has_failed() == 0,
           "C API reports no initialization failure initially");

    expect(nexora_runtime_initialize() == NEXORA_STATUS_OK,
           "C17 can initialize the C++20 runtime");

    expect(nexora_runtime_is_initialized() == 1,
           "C API observes the initialized C++20 runtime");

    expect(nexora_runtime_initialize() == NEXORA_STATUS_ALREADY_INITIALIZED,
           "C API reports repeated initialization");

    expect(nexora_runtime_shutdown() == NEXORA_STATUS_OK,
           "C17 can shut down the C++20 runtime");

    expect(nexora_runtime_is_initialized() == 0,
           "C API observes runtime shutdown");

    expect(nexora_runtime_shutdown() == NEXORA_STATUS_ALREADY_STOPPED,
           "C API reports repeated shutdown");

    return failures == 0 ? 0 : 1;
}
