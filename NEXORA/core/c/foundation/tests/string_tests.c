#include "nexora/foundation/string.h"

#include <stdio.h>
#include <string.h>

int main(void)
{
    nexora_string_t string;
    const char *view;

    if (nexora_string_init(&string, NULL) != NEXORA_STATUS_OK) return 1;
    if (strcmp(nexora_string_c_str(&string), "") != 0) return 2;
    if (nexora_string_append_cstr(&string, "NEXORA") != NEXORA_STATUS_OK) return 3;
    if (nexora_string_append(&string, " C17", 4U) != NEXORA_STATUS_OK) return 4;
    if (strcmp(nexora_string_c_str(&string), "NEXORA C17") != 0) return 5;

    view = nexora_string_c_str(&string);
    if (nexora_string_append(&string, view, string.size) != NEXORA_STATUS_OK) return 6;
    if (strcmp(nexora_string_c_str(&string), "NEXORA C17NEXORA C17") != 0) return 7;
    if (nexora_string_append(&string, "bad\0text", 8U) !=
        NEXORA_STATUS_INVALID_ARGUMENT) return 8;
    if (nexora_string_append_cstr(&string, NULL) !=
        NEXORA_STATUS_INVALID_ARGUMENT) return 9;
    if (nexora_string_reserve(&string, (size_t)-1) !=
        NEXORA_STATUS_OVERFLOW) return 10;

    nexora_string_dispose(&string);
    if (nexora_string_c_str(&string) == NULL) return 11;
    puts("NEXORA C string tests passed.");
    return 0;
}
