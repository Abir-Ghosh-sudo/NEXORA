#include "nexora/foundation/foundation.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void test_initial_state(void)
{
    nexora_byte_buffer_t buffer;

    nexora_byte_buffer_init(&buffer);
    assert(buffer.data == NULL);
    assert(buffer.size == 0U);
    assert(buffer.capacity == 0U);
    nexora_byte_buffer_dispose(&buffer);
}

static void test_append_and_contents(void)
{
    nexora_byte_buffer_t buffer;
    const uint8_t first[] = {0x10U, 0x20U, 0x30U};
    const uint8_t second[] = {0x40U, 0x50U};

    nexora_byte_buffer_init(&buffer);
    assert(nexora_byte_buffer_append(&buffer, first, sizeof(first)) == NEXORA_STATUS_OK);
    assert(nexora_byte_buffer_append(&buffer, second, sizeof(second)) == NEXORA_STATUS_OK);
    assert(buffer.size == 5U);
    assert(memcmp(buffer.data, "\x10\x20\x30\x40\x50", 5U) == 0);
    assert(buffer.capacity >= buffer.size);

    nexora_byte_buffer_dispose(&buffer);
    assert(buffer.data == NULL);
    assert(buffer.size == 0U);
    assert(buffer.capacity == 0U);
}

static void test_reserve_and_clear(void)
{
    nexora_byte_buffer_t buffer;

    nexora_byte_buffer_init(&buffer);
    assert(nexora_byte_buffer_reserve(&buffer, 128U) == NEXORA_STATUS_OK);
    assert(buffer.capacity >= 128U);
    assert(buffer.size == 0U);

    {
        const uint8_t value[] = {1U, 2U, 3U};
        assert(nexora_byte_buffer_append(&buffer, value, sizeof(value)) == NEXORA_STATUS_OK);
    }

    nexora_byte_buffer_clear(&buffer);
    assert(buffer.size == 0U);
    assert(buffer.capacity >= 128U);

    nexora_byte_buffer_dispose(&buffer);
}

static void test_invalid_arguments(void)
{
    nexora_byte_buffer_t buffer;

    nexora_byte_buffer_init(&buffer);
    assert(nexora_byte_buffer_reserve(NULL, 8U) == NEXORA_STATUS_INVALID_ARGUMENT);
    assert(nexora_byte_buffer_append(NULL, NULL, 0U) == NEXORA_STATUS_INVALID_ARGUMENT);
    assert(nexora_byte_buffer_append(&buffer, NULL, 1U) == NEXORA_STATUS_INVALID_ARGUMENT);
    assert(nexora_byte_buffer_append(&buffer, NULL, 0U) == NEXORA_STATUS_OK);
    nexora_byte_buffer_dispose(&buffer);
}

static void test_reserve_rejects_inconsistent_state(void)
{
    nexora_byte_buffer_t buffer;

    nexora_byte_buffer_init(&buffer);
    buffer.capacity = 8U;
    assert(nexora_byte_buffer_reserve(&buffer, 4U) == NEXORA_STATUS_INVALID_ARGUMENT);

    buffer.capacity = 0U;
    buffer.data = (uint8_t *)&buffer;
    assert(nexora_byte_buffer_reserve(&buffer, 4U) == NEXORA_STATUS_INVALID_ARGUMENT);

    buffer.data = NULL;
    buffer.capacity = 0U;
    buffer.size = 1U;
    assert(nexora_byte_buffer_reserve(&buffer, 4U) == NEXORA_STATUS_INVALID_ARGUMENT);
    nexora_byte_buffer_init(&buffer);
}

static void test_repeated_growth(void)
{
    nexora_byte_buffer_t buffer;
    uint8_t values[1024];
    size_t index;

    for (index = 0U; index < sizeof(values); ++index) {
        values[index] = (uint8_t)(index & 0xFFU);
    }

    nexora_byte_buffer_init(&buffer);
    assert(nexora_byte_buffer_append(&buffer, values, sizeof(values)) == NEXORA_STATUS_OK);
    assert(buffer.size == sizeof(values));
    assert(memcmp(buffer.data, values, sizeof(values)) == 0);
    nexora_byte_buffer_dispose(&buffer);
}


static void test_self_append_with_growth(void)
{
    nexora_byte_buffer_t buffer;
    const uint8_t expected[] = {
        0x01U, 0x02U, 0x03U, 0x04U,
        0x01U, 0x02U, 0x03U, 0x04U
    };

    nexora_byte_buffer_init(&buffer);
    assert(nexora_byte_buffer_reserve(&buffer, 4U) == NEXORA_STATUS_OK);
    assert(nexora_byte_buffer_append(&buffer, expected, 4U) == NEXORA_STATUS_OK);
    assert(nexora_byte_buffer_append(&buffer, buffer.data, buffer.size) == NEXORA_STATUS_OK);
    assert(buffer.size == sizeof(expected));
    assert(memcmp(buffer.data, expected, sizeof(expected)) == 0);
    assert(buffer.capacity >= sizeof(expected));
    nexora_byte_buffer_dispose(&buffer);
}

static void test_self_append_from_offset(void)
{
    nexora_byte_buffer_t buffer;
    const uint8_t initial[] = {0x10U, 0x20U, 0x30U, 0x40U};
    const uint8_t expected[] = {
        0x10U, 0x20U, 0x30U, 0x40U, 0x20U, 0x30U
    };

    nexora_byte_buffer_init(&buffer);
    assert(nexora_byte_buffer_append(&buffer, initial, sizeof(initial)) == NEXORA_STATUS_OK);
    assert(nexora_byte_buffer_append(&buffer, buffer.data + 1U, 2U) == NEXORA_STATUS_OK);
    assert(buffer.size == sizeof(expected));
    assert(memcmp(buffer.data, expected, sizeof(expected)) == 0);
    nexora_byte_buffer_dispose(&buffer);
}

static void test_self_append_rejects_uninitialized_capacity(void)
{
    nexora_byte_buffer_t buffer;

    nexora_byte_buffer_init(&buffer);
    assert(nexora_byte_buffer_reserve(&buffer, 32U) == NEXORA_STATUS_OK);
    assert(nexora_byte_buffer_append(&buffer, (const uint8_t *)buffer.data, 1U) ==
        NEXORA_STATUS_INVALID_ARGUMENT);
    assert(buffer.size == 0U);
    nexora_byte_buffer_dispose(&buffer);
}


static void test_shrink_to_fit(void)
{
    nexora_byte_buffer_t buffer;
    const uint8_t values[] = {0xA1U, 0xB2U, 0xC3U};

    nexora_byte_buffer_init(&buffer);
    assert(nexora_byte_buffer_reserve(&buffer, 256U) == NEXORA_STATUS_OK);
    assert(nexora_byte_buffer_append(&buffer, values, sizeof(values)) == NEXORA_STATUS_OK);
    assert(nexora_byte_buffer_shrink_to_fit(&buffer) == NEXORA_STATUS_OK);
    assert(buffer.capacity == buffer.size);
    assert(buffer.size == sizeof(values));
    assert(memcmp(buffer.data, values, sizeof(values)) == 0);
    assert(nexora_byte_buffer_shrink_to_fit(&buffer) == NEXORA_STATUS_OK);
    nexora_byte_buffer_clear(&buffer);
    assert(nexora_byte_buffer_shrink_to_fit(&buffer) == NEXORA_STATUS_OK);
    assert(buffer.data == NULL);
    assert(buffer.capacity == 0U);
    assert(buffer.size == 0U);
    nexora_byte_buffer_dispose(&buffer);
}

static void test_shrink_to_fit_invalid_arguments(void)
{
    nexora_byte_buffer_t buffer;

    assert(nexora_byte_buffer_shrink_to_fit(NULL) == NEXORA_STATUS_INVALID_ARGUMENT);
    nexora_byte_buffer_init(&buffer);
    assert(nexora_byte_buffer_shrink_to_fit(&buffer) == NEXORA_STATUS_OK);
    nexora_byte_buffer_dispose(&buffer);
}


static void test_resize_zero_initializes_growth(void)
{
    nexora_byte_buffer_t buffer;
    const uint8_t initial[] = {0x11U, 0x22U};
    const uint8_t expected[] = {0x11U, 0x22U, 0x00U, 0x00U, 0x00U};

    nexora_byte_buffer_init(&buffer);
    assert(nexora_byte_buffer_append(&buffer, initial, sizeof(initial)) == NEXORA_STATUS_OK);
    assert(nexora_byte_buffer_resize(&buffer, sizeof(expected)) == NEXORA_STATUS_OK);
    assert(buffer.size == sizeof(expected));
    assert(memcmp(buffer.data, expected, sizeof(expected)) == 0);
    assert(nexora_byte_buffer_resize(&buffer, 1U) == NEXORA_STATUS_OK);
    assert(buffer.size == 1U);
    assert(buffer.data[0] == initial[0]);
    assert(nexora_byte_buffer_resize(&buffer, 0U) == NEXORA_STATUS_OK);
    assert(buffer.size == 0U);
    assert(buffer.capacity >= sizeof(expected));
    nexora_byte_buffer_dispose(&buffer);
}

static void test_resize_invalid_arguments(void)
{
    nexora_byte_buffer_t buffer;

    assert(nexora_byte_buffer_resize(NULL, 1U) == NEXORA_STATUS_INVALID_ARGUMENT);
    nexora_byte_buffer_init(&buffer);
    assert(nexora_byte_buffer_resize(&buffer, 0U) == NEXORA_STATUS_OK);
    nexora_byte_buffer_dispose(&buffer);
}

int main(void)
{
    test_initial_state();
    test_append_and_contents();
    test_reserve_and_clear();
    test_invalid_arguments();
    test_repeated_growth();
    test_reserve_rejects_inconsistent_state();
    test_self_append_with_growth();
    test_self_append_from_offset();
    test_self_append_rejects_uninitialized_capacity();
    test_shrink_to_fit();
    test_shrink_to_fit_invalid_arguments();
    test_resize_zero_initializes_growth();
    test_resize_invalid_arguments();

    puts("NEXORA C Foundation tests passed.");
    return 0;
}
