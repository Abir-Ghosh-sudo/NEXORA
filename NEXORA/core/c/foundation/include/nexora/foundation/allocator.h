#ifndef NEXORA_FOUNDATION_ALLOCATOR_H
#define NEXORA_FOUNDATION_ALLOCATOR_H

#include <stddef.h>
#include "nexora/foundation/status.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void *(*nexora_allocate_fn)(void *user_data, size_t size);
typedef void *(*nexora_reallocate_fn)(void *user_data, void *memory, size_t size);
typedef void (*nexora_deallocate_fn)(void *user_data, void *memory);

typedef struct nexora_allocator {
    nexora_allocate_fn allocate;
    nexora_reallocate_fn reallocate;
    nexora_deallocate_fn deallocate;
    void *user_data;
} nexora_allocator_t;

/* Returns the process-wide C runtime allocator; the returned object is immutable. */
const nexora_allocator_t *nexora_allocator_default(void);

/* Validate that all required callbacks are present. */
nexora_status_t nexora_allocator_validate(const nexora_allocator_t *allocator);

/* Allocate through allocator, or the default allocator when allocator is NULL. */
void *nexora_allocator_allocate(const nexora_allocator_t *allocator, size_t size);

/* Reallocate; on failure the original allocation remains owned by the caller. */
void *nexora_allocator_reallocate(
    const nexora_allocator_t *allocator, void *memory, size_t size);

/* Deallocate; NULL memory is always a no-op. */
void nexora_allocator_deallocate(const nexora_allocator_t *allocator, void *memory);

#ifdef __cplusplus
}
#endif

#endif
