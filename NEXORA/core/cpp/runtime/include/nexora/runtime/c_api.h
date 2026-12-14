#ifndef NEXORA_RUNTIME_C_API_H
#define NEXORA_RUNTIME_C_API_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum nexora_runtime_status {
    NEXORA_RUNTIME_STATUS_OK = 0,
    NEXORA_RUNTIME_STATUS_ALREADY_INITIALIZED = 1,
    NEXORA_RUNTIME_STATUS_INVALID_STATE = 2,
    NEXORA_RUNTIME_STATUS_INITIALIZATION_FAILED = 3,
    NEXORA_RUNTIME_STATUS_ALREADY_STOPPED = 4
} nexora_runtime_status_t;

/* C17 callers use this stable ABI to control the C++20 runtime. */
nexora_runtime_status_t nexora_runtime_initialize(void);
nexora_runtime_status_t nexora_runtime_shutdown(void);
int32_t nexora_runtime_is_initialized(void);
int32_t nexora_runtime_has_failed(void);

#ifdef __cplusplus
}
#endif

#endif
