#include "nexora/foundation/utf8.h"

#include <stdint.h>

size_t nexora_utf8_codepoint_size(const char *data, size_t available)
{
    const unsigned char *bytes = (const unsigned char *)data;
    unsigned char first;

    if (data == NULL || available == 0U) return 0U;
    first = bytes[0];

    if (first <= 0x7FU) return 1U;
    if (first >= 0xC2U && first <= 0xDFU) {
        if (available < 2U || (bytes[1] & 0xC0U) != 0x80U) return 0U;
        return 2U;
    }
    if (first >= 0xE0U && first <= 0xEFU) {
        if (available < 3U || (bytes[1] & 0xC0U) != 0x80U ||
            (bytes[2] & 0xC0U) != 0x80U) return 0U;
        if (first == 0xE0U && bytes[1] < 0xA0U) return 0U;
        if (first == 0xEDU && bytes[1] >= 0xA0U) return 0U;
        return 3U;
    }
    if (first >= 0xF0U && first <= 0xF4U) {
        if (available < 4U || (bytes[1] & 0xC0U) != 0x80U ||
            (bytes[2] & 0xC0U) != 0x80U ||
            (bytes[3] & 0xC0U) != 0x80U) return 0U;
        if (first == 0xF0U && bytes[1] < 0x90U) return 0U;
        if (first == 0xF4U && bytes[1] > 0x8FU) return 0U;
        return 4U;
    }
    return 0U;
}

nexora_status_t nexora_utf8_validate(const char *data, size_t length)
{
    size_t offset = 0U;

    if (data == NULL && length != 0U) {
        return NEXORA_STATUS_INVALID_ARGUMENT;
    }
    while (offset < length) {
        const size_t width = nexora_utf8_codepoint_size(data + offset, length - offset);
        if (width == 0U) {
            return NEXORA_STATUS_INVALID_ARGUMENT;
        }
        offset += width;
    }
    return NEXORA_STATUS_OK;
}
