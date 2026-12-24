#include "nexora/platform/platform.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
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
    char *value;
    assert(nexora_environment_get("PATH", NULL, 0U, &required) == NEXORA_STATUS_BUFFER_TOO_SMALL);
    assert(required > 1U);
    value = (char *)malloc(required);
    assert(value != NULL);
    assert(nexora_environment_get("PATH", value, required, &required) == NEXORA_STATUS_OK);
    assert(value[0] != '\0' && strlen(value) + 1U == required);
    free(value);
    {
        char small[32];
        assert(nexora_environment_get("", small, sizeof(small), &required) == NEXORA_STATUS_INVALID_ARGUMENT);
        assert(nexora_environment_get("NEXORA_TEST_MISSING_ENV_7F21", small, sizeof(small), &required) == NEXORA_STATUS_NOT_FOUND);
    }
    {
        char tiny[1] = {'x'};
        assert(nexora_environment_get("PATH", tiny, sizeof(tiny), &required) == NEXORA_STATUS_BUFFER_TOO_SMALL);
        assert(tiny[0] == '\0');
    }
}

static void test_environment_mutation(void)
{
    size_t required = 0U;
    char value[32];

    assert(nexora_environment_set("NEXORA_C_TEST_VALUE", "runtime-value") == NEXORA_STATUS_OK);
    assert(nexora_environment_get("NEXORA_C_TEST_VALUE", value, sizeof(value),
        &required) == NEXORA_STATUS_OK);
    assert(strcmp(value, "runtime-value") == 0);
    assert(nexora_environment_set("NEXORA_C_TEST_VALUE", "updated") == NEXORA_STATUS_OK);
    assert(nexora_environment_get("NEXORA_C_TEST_VALUE", value, sizeof(value),
        &required) == NEXORA_STATUS_OK);
    assert(strcmp(value, "updated") == 0);
    assert(nexora_environment_unset("NEXORA_C_TEST_VALUE") == NEXORA_STATUS_OK);
    assert(nexora_environment_unset("NEXORA_C_TEST_VALUE") == NEXORA_STATUS_OK);
    assert(nexora_environment_get("NEXORA_C_TEST_VALUE", value, sizeof(value),
        &required) == NEXORA_STATUS_NOT_FOUND);
    assert(nexora_environment_set("", "x") == NEXORA_STATUS_INVALID_ARGUMENT);
    assert(nexora_environment_set("BAD=NAME", "x") == NEXORA_STATUS_INVALID_ARGUMENT);
    assert(nexora_environment_set("NEXORA_C_TEST_VALUE", NULL) == NEXORA_STATUS_INVALID_ARGUMENT);
}

int main(void)
{
    test_system_info();
    test_environment();
    test_environment_mutation();
    puts("NEXORA C Platform tests passed.");
    return 0;
}
