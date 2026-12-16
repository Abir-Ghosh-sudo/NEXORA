#include "nexora/foundation/string.h"

#include <stdint.h>
#include <string.h>

static int nexora_string_valid(const nexora_string_t *string)
{
    return string != NULL &&
        string->size <= string->capacity &&
        ((string->data == NULL && string->capacity == 0U && string->size == 0U) ||
         (string->data != NULL && string->capacity > 0U));
}

nexora_status_t nexora_string_init(
    nexora_string_t *string, const nexora_allocator_t *allocator)
{
    if (string == NULL) {
        return NEXORA_STATUS_INVALID_ARGUMENT;
    }
    if (allocator != NULL &&
        nexora_allocator_validate(allocator) != NEXORA_STATUS_OK) {
        return NEXORA_STATUS_INVALID_ARGUMENT;
    }
    string->data = NULL;
    string->size = 0U;
    string->capacity = 0U;
    string->allocator = allocator;
    return NEXORA_STATUS_OK;
}

void nexora_string_dispose(nexora_string_t *string)
{
    if (string == NULL) {
        return;
    }
    nexora_allocator_deallocate(string->allocator, string->data);
    string->data = NULL;
    string->size = 0U;
    string->capacity = 0U;
    string->allocator = NULL;
}

nexora_status_t nexora_string_reserve(nexora_string_t *string, size_t capacity)
{
    size_t required;
    size_t next_capacity;
    char *new_data;

    if (!nexora_string_valid(string)) {
        return NEXORA_STATUS_INVALID_ARGUMENT;
    }
    if (capacity == SIZE_MAX) {
        return NEXORA_STATUS_OVERFLOW;
    }
    required = capacity + 1U;
    if (required <= string->capacity) {
        return NEXORA_STATUS_OK;
    }

    next_capacity = string->capacity == 0U ? 16U : string->capacity;
    while (next_capacity < required) {
        if (next_capacity > SIZE_MAX / 2U) {
            next_capacity = required;
            break;
        }
        next_capacity *= 2U;
    }

    new_data = (char *)nexora_allocator_reallocate(
        string->allocator, string->data, next_capacity);
    if (new_data == NULL) {
        return NEXORA_STATUS_OUT_OF_MEMORY;
    }
    string->data = new_data;
    string->capacity = next_capacity;
    if (string->size == 0U) {
        string->data[0] = '\0';
    }
    return NEXORA_STATUS_OK;
}

nexora_status_t nexora_string_append(
    nexora_string_t *string, const char *text, size_t length)
{
    size_t old_size;
    size_t new_size;
    size_t offset = 0U;
    int internal_source = 0;
    nexora_status_t status;

    if (!nexora_string_valid(string) || (text == NULL && length != 0U)) {
        return NEXORA_STATUS_INVALID_ARGUMENT;
    }
    if (length == 0U) {
        return NEXORA_STATUS_OK;
    }
    if (memchr(text, '\0', length) != NULL) {
        return NEXORA_STATUS_INVALID_ARGUMENT;
    }
    if (length > SIZE_MAX - string->size) {
        return NEXORA_STATUS_OVERFLOW;
    }

    old_size = string->size;
    new_size = old_size + length;
    if (string->data != NULL) {
        const uintptr_t base = (uintptr_t)string->data;
        const uintptr_t source = (uintptr_t)text;
        if (string->capacity > (size_t)(UINTPTR_MAX - base) ||
            length > (size_t)(UINTPTR_MAX - source)) {
            return NEXORA_STATUS_INVALID_ARGUMENT;
        }
        if (source >= base && source < base + (uintptr_t)string->capacity) {
            const uintptr_t delta = source - base;
            if (delta > (uintptr_t)string->size ||
                length > string->size - (size_t)delta) {
                return NEXORA_STATUS_INVALID_ARGUMENT;
            }
            offset = (size_t)delta;
            internal_source = 1;
        }
    }

    status = nexora_string_reserve(string, new_size);
    if (status != NEXORA_STATUS_OK) {
        return status;
    }
    if (internal_source != 0) {
        text = string->data + offset;
        (void)memmove(string->data + old_size, text, length);
    } else {
        (void)memcpy(string->data + old_size, text, length);
    }
    string->size = new_size;
    string->data[new_size] = '\0';
    return NEXORA_STATUS_OK;
}

nexora_status_t nexora_string_append_cstr(
    nexora_string_t *string, const char *text)
{
    if (text == NULL) {
        return NEXORA_STATUS_INVALID_ARGUMENT;
    }
    return nexora_string_append(string, text, strlen(text));
}

const char *nexora_string_c_str(const nexora_string_t *string)
{
    if (!nexora_string_valid(string)) {
        return NULL;
    }
    return string->data != NULL ? string->data : "";
}
