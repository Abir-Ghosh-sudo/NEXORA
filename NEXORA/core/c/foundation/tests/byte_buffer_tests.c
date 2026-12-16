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

static void test_self_append_with_growth(void)
{
    nexora_byte_buffer_t buffer;
    uint8_t values[16];
    size_t index;

    for (index = 0U; index < sizeof(values); ++index) {
        values[index] = (uint8_t)(index + 1U);
    }

    nexora_byte_buffer_init(&buffer);
    assert(nexora_byte_buffer_append(&buffer, values, sizeof(values)) ==
        NEXORA_STATUS_OK);
    assert(buffer.capacity == sizeof(values));

    /* This append forces growth while its source points into the old buffer. */
    assert(nexora_byte_buffer_append(&buffer, buffer.data, buffer.size) ==
        NEXORA_STATUS_OK);
    assert(buffer.size == sizeof(values) * 2U);
    assert(memcmp(buffer.data, values, sizeof(values)) == 0);
    assert(memcmp(buffer.data + sizeof(values), values, sizeof(values)) == 0);

    nexora_byte_buffer_dispose(&buffer);
}

static void test_self_append_without_growth(void)
{
    nexora_byte_buffer_t buffer;
    const uint8_t values[] = {1U, 2U, 3U, 4U};

    nexora_byte_buffer_init(&buffer);
    assert(nexora_byte_buffer_append(&buffer, values, sizeof(values)) ==
        NEXORA_STATUS_OK);
    assert(nexora_byte_buffer_append(&buffer, buffer.data + 1U, 2U) ==
        NEXORA_STATUS_OK);
    assert(buffer.size == 6U);
    assert(memcmp(buffer.data, "\x01\x02\x03\x04\x02\x03", 6U) == 0);
    assert(nexora_byte_buffer_append(&buffer, buffer.data + buffer.size, 1U) ==
        NEXORA_STATUS_INVALID_ARGUMENT);
    assert(nexora_byte_buffer_append(&buffer, buffer.data + buffer.capacity, 1U) ==
        NEXORA_STATUS_INVALID_ARGUMENT);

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

int main(void)
{
    test_initial_state();
    test_append_and_contents();
    test_reserve_and_clear();
    test_invalid_arguments();
    test_repeated_growth();
    test_self_append_with_growth();
    test_self_append_without_growth();

    puts("NEXORA C Foundation tests passed.");
    return 0;
}
