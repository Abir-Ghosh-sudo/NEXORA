#include "nexora/platform/environment.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
nexora_status_t nexora_environment_get(const char *name, char *output,
    size_t output_capacity, size_t *required_size)
{
    const char *value;
    size_t length;
    if (name == NULL || name[0] == '\0' || required_size == NULL ||
        (output == NULL && output_capacity != 0U))
        return NEXORA_STATUS_INVALID_ARGUMENT;
    value = getenv(name);
    if (value == NULL) {
        *required_size = 0U;
        if (output != NULL && output_capacity > 0U) output[0] = '\0';
        return NEXORA_STATUS_NOT_FOUND;
    }
    length = strlen(value);
    if (length == SIZE_MAX) return NEXORA_STATUS_OVERFLOW;
    *required_size = length + 1U;
    if (output_capacity < *required_size) {
        if (output != NULL && output_capacity > 0U) output[0] = '\0';
        return NEXORA_STATUS_BUFFER_TOO_SMALL;
    }
    (void)memcpy(output, value, *required_size);
    return NEXORA_STATUS_OK;
}
