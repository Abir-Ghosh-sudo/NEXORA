#include "nexora/filesystem.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#ifndef _WIN32
#include <unistd.h>
#endif

#ifdef _WIN32
#define TEST_DIRECTORY "nexora_fs_test_tmp"
#define TEST_FILE "nexora_fs_test_tmp\\sample.bin"
#else
#define TEST_DIRECTORY "nexora_fs_test_tmp"
#define TEST_FILE "nexora_fs_test_tmp/sample.bin"
#endif

static void test_invalid_arguments(void)
{
    size_t required_size = 0U;
    nexora_fs_metadata_t metadata;

    assert(nexora_fs_file_read(NULL, NULL, 0U, &required_size) ==
        NEXORA_STATUS_INVALID_ARGUMENT);
    assert(nexora_fs_file_read("file", NULL, 1U, &required_size) ==
        NEXORA_STATUS_INVALID_ARGUMENT);
    assert(nexora_fs_file_read("file", NULL, 0U, NULL) ==
        NEXORA_STATUS_INVALID_ARGUMENT);
    assert(nexora_fs_file_write(NULL, NULL, 0U) ==
        NEXORA_STATUS_INVALID_ARGUMENT);
    assert(nexora_fs_file_write("file", NULL, 1U) ==
        NEXORA_STATUS_INVALID_ARGUMENT);
    assert(nexora_fs_metadata_get("file", NULL) ==
        NEXORA_STATUS_INVALID_ARGUMENT);
    assert(nexora_fs_directory_create("") ==
        NEXORA_STATUS_INVALID_ARGUMENT);
}

static void test_file_lifecycle(void)
{
    const uint8_t contents[] = {0x00U, 0x10U, 0x20U, 0x7FU, 0xFFU};
    uint8_t output[sizeof(contents)];
    size_t required_size = 0U;
    nexora_fs_metadata_t metadata;

    assert(nexora_fs_directory_create(TEST_DIRECTORY) == NEXORA_STATUS_OK);
    assert(nexora_fs_directory_create(TEST_DIRECTORY) == NEXORA_STATUS_OK);
    assert(nexora_fs_file_write(TEST_FILE, contents, sizeof(contents)) ==
        NEXORA_STATUS_OK);

    assert(nexora_fs_file_read(TEST_FILE, NULL, 0U, &required_size) ==
        NEXORA_STATUS_BUFFER_TOO_SMALL);
    assert(required_size == sizeof(contents));

    assert(nexora_fs_file_read(TEST_FILE, output, sizeof(output) - 1U,
        &required_size) == NEXORA_STATUS_BUFFER_TOO_SMALL);
    assert(required_size == sizeof(contents));

    assert(nexora_fs_file_read(TEST_FILE, output, sizeof(output),
        &required_size) == NEXORA_STATUS_OK);
    assert(required_size == sizeof(contents));
    assert(memcmp(output, contents, sizeof(contents)) == 0);

    assert(nexora_fs_metadata_get(TEST_FILE, &metadata) == NEXORA_STATUS_OK);
    assert(metadata.type == NEXORA_FS_ENTRY_REGULAR_FILE);
    assert(metadata.size_bytes == sizeof(contents));

    assert(nexora_fs_metadata_get(TEST_DIRECTORY, &metadata) == NEXORA_STATUS_OK);
    assert(metadata.type == NEXORA_FS_ENTRY_DIRECTORY);

    assert(nexora_fs_directory_remove(TEST_DIRECTORY) == NEXORA_STATUS_SYSTEM_ERROR);
    assert(nexora_fs_file_remove(TEST_DIRECTORY) == NEXORA_STATUS_SYSTEM_ERROR);
    assert(nexora_fs_file_remove(TEST_FILE) == NEXORA_STATUS_OK);
    assert(nexora_fs_file_remove(TEST_FILE) == NEXORA_STATUS_NOT_FOUND);
    assert(nexora_fs_directory_remove(TEST_DIRECTORY) == NEXORA_STATUS_OK);
}

static void test_empty_file(void)
{
    size_t required_size = 99U;

    assert(nexora_fs_directory_create(TEST_DIRECTORY) == NEXORA_STATUS_OK);
    assert(nexora_fs_file_write(TEST_FILE, NULL, 0U) == NEXORA_STATUS_OK);
    assert(nexora_fs_file_read(TEST_FILE, NULL, 0U, &required_size) ==
        NEXORA_STATUS_OK);
    assert(required_size == 0U);
    assert(nexora_fs_file_remove(TEST_FILE) == NEXORA_STATUS_OK);
    assert(nexora_fs_directory_remove(TEST_DIRECTORY) == NEXORA_STATUS_OK);
}

static void test_missing_paths(void)
{
    nexora_fs_metadata_t metadata;
    size_t required_size = 0U;

    assert(nexora_fs_metadata_get("nexora_fs_missing_entry", &metadata) ==
        NEXORA_STATUS_NOT_FOUND);
    assert(nexora_fs_file_read("nexora_fs_missing_entry", NULL, 0U,
        &required_size) == NEXORA_STATUS_NOT_FOUND);
    assert(nexora_fs_file_remove("nexora_fs_missing_entry") ==
        NEXORA_STATUS_NOT_FOUND);
    assert(nexora_fs_directory_remove("nexora_fs_missing_entry") ==
        NEXORA_STATUS_NOT_FOUND);
}

#ifndef _WIN32
static void test_remove_directory_symlink(void)
{
    const char *target = "nexora_fs_symlink_target";
    const char *link = "nexora_fs_directory_link";
    FILE *file;

    assert(nexora_fs_directory_create(target) == NEXORA_STATUS_OK);
    file = fopen("nexora_fs_symlink_target/keep.txt", "wb");
    assert(file != NULL);
    assert(fputs("keep", file) >= 0);
    assert(fclose(file) == 0);

    (void)unlink(link);
    assert(symlink(target, link) == 0);
    assert(nexora_fs_file_remove(link) == NEXORA_STATUS_OK);
    assert(nexora_fs_metadata_get("nexora_fs_symlink_target/keep.txt",
        &(nexora_fs_metadata_t){0}) == NEXORA_STATUS_OK);
    assert(nexora_fs_file_remove("nexora_fs_symlink_target/keep.txt") == NEXORA_STATUS_OK);
    assert(nexora_fs_directory_remove(target) == NEXORA_STATUS_OK);
}
#endif

int main(void)
{
    test_invalid_arguments();
    test_file_lifecycle();
    test_empty_file();
    test_missing_paths();
#ifndef _WIN32
    test_remove_directory_symlink();
#endif

    puts("NEXORA C Filesystem tests passed.");
    return 0;
}
