#include "nexora/platform/system_info.h"
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#elif defined(__linux__) || defined(__APPLE__)
#include <unistd.h>
#endif
static const char *architecture_name(void)
{
#if defined(__x86_64__) || defined(_M_X64)
    return "x86_64";
#elif defined(__i386__) || defined(_M_IX86)
    return "x86";
#elif defined(__aarch64__) || defined(_M_ARM64)
    return "arm64";
#elif defined(__arm__) || defined(_M_ARM)
    return "arm";
#elif defined(__riscv)
    return "riscv";
#else
    return "unknown";
#endif
}
static size_t processor_count(void)
{
#if defined(_WIN32)
    SYSTEM_INFO info;
    GetSystemInfo(&info);
    return info.dwNumberOfProcessors > 0U ? (size_t)info.dwNumberOfProcessors : 1U;
#elif defined(__linux__) || defined(__APPLE__)
    long count = sysconf(_SC_NPROCESSORS_ONLN);
    return count > 0L ? (size_t)count : 1U;
#else
    return 1U;
#endif
}
nexora_status_t nexora_system_info_get(nexora_system_info_t *info)
{
    if (info == NULL) return NEXORA_STATUS_INVALID_ARGUMENT;
#if defined(_WIN32)
    info->operating_system = NEXORA_OS_WINDOWS;
    info->operating_system_name = "Windows";
#elif defined(__linux__)
    info->operating_system = NEXORA_OS_LINUX;
    info->operating_system_name = "Linux";
#elif defined(__APPLE__)
    info->operating_system = NEXORA_OS_MACOS;
    info->operating_system_name = "macOS";
#else
    info->operating_system = NEXORA_OS_UNKNOWN;
    info->operating_system_name = "Unknown";
#endif
    info->architecture_name = architecture_name();
    info->logical_processor_count = processor_count();
    return NEXORA_STATUS_OK;
}
