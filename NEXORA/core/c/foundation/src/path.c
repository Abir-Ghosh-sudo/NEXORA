#include "nexora/foundation/path.h"

#include <string.h>

static int nexora_path_separator(char value)
{
    return value == '/' || value == '\\';
}

nexora_status_t nexora_path_join(
    const char *left, const char *right,
    char *output, size_t output_capacity, size_t *required_size)
{
    size_t left_length;
    size_t right_offset = 0U;
    size_t separator_needed;
    size_t total;
    size_t prefix_size;
    size_t right_length;
    size_t i;

    if (left == NULL || right == NULL || left[0] == '\0' || right[0] == '\0' ||
        required_size == NULL || (output == NULL && output_capacity != 0U)) {
        return NEXORA_STATUS_INVALID_ARGUMENT;
    }

    left_length = strlen(left);
    while (nexora_path_separator(right[right_offset])) {
        right_offset++;
    }
    separator_needed = nexora_path_separator(left[left_length - 1U]) ? 0U : 1U;
    if (right_offset == strlen(right)) {
        return NEXORA_STATUS_INVALID_ARGUMENT;
    }
    if (left_length > (size_t)-1 - separator_needed) {
        return NEXORA_STATUS_OVERFLOW;
    }
    prefix_size = left_length + separator_needed;
    right_length = strlen(right + right_offset);
    if (right_length > (size_t)-1 - prefix_size - 1U) {
        return NEXORA_STATUS_OVERFLOW;
    }
    total = prefix_size + right_length + 1U;
    *required_size = total;
    if (output_capacity < total) {
        if (output != NULL && output_capacity > 0U) output[0] = '\0';
        return NEXORA_STATUS_BUFFER_TOO_SMALL;
    }

    (void)memcpy(output, left, left_length);
    i = left_length;
    if (separator_needed != 0U) output[i++] = '/';
    (void)memcpy(output + i, right + right_offset, strlen(right + right_offset) + 1U);
    return NEXORA_STATUS_OK;
}

const char *nexora_path_basename(const char *path)
{
    const char *end;
    const char *base;

    if (path == NULL) return NULL;

    end = path + strlen(path);
    while (end > path && nexora_path_separator(end[-1])) {
        --end;
    }

    base = end;
    while (base > path && !nexora_path_separator(base[-1])) {
        --base;
    }
    return base;
}

const char *nexora_path_extension(const char *path)
{
    const char *base;
    const char *dot;

    if (path == NULL) return NULL;
    base = nexora_path_basename(path);
    dot = strrchr(base, '.');
    if (dot == NULL || dot == base || dot[1] == '\0') return "";
    return dot;
}
