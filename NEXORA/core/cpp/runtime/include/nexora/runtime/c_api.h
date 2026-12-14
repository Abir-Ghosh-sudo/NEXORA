#ifndef NEXORA_RUNTIME_C_API_H
#define NEXORA_RUNTIME_C_API_H

#include <nexora/foundation/status.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* C17 callers use the shared Foundation status ABI to control Runtime. */
nexora_status_t nexora_runtime_initialize(void);
nexora_status_t nexora_runtime_shutdown(void);
int32_t nexora_runtime_is_initialized(void);
int32_t nexora_runtime_has_failed(void);

#ifdef __cplusplus
}
#endif

#endif
