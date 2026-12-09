#pragma once

#include <cstddef>
#include <string>

#include <nexora/runtime/result.hpp>

namespace nexora::platform {

struct SystemInfo final {
    std::string operatingSystem;
    std::string architecture;
    std::size_t logicalProcessorCount{0U};
};

class Platform final {
public:
    Platform() = delete;

    [[nodiscard]]
    static runtime::Result<SystemInfo> systemInfo();
};

class Environment final {
public:
    Environment() = delete;

    [[nodiscard]]
    static runtime::Result<std::string> get(const std::string& name);
};

} // namespace nexora::platform
