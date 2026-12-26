#include "nexora/foundation/byte_buffer.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static int nexora_size_add_overflows(size_t left, size_t right)
{
    return right > SIZE_MAX - left;
}

void nexora_byte_buffer_init(nexora_byte_buffer_t *buffer)
{
    if (buffer == NULL) {
        return;
    }

    buffer->data = NULL;
    buffer->size = 0U;
    buffer->capacity = 0U;
}

void nexora_byte_buffer_dispose(nexora_byte_buffer_t *buffer)
{
    if (buffer == NULL) {
        return;
    }

    free(buffer->data);
    nexora_byte_buffer_init(buffer);
}

void nexora_byte_buffer_clear(nexora_byte_buffer_t *buffer)
{
    if (buffer == NULL) {
        return;
    }

    buffer->size = 0U;
}

nexora_status_t nexora_byte_buffer_resize(nexora_byte_buffer_t *buffer, size_t new_size)
{
    size_t old_size;
    nexora_status_t status;

    if (buffer == NULL) {
        return NEXORA_STATUS_INVALID_ARGUMENT;
    }

    if (buffer->size > buffer->capacity ||
        (buffer->capacity == 0U && buffer->data != NULL) ||
        (buffer->capacity != 0U && buffer->data == NULL)) {
        return NEXORA_STATUS_INVALID_ARGUMENT;
    }

    old_size = buffer->size;
    if (new_size > old_size) {
        status = nexora_byte_buffer_reserve(buffer, new_size);
        if (status != NEXORA_STATUS_OK) {
            return status;
        }

        (void)memset(buffer->data + old_size, 0, new_size - old_size);
    }

    buffer->size = new_size;
    return NEXORA_STATUS_OK;
}

nexora_status_t nexora_byte_buffer_shrink_to_fit(nexora_byte_buffer_t *buffer)
{
    uint8_t *new_data;

    if (buffer == NULL) {
        return NEXORA_STATUS_INVALID_ARGUMENT;
    }

    if (buffer->size > buffer->capacity ||
        (buffer->capacity == 0U && buffer->data != NULL) ||
        (buffer->capacity != 0U && buffer->data == NULL)) {
        return NEXORA_STATUS_INVALID_ARGUMENT;
    }

    if (buffer->size == buffer->capacity) {
        return NEXORA_STATUS_OK;
    }

    if (buffer->size == 0U) {
        free(buffer->data);
        buffer->data = NULL;
        buffer->capacity = 0U;
        return NEXORA_STATUS_OK;
    }

    new_data = (uint8_t *)realloc(buffer->data, buffer->size);
    if (new_data == NULL) {
        return NEXORA_STATUS_OUT_OF_MEMORY;
    }

    buffer->data = new_data;
    buffer->capacity = buffer->size;
    return NEXORA_STATUS_OK;
}

nexora_status_t nexora_byte_buffer_reserve(
    nexora_byte_buffer_t *buffer,
    size_t minimum_capacity
)
{
    size_t new_capacity;
    uint8_t *new_data;

    if (buffer == NULL) {
        return NEXORA_STATUS_INVALID_ARGUMENT;
    }

    if (buffer->size > buffer->capacity ||
        (buffer->capacity == 0U && buffer->data != NULL) ||
        (buffer->capacity != 0U && buffer->data == NULL)) {
        return NEXORA_STATUS_INVALID_ARGUMENT;
    }

    if (minimum_capacity <= buffer->capacity) {
        return NEXORA_STATUS_OK;
    }

    new_capacity = buffer->capacity == 0U ? 16U : buffer->capacity;

    while (new_capacity < minimum_capacity) {
        if (new_capacity > SIZE_MAX / 2U) {
            new_capacity = minimum_capacity;
            break;
        }

        new_capacity *= 2U;
    }

    new_data = (uint8_t *)realloc(buffer->data, new_capacity);
    if (new_data == NULL) {
        return NEXORA_STATUS_OUT_OF_MEMORY;
    }

    buffer->data = new_data;
    buffer->capacity = new_capacity;
    return NEXORA_STATUS_OK;
}

nexora_status_t nexora_byte_buffer_append(
    nexora_byte_buffer_t *buffer,
    const uint8_t *data,
    size_t length
)
{
    size_t required_size;
    size_t source_offset = 0U;
    int source_is_internal = 0;
    nexora_status_t status;

    if (buffer == NULL || (data == NULL && length != 0U)) {
        return NEXORA_STATUS_INVALID_ARGUMENT;
    }

    if (length == 0U) {
        return NEXORA_STATUS_OK;
    }

    if (buffer->size > buffer->capacity ||
        (buffer->capacity == 0U && buffer->data != NULL) ||
        (buffer->capacity != 0U && buffer->data == NULL)) {
        return NEXORA_STATUS_INVALID_ARGUMENT;
    }

    if (nexora_size_add_overflows(buffer->size, length)) {
        return NEXORA_STATUS_OVERFLOW;
    }

    /*
     * Detect a source range inside the buffer using integer addresses rather
     * than relational comparisons between unrelated C pointers. Internal
     * sources must refer entirely to initialized bytes, not spare capacity.
     */
    if (buffer->data != NULL) {
        const uintptr_t base = (uintptr_t)buffer->data;
        const uintptr_t source = (uintptr_t)data;

        if (buffer->capacity > (size_t)(UINTPTR_MAX - base) ||
            length > (size_t)(UINTPTR_MAX - source)) {
            return NEXORA_STATUS_INVALID_ARGUMENT;
        }

        if (source >= base && source < base + (uintptr_t)buffer->capacity) {
            const uintptr_t offset = source - base;

            if (offset > (uintptr_t)buffer->size ||
                length > buffer->size - (size_t)offset) {
                return NEXORA_STATUS_INVALID_ARGUMENT;
            }

            source_offset = (size_t)offset;
            source_is_internal = 1;
        }
    }

    required_size = buffer->size + length;
    status = nexora_byte_buffer_reserve(buffer, required_size);
    if (status != NEXORA_STATUS_OK) {
        return status;
    }

    if (source_is_internal != 0) {
        data = buffer->data + source_offset;
        (void)memmove(buffer->data + buffer->size, data, length);
    } else {
        (void)memcpy(buffer->data + buffer->size, data, length);
    }

    buffer->size = required_size;
    return NEXORA_STATUS_OK;
}
