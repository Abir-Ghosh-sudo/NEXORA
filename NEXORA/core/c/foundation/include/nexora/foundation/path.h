#ifndef NEXORA_FOUNDATION_PATH_H
#define NEXORA_FOUNDATION_PATH_H

#include <stddef.h>
#include "nexora/foundation/status.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Join two non-empty path components with '/' when needed. */
nexora_status_t nexora_path_join(
    const char *left, const char *right,
    char *output, size_t output_capacity, size_t *required_size);

/* Return a pointer to the final component inside path (no allocation). */
const char *nexora_path_basename(const char *path);

/* Return the final extension (including dot), or an empty string. */
const char *nexora_path_extension(const char *path);

#ifdef __cplusplus
}
#endif

#endif
