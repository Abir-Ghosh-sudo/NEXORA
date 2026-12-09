#pragma once
#include <stdexcept>
#include <string>
namespace nexora::ipc {
class ProtocolError final : public std::runtime_error {
public:
    explicit ProtocolError(const std::string& message) : std::runtime_error(message) {}
};
} // namespace nexora::ipc
