#include "nexora/foundation/utf8.h"

#include <stdio.h>

int main(void)
{
    static const char valid[] = "ASCII \xC2\xA2 \xE2\x82\xAC \xF0\x9F\x8C\x8D";
    static const char overlong[] = { (char)0xC0, (char)0xAF };
    static const char surrogate[] = { (char)0xED, (char)0xA0, (char)0x80 };
    static const char too_large[] = { (char)0xF4, (char)0x90, (char)0x80, (char)0x80 };
    static const char truncated[] = { (char)0xE2, (char)0x82 };

    if (nexora_utf8_validate(valid, sizeof(valid) - 1U) != NEXORA_STATUS_OK) return 1;
    if (nexora_utf8_validate(NULL, 0U) != NEXORA_STATUS_OK) return 2;
    if (nexora_utf8_validate(NULL, 1U) != NEXORA_STATUS_INVALID_ARGUMENT) return 3;
    if (nexora_utf8_validate(overlong, sizeof(overlong)) != NEXORA_STATUS_INVALID_ARGUMENT) return 4;
    if (nexora_utf8_validate(surrogate, sizeof(surrogate)) != NEXORA_STATUS_INVALID_ARGUMENT) return 5;
    if (nexora_utf8_validate(too_large, sizeof(too_large)) != NEXORA_STATUS_INVALID_ARGUMENT) return 6;
    if (nexora_utf8_validate(truncated, sizeof(truncated)) != NEXORA_STATUS_INVALID_ARGUMENT) return 7;
    if (nexora_utf8_codepoint_size("\xF0\x9F\x8C\x8D", 4U) != 4U) return 8;
    if (nexora_utf8_codepoint_size("\x80", 1U) != 0U) return 9;

    puts("NEXORA C UTF-8 tests passed.");
    return 0;
}
