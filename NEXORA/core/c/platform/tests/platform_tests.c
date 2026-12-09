#include "nexora/platform/platform.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void test_system_info(void)
{
    nexora_system_info_t info;
    assert(nexora_system_info_get(&info) == NEXORA_STATUS_OK);
    assert(info.operating_system_name != NULL && info.operating_system_name[0] != '\0');
    assert(info.architecture_name != NULL && info.architecture_name[0] != '\0');
    assert(info.logical_processor_count > 0U);
    assert(nexora_system_info_get(NULL) == NEXORA_STATUS_INVALID_ARGUMENT);
}
static void test_environment(void)
{
    size_t required = 0U;
    char value[4096];
    assert(nexora_environment_get("PATH", NULL, 0U, &required) == NEXORA_STATUS_BUFFER_TOO_SMALL);
    assert(required > 1U);
    assert(nexora_environment_get("PATH", value, sizeof(value), &required) == NEXORA_STATUS_OK);
    assert(value[0] != '\0' && strlen(value) + 1U == required);
    assert(nexora_environment_get("", value, sizeof(value), &required) == NEXORA_STATUS_INVALID_ARGUMENT);
    assert(nexora_environment_get("NEXORA_TEST_MISSING_ENV_7F21", value, sizeof(value), &required) == NEXORA_STATUS_NOT_FOUND);
    {
        char tiny[1] = {'x'};
        assert(nexora_environment_get("PATH", tiny, sizeof(tiny), &required) == NEXORA_STATUS_BUFFER_TOO_SMALL);
        assert(tiny[0] == '\0');
    }
}
int main(void)
{
    test_system_info();
    test_environment();
    puts("NEXORA C Platform tests passed.");
    return 0;
}
