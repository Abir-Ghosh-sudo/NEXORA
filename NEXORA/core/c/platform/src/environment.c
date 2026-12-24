#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include "nexora/platform/environment.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <stdlib.h>
#endif

static int nexora_environment_name_valid(const char *name)
{
    return name != NULL && name[0] != '\0' && strchr(name, '=') == NULL;
}

nexora_status_t nexora_environment_set(const char *name, const char *value)
{
    if (!nexora_environment_name_valid(name) || value == NULL) {
        return NEXORA_STATUS_INVALID_ARGUMENT;
    }
#ifdef _WIN32
    return SetEnvironmentVariableA(name, value) != 0
        ? NEXORA_STATUS_OK : NEXORA_STATUS_SYSTEM_ERROR;
#else
    return setenv(name, value, 1) == 0
        ? NEXORA_STATUS_OK : NEXORA_STATUS_SYSTEM_ERROR;
#endif
}

nexora_status_t nexora_environment_unset(const char *name)
{
    if (!nexora_environment_name_valid(name)) {
        return NEXORA_STATUS_INVALID_ARGUMENT;
    }
#ifdef _WIN32
    if (SetEnvironmentVariableA(name, NULL) != 0) {
        return NEXORA_STATUS_OK;
    }
    if (GetLastError() == ERROR_ENVVAR_NOT_FOUND) {
        return NEXORA_STATUS_OK;
    }
    return NEXORA_STATUS_SYSTEM_ERROR;
#else
    if (unsetenv(name) == 0 || errno == ENOENT) {
        return NEXORA_STATUS_OK;
    }
    return NEXORA_STATUS_SYSTEM_ERROR;
#endif
}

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
