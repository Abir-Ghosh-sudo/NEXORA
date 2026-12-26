#include "nexora/foundation/path.h"

#include <stdio.h>
#include <string.h>

int main(void)
{
    char output[64];
    size_t required = 0U;

    if (nexora_path_join("workspace", "src/main.c", output,
        sizeof(output), &required) != NEXORA_STATUS_OK) return 1;
    if (strcmp(output, "workspace/src/main.c") != 0) return 2;
    if (required != strlen(output) + 1U) return 3;
    if (nexora_path_join("workspace/", "/src/main.c", output,
        sizeof(output), &required) != NEXORA_STATUS_OK) return 4;
    if (strcmp(output, "workspace/src/main.c") != 0) return 5;
    if (nexora_path_join("a", "b", output, 2U, &required) !=
        NEXORA_STATUS_BUFFER_TOO_SMALL) return 6;
    if (required != 4U) return 7;
    {
        char inPlace[32] = "workspace";
        if (nexora_path_join(inPlace, "child", inPlace,
            sizeof(inPlace), &required) != NEXORA_STATUS_INVALID_ARGUMENT) return 8;
    }
    if (strcmp(nexora_path_basename("a/b\\c.txt"), "c.txt") != 0) return 13;
    if (strcmp(nexora_path_extension("dir/file.tar.gz"), ".gz") != 0) return 14;
    if (strcmp(nexora_path_extension("dir/.profile"), "") != 0) return 15;
    if (strcmp(nexora_path_extension("dir/file."), "") != 0) return 16;
    if (nexora_path_basename(NULL) != NULL) return 17;
    puts("NEXORA C path tests passed.");
    return 0;
}
