#include "nexora/foundation/allocator.h"

#include <stdio.h>
#include <stdlib.h>

typedef struct test_allocator_state {
    size_t allocations;
    size_t reallocations;
    size_t deallocations;
} test_allocator_state_t;

static void *test_allocate(void *user_data, size_t size)
{
    test_allocator_state_t *state = (test_allocator_state_t *)user_data;
    void *memory = malloc(size);
    if (memory != NULL) {
        state->allocations++;
    }
    return memory;
}

static void *test_reallocate(void *user_data, void *memory, size_t size)
{
    test_allocator_state_t *state = (test_allocator_state_t *)user_data;
    void *resized = realloc(memory, size);
    if (resized != NULL) {
        state->reallocations++;
    }
    return resized;
}

static void test_deallocate(void *user_data, void *memory)
{
    test_allocator_state_t *state = (test_allocator_state_t *)user_data;
    if (memory != NULL) {
        state->deallocations++;
    }
    free(memory);
}

int main(void)
{
    test_allocator_state_t state = {0U, 0U, 0U};
    nexora_allocator_t allocator = {
        test_allocate, test_reallocate, test_deallocate, &state
    };
    void *memory;

    if (nexora_allocator_validate(&allocator) != NEXORA_STATUS_OK) return 1;
    if (nexora_allocator_validate(NULL) != NEXORA_STATUS_INVALID_ARGUMENT) return 2;
    if (nexora_allocator_allocate(NULL, 0U) != NULL) return 3;
    memory = nexora_allocator_allocate(&allocator, 8U);
    if (memory == NULL || state.allocations != 1U) return 4;
    memory = nexora_allocator_reallocate(&allocator, memory, 32U);
    if (memory == NULL || state.reallocations != 1U) return 5;
    nexora_allocator_deallocate(&allocator, memory);
    nexora_allocator_deallocate(&allocator, NULL);
    if (state.deallocations != 1U) return 6;

    memory = nexora_allocator_allocate(NULL, 16U);
    if (memory == NULL) return 7;
    memory = nexora_allocator_reallocate(NULL, memory, 24U);
    if (memory == NULL) return 8;
    nexora_allocator_deallocate(NULL, memory);
    if (nexora_allocator_reallocate(NULL, NULL, 0U) != NULL) return 9;

    puts("NEXORA C allocator tests passed.");
    return 0;
}
