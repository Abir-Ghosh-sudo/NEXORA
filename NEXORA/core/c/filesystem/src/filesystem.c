#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include "nexora/filesystem/filesystem.h"

#include <errno.h>
#include <stdio.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#include <io.h>
#else
#include <unistd.h>
#endif

static int nexora_fs_path_is_valid(const char *path)
{
    return path != NULL && path[0] != '\0';
}

static int nexora_fs_seek_to_end(FILE *file)
{
#ifdef _WIN32
    return _fseeki64(file, 0, SEEK_END);
#else
    return fseeko(file, 0, SEEK_END);
#endif
}

static int nexora_fs_seek_to_start(FILE *file)
{
#ifdef _WIN32
    return _fseeki64(file, 0, SEEK_SET);
#else
    return fseeko(file, 0, SEEK_SET);
#endif
}

static int64_t nexora_fs_tell(FILE *file)
{
#ifdef _WIN32
    return (int64_t)_ftelli64(file);
#else
    return (int64_t)ftello(file);
#endif
}

nexora_status_t nexora_fs_file_read(
    const char *path,
    uint8_t *output,
    size_t output_capacity,
    size_t *required_size
)
{
    FILE *file;
    int64_t file_size;
    size_t bytes_read;

    if (!nexora_fs_path_is_valid(path) || required_size == NULL ||
        (output == NULL && output_capacity != 0U)) {
        return NEXORA_STATUS_INVALID_ARGUMENT;
    }

    *required_size = 0U;
    file = fopen(path, "rb");
    if (file == NULL) {
        return errno == ENOENT
            ? NEXORA_STATUS_NOT_FOUND
            : NEXORA_STATUS_SYSTEM_ERROR;
    }

    if (nexora_fs_seek_to_end(file) != 0) {
        (void)fclose(file);
        return NEXORA_STATUS_SYSTEM_ERROR;
    }

    file_size = nexora_fs_tell(file);
    if (file_size < 0 || (uint64_t)file_size > (uint64_t)SIZE_MAX) {
        (void)fclose(file);
        return NEXORA_STATUS_OVERFLOW;
    }

    *required_size = (size_t)file_size;

    if (output_capacity < *required_size) {
        (void)fclose(file);
        return NEXORA_STATUS_BUFFER_TOO_SMALL;
    }

    if (nexora_fs_seek_to_start(file) != 0) {
        (void)fclose(file);
        return NEXORA_STATUS_SYSTEM_ERROR;
    }

    if (*required_size == 0U) {
        return fclose(file) == 0
            ? NEXORA_STATUS_OK
            : NEXORA_STATUS_SYSTEM_ERROR;
    }

    bytes_read = fread(output, 1U, *required_size, file);
    if (bytes_read != *required_size || ferror(file) != 0) {
        (void)fclose(file);
        return NEXORA_STATUS_SYSTEM_ERROR;
    }

    return fclose(file) == 0
        ? NEXORA_STATUS_OK
        : NEXORA_STATUS_SYSTEM_ERROR;
}

nexora_status_t nexora_fs_file_write(
    const char *path,
    const uint8_t *data,
    size_t size
)
{
    FILE *file;
    size_t bytes_written;
    int close_result;

    if (!nexora_fs_path_is_valid(path) || (data == NULL && size != 0U)) {
        return NEXORA_STATUS_INVALID_ARGUMENT;
    }

    file = fopen(path, "wb");
    if (file == NULL) {
        return NEXORA_STATUS_SYSTEM_ERROR;
    }

    bytes_written = size == 0U ? 0U : fwrite(data, 1U, size, file);
    if (bytes_written != size || fflush(file) != 0) {
        (void)fclose(file);
        return NEXORA_STATUS_SYSTEM_ERROR;
    }

    close_result = fclose(file);
    return close_result == 0
        ? NEXORA_STATUS_OK
        : NEXORA_STATUS_SYSTEM_ERROR;
}

nexora_status_t nexora_fs_metadata_get(
    const char *path,
    nexora_fs_metadata_t *metadata
)
{
#ifdef _WIN32
    struct _stat64 info;
    int result;
#else
    struct stat info;
    int result;
#endif

    if (!nexora_fs_path_is_valid(path) || metadata == NULL) {
        return NEXORA_STATUS_INVALID_ARGUMENT;
    }

#ifdef _WIN32
    result = _stat64(path, &info);
#else
    result = stat(path, &info);
#endif

    if (result != 0) {
        return errno == ENOENT
            ? NEXORA_STATUS_NOT_FOUND
            : NEXORA_STATUS_SYSTEM_ERROR;
    }

    if (info.st_size < 0) {
        return NEXORA_STATUS_SYSTEM_ERROR;
    }

    metadata->size_bytes = (uint64_t)info.st_size;
    metadata->modified_time_unix_seconds = (int64_t)info.st_mtime;

#ifdef _WIN32
    if ((info.st_mode & _S_IFMT) == _S_IFDIR) {
#else
    if (S_ISDIR(info.st_mode)) {
#endif
        metadata->type = NEXORA_FS_ENTRY_DIRECTORY;
#ifdef _WIN32
    } else if ((info.st_mode & _S_IFMT) == _S_IFREG) {
#else
    } else if (S_ISREG(info.st_mode)) {
#endif
        metadata->type = NEXORA_FS_ENTRY_REGULAR_FILE;
    } else {
        metadata->type = NEXORA_FS_ENTRY_OTHER;
    }

    return NEXORA_STATUS_OK;
}

nexora_status_t nexora_fs_directory_create(const char *path)
{
    nexora_fs_metadata_t metadata;
    int result;

    if (!nexora_fs_path_is_valid(path)) {
        return NEXORA_STATUS_INVALID_ARGUMENT;
    }

#ifdef _WIN32
    result = _mkdir(path);
#else
    result = mkdir(path, 0777);
#endif

    if (result == 0) {
        return NEXORA_STATUS_OK;
    }

    if (errno == EEXIST &&
        nexora_fs_metadata_get(path, &metadata) == NEXORA_STATUS_OK &&
        metadata.type == NEXORA_FS_ENTRY_DIRECTORY) {
        return NEXORA_STATUS_OK;
    }

    return NEXORA_STATUS_SYSTEM_ERROR;
}

nexora_status_t nexora_fs_directory_remove(const char *path)
{
    int result;

    if (!nexora_fs_path_is_valid(path)) {
        return NEXORA_STATUS_INVALID_ARGUMENT;
    }

#ifdef _WIN32
    result = _rmdir(path);
#else
    result = rmdir(path);
#endif

    if (result == 0) {
        return NEXORA_STATUS_OK;
    }

    return errno == ENOENT
        ? NEXORA_STATUS_NOT_FOUND
        : NEXORA_STATUS_SYSTEM_ERROR;
}

nexora_status_t nexora_fs_file_remove(const char *path)
{
    if (!nexora_fs_path_is_valid(path)) {
        return NEXORA_STATUS_INVALID_ARGUMENT;
    }

#ifndef _WIN32
    {
        struct stat info;
        if (lstat(path, &info) != 0) {
            return errno == ENOENT
                ? NEXORA_STATUS_NOT_FOUND
                : NEXORA_STATUS_SYSTEM_ERROR;
        }

        /* lstat classifies the link itself, not the directory it targets. */
        if (S_ISDIR(info.st_mode)) {
            return NEXORA_STATUS_SYSTEM_ERROR;
        }
    }
#else
    {
        nexora_fs_metadata_t metadata;
        const nexora_status_t status = nexora_fs_metadata_get(path, &metadata);
        if (status != NEXORA_STATUS_OK) {
            return status;
        }
        if (metadata.type == NEXORA_FS_ENTRY_DIRECTORY) {
            return NEXORA_STATUS_SYSTEM_ERROR;
        }
    }
#endif

    if (remove(path) == 0) {
        return NEXORA_STATUS_OK;
    }

    return errno == ENOENT
        ? NEXORA_STATUS_NOT_FOUND
        : NEXORA_STATUS_SYSTEM_ERROR;
}
