#ifndef NEXORA_FILESYSTEM_FILESYSTEM_H
#define NEXORA_FILESYSTEM_FILESYSTEM_H

#include <stddef.h>
#include <stdint.h>

#include "nexora/foundation/status.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum nexora_fs_entry_type {
    NEXORA_FS_ENTRY_OTHER = 0,
    NEXORA_FS_ENTRY_REGULAR_FILE = 1,
    NEXORA_FS_ENTRY_DIRECTORY = 2
} nexora_fs_entry_type_t;

typedef struct nexora_fs_metadata {
    uint64_t size_bytes;
    int64_t modified_time_unix_seconds;
    nexora_fs_entry_type_t type;
} nexora_fs_metadata_t;

/*
 * Read a complete file into caller-owned memory.
 * required_size is mandatory and receives the file size in bytes.
 * Pass output_capacity == 0 and output == NULL to query the required size;
 * a non-empty file then returns BUFFER_TOO_SMALL.
 * The file is read as binary data and is never null-terminated.
 */
nexora_status_t nexora_fs_file_read(
    const char *path,
    uint8_t *output,
    size_t output_capacity,
    size_t *required_size
);

/* Replace or create a file with the supplied binary contents. */
nexora_status_t nexora_fs_file_write(
    const char *path,
    const uint8_t *data,
    size_t size
);

/* Read metadata for an existing filesystem entry. */
nexora_status_t nexora_fs_metadata_get(
    const char *path,
    nexora_fs_metadata_t *metadata
);

/* Create one directory level. An existing directory is treated as success. */
nexora_status_t nexora_fs_directory_create(const char *path);

/* Remove an empty directory. Non-empty directories are not recursively deleted. */
nexora_status_t nexora_fs_directory_remove(const char *path);

/* Remove a regular file. Directories are rejected. */
nexora_status_t nexora_fs_file_remove(const char *path);

#ifdef __cplusplus
}
#endif

#endif
