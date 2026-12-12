#ifndef NEXORA_FOUNDATION_BYTE_BUFFER_H
#define NEXORA_FOUNDATION_BYTE_BUFFER_H

#include <stddef.h>
#include <stdint.h>

#include "nexora/foundation/status.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * A caller-owned, dynamically sized byte buffer.
 *
 * Initialize with nexora_byte_buffer_init before first use and release with
 * nexora_byte_buffer_dispose. Do not copy this struct by value while it owns
 * memory; use the API to manage its lifetime. Append supports a source range
 * wholly contained in the initialized bytes of this buffer, including when
 * growth reallocates the allocation. Other overlapping source ranges are
 * invalid; external source memory must remain valid for the duration of call.
 */
typedef struct nexora_byte_buffer {
    uint8_t *data;
    size_t size;
    size_t capacity;
} nexora_byte_buffer_t;

void nexora_byte_buffer_init(nexora_byte_buffer_t *buffer);
void nexora_byte_buffer_dispose(nexora_byte_buffer_t *buffer);
void nexora_byte_buffer_clear(nexora_byte_buffer_t *buffer);

/* Set logical size; newly exposed bytes are initialized to zero. */
nexora_status_t nexora_byte_buffer_resize(nexora_byte_buffer_t *buffer, size_t new_size);

/* Reduce capacity to size without changing initialized contents. */
nexora_status_t nexora_byte_buffer_shrink_to_fit(nexora_byte_buffer_t *buffer);

nexora_status_t nexora_byte_buffer_reserve(
    nexora_byte_buffer_t *buffer,
    size_t minimum_capacity
);

nexora_status_t nexora_byte_buffer_append(
    nexora_byte_buffer_t *buffer,
    const uint8_t *data,
    size_t length
);

#ifdef __cplusplus
}
#endif

#endif
