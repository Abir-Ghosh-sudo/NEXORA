#ifndef NEXORA_FOUNDATION_STRING_H
#define NEXORA_FOUNDATION_STRING_H

#include <stddef.h>
#include "nexora/foundation/allocator.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct nexora_string {
    char *data;
    size_t size;
    size_t capacity;
    const nexora_allocator_t *allocator;
} nexora_string_t;

/* Initialize an empty string. A NULL allocator selects the default allocator. */
nexora_status_t nexora_string_init(
    nexora_string_t *string, const nexora_allocator_t *allocator);

/* Release owned storage and reset the object. */
void nexora_string_dispose(nexora_string_t *string);

/* Ensure room for at least capacity characters plus the trailing NUL. */
nexora_status_t nexora_string_reserve(nexora_string_t *string, size_t capacity);

/* Append exactly length bytes; embedded NUL bytes are rejected. */
nexora_status_t nexora_string_append(
    nexora_string_t *string, const char *text, size_t length);

/* Append a NUL-terminated string. */
nexora_status_t nexora_string_append_cstr(
    nexora_string_t *string, const char *text);

/* Return a NUL-terminated view; an unallocated empty string returns "". */
const char *nexora_string_c_str(const nexora_string_t *string);

#ifdef __cplusplus
}
#endif

#endif
