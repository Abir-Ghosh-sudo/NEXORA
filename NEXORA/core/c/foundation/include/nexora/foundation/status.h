#ifndef NEXORA_FOUNDATION_STATUS_H
#define NEXORA_FOUNDATION_STATUS_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum nexora_status {
    NEXORA_STATUS_OK = 0,
    NEXORA_STATUS_INVALID_ARGUMENT = 1,
    NEXORA_STATUS_OUT_OF_MEMORY = 2,
    NEXORA_STATUS_OVERFLOW = 3,
    NEXORA_STATUS_NOT_FOUND = 4,
    NEXORA_STATUS_BUFFER_TOO_SMALL = 5,
    NEXORA_STATUS_SYSTEM_ERROR = 6
} nexora_status_t;

#ifdef __cplusplus
}
#endif

#endif
