#include "nexora/foundation/allocator.h"

#include <stdlib.h>

static void *nexora_default_allocate(void *user_data, size_t size)
{
    (void)user_data;
    return malloc(size);
}

static void *nexora_default_reallocate(void *user_data, void *memory, size_t size)
{
    (void)user_data;
    return realloc(memory, size);
}

static void nexora_default_deallocate(void *user_data, void *memory)
{
    (void)user_data;
    free(memory);
}

const nexora_allocator_t *nexora_allocator_default(void)
{
    static const nexora_allocator_t allocator = {
        nexora_default_allocate,
        nexora_default_reallocate,
        nexora_default_deallocate,
        NULL
    };
    return &allocator;
}

nexora_status_t nexora_allocator_validate(const nexora_allocator_t *allocator)
{
    if (allocator == NULL || allocator->allocate == NULL ||
        allocator->reallocate == NULL || allocator->deallocate == NULL) {
        return NEXORA_STATUS_INVALID_ARGUMENT;
    }
    return NEXORA_STATUS_OK;
}

void *nexora_allocator_allocate(const nexora_allocator_t *allocator, size_t size)
{
    if (size == 0U) {
        return NULL;
    }
    if (allocator == NULL) {
        allocator = nexora_allocator_default();
    }
    if (nexora_allocator_validate(allocator) != NEXORA_STATUS_OK) {
        return NULL;
    }
    return allocator->allocate(allocator->user_data, size);
}

void *nexora_allocator_reallocate(
    const nexora_allocator_t *allocator, void *memory, size_t size)
{
    if (size == 0U) {
        if (memory != NULL) {
            nexora_allocator_deallocate(allocator, memory);
        }
        return NULL;
    }
    if (allocator == NULL) {
        allocator = nexora_allocator_default();
    }
    if (nexora_allocator_validate(allocator) != NEXORA_STATUS_OK) {
        return NULL;
    }
    return allocator->reallocate(allocator->user_data, memory, size);
}

void nexora_allocator_deallocate(const nexora_allocator_t *allocator, void *memory)
{
    if (memory == NULL) {
        return;
    }
    if (allocator == NULL) {
        allocator = nexora_allocator_default();
    }
    if (nexora_allocator_validate(allocator) != NEXORA_STATUS_OK) {
        return;
    }
    allocator->deallocate(allocator->user_data, memory);
}
