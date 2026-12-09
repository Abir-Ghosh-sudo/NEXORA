#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>
#include "nexora/ipc/message.hpp"
namespace nexora::ipc {
/**
 * Encodes/decodes the versioned NEXORA IPC wire frame.
 *
 * Header (20 bytes, network byte order):
 * magic[4] | version:u16 | type:u16 | request_id:u64 | payload_size:u32
 *
 * This codec is transport-neutral. It does not provide encryption, peer
 * authentication, or socket access; those belong to the selected OS transport.
 */
class FrameCodec final {
public:
    static constexpr std::uint16_t ProtocolVersion = 1;
    static constexpr std::size_t HeaderSize = 20;
    static constexpr std::size_t DefaultMaxPayloadSize = 1024U * 1024U;

    [[nodiscard]] static std::vector<std::uint8_t> encode(
        const Message& message,
        std::size_t maxPayloadSize = DefaultMaxPayloadSize
    );
    [[nodiscard]] static Message decode(
        std::span<const std::uint8_t> frame,
        std::size_t maxPayloadSize = DefaultMaxPayloadSize
    );
};
} // namespace nexora::ipc
