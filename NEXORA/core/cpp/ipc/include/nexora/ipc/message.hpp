#pragma once
#include <cstdint>
#include <vector>
namespace nexora::ipc {
enum class MessageType : std::uint16_t {
    Request = 1,
    Response = 2,
    Event = 3,
    Error = 4
};
/** Transport-neutral IPC message. Payload is opaque bytes owned by the caller. */
struct Message final {
    MessageType type{MessageType::Event};
    std::uint64_t requestId{0};
    std::vector<std::uint8_t> payload;
};
} // namespace nexora::ipc
