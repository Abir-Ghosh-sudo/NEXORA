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
    return SetEnvironmentVariableA(name, NULL) != 0
        ? NEXORA_STATUS_OK : NEXORA_STATUS_SYSTEM_ERROR;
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
    size_t length;
    if (name == NULL || name[0] == '\0' || required_size == NULL ||
        (output == NULL && output_capacity != 0U))
        return NEXORA_STATUS_INVALID_ARGUMENT;

#ifdef _WIN32
    {
        DWORD needed;
        DWORD copied;
        DWORD win_error;

        SetLastError(ERROR_SUCCESS);
        needed = GetEnvironmentVariableA(name, NULL, 0U);
        if (needed == 0U) {
            win_error = GetLastError();
            if (win_error == ERROR_ENVVAR_NOT_FOUND) {
                *required_size = 0U;
                if (output != NULL && output_capacity > 0U) output[0] = '\0';
                return NEXORA_STATUS_NOT_FOUND;
            }
            if (win_error != ERROR_SUCCESS) {
                return NEXORA_STATUS_SYSTEM_ERROR;
            }
            /* An existing environment variable may contain an empty value. */
            *required_size = 1U;
            if (output_capacity < 1U) return NEXORA_STATUS_BUFFER_TOO_SMALL;
            output[0] = '\0';
            return NEXORA_STATUS_OK;
        }

        *required_size = (size_t)needed;
        if (output_capacity < (size_t)needed) {
            if (output != NULL && output_capacity > 0U) output[0] = '\0';
            return NEXORA_STATUS_BUFFER_TOO_SMALL;
        }
        if (output_capacity > (size_t)UINT32_MAX) {
            output_capacity = (size_t)UINT32_MAX;
        }
        copied = GetEnvironmentVariableA(name, output, (DWORD)output_capacity);
        if (copied == 0U || copied >= (DWORD)output_capacity) {
            if (output_capacity > 0U) output[0] = '\0';
            return NEXORA_STATUS_SYSTEM_ERROR;
        }
        return NEXORA_STATUS_OK;
    }
#else
    {
        const char *value = getenv(name);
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
#endif
}
