#ifndef NEXORA_PLATFORM_SYSTEM_INFO_H
#define NEXORA_PLATFORM_SYSTEM_INFO_H
#include <stddef.h>
#include "nexora/foundation/status.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum nexora_operating_system {
    NEXORA_OS_UNKNOWN = 0, NEXORA_OS_WINDOWS = 1,
    NEXORA_OS_LINUX = 2, NEXORA_OS_MACOS = 3
} nexora_operating_system_t;
typedef struct nexora_system_info {
    nexora_operating_system_t operating_system;
    const char *operating_system_name;
    const char *architecture_name;
    size_t logical_processor_count;
} nexora_system_info_t;
nexora_status_t nexora_system_info_get(nexora_system_info_t *info);
#ifdef __cplusplus
}
#endif
#endif
