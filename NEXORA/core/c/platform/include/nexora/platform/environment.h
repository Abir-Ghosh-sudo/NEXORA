#ifndef NEXORA_PLATFORM_ENVIRONMENT_H
#define NEXORA_PLATFORM_ENVIRONMENT_H
#include <stddef.h>
#include "nexora/foundation/status.h"
#ifdef __cplusplus
extern "C" {
#endif
/* required_size includes the null terminator. Zero capacity queries the size. */
/* Set or replace a process environment variable. Values are copied by the OS/runtime. */
nexora_status_t nexora_environment_set(const char *name, const char *value);

/* Remove a process environment variable; missing names are treated as success. */
nexora_status_t nexora_environment_unset(const char *name);

nexora_status_t nexora_environment_get(const char *name, char *output,
    size_t output_capacity, size_t *required_size);
#ifdef __cplusplus
}
#endif
#endif
