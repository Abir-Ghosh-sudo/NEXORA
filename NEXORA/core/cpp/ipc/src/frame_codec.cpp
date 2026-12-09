#include "nexora/ipc/frame_codec.hpp"
#include <limits>
#include "nexora/ipc/protocol_error.hpp"
namespace nexora::ipc {
namespace {
constexpr std::uint8_t Magic[4] = {'N', 'X', 'I', 'P'};
constexpr std::uint32_t MaximumWirePayload =
    std::numeric_limits<std::uint32_t>::max();
bool isValidType(std::uint16_t value) noexcept {
    return value >= static_cast<std::uint16_t>(MessageType::Request) &&
           value <= static_cast<std::uint16_t>(MessageType::Error);
}
void writeU16(std::vector<std::uint8_t>& out, std::size_t offset, std::uint16_t value) {
    out[offset] = static_cast<std::uint8_t>((value >> 8U) & 0xFFU);
    out[offset + 1] = static_cast<std::uint8_t>(value & 0xFFU);
}
void writeU32(std::vector<std::uint8_t>& out, std::size_t offset, std::uint32_t value) {
    for (std::size_t i = 0; i < 4; ++i) {
        const auto shift = static_cast<unsigned int>((3U - static_cast<unsigned int>(i)) * 8U);
        out[offset + i] = static_cast<std::uint8_t>((value >> shift) & 0xFFU);
    }
}
void writeU64(std::vector<std::uint8_t>& out, std::size_t offset, std::uint64_t value) {
    for (std::size_t i = 0; i < 8; ++i) {
        const auto shift = static_cast<unsigned int>((7U - static_cast<unsigned int>(i)) * 8U);
        out[offset + i] = static_cast<std::uint8_t>((value >> shift) & 0xFFU);
    }
}
std::uint16_t readU16(std::span<const std::uint8_t> bytes, std::size_t offset) {
    return static_cast<std::uint16_t>(
        (static_cast<std::uint16_t>(bytes[offset]) << 8U) |
        static_cast<std::uint16_t>(bytes[offset + 1])
    );
}
std::uint32_t readU32(std::span<const std::uint8_t> bytes, std::size_t offset) {
    std::uint32_t value = 0;
    for (std::size_t i = 0; i < 4; ++i)
        value = static_cast<std::uint32_t>((value << 8U) | bytes[offset + i]);
    return value;
}
std::uint64_t readU64(std::span<const std::uint8_t> bytes, std::size_t offset) {
    std::uint64_t value = 0;
    for (std::size_t i = 0; i < 8; ++i)
        value = (value << 8U) | bytes[offset + i];
    return value;
}
} // namespace

std::vector<std::uint8_t> FrameCodec::encode(const Message& message, std::size_t maxPayloadSize) {
    if (!isValidType(static_cast<std::uint16_t>(message.type)))
        throw ProtocolError("IPC message type is invalid");
    if (message.payload.size() > maxPayloadSize ||
        message.payload.size() > static_cast<std::size_t>(MaximumWirePayload))
        throw ProtocolError("IPC payload exceeds configured limit");

    std::vector<std::uint8_t> frame(HeaderSize + message.payload.size(), 0);
    for (std::size_t i = 0; i < 4; ++i) frame[i] = Magic[i];
    writeU16(frame, 4, ProtocolVersion);
    writeU16(frame, 6, static_cast<std::uint16_t>(message.type));
    writeU64(frame, 8, message.requestId);
    writeU32(frame, 16, static_cast<std::uint32_t>(message.payload.size()));
    for (std::size_t i = 0; i < message.payload.size(); ++i)
        frame[HeaderSize + i] = message.payload[i];
    return frame;
}

Message FrameCodec::decode(std::span<const std::uint8_t> frame, std::size_t maxPayloadSize) {
    if (frame.size() < HeaderSize) throw ProtocolError("IPC frame is shorter than its header");
    for (std::size_t i = 0; i < 4; ++i)
        if (frame[i] != Magic[i]) throw ProtocolError("IPC frame magic is invalid");
    if (readU16(frame, 4) != ProtocolVersion)
        throw ProtocolError("IPC protocol version is not supported");

    const std::uint16_t rawType = readU16(frame, 6);
    if (!isValidType(rawType)) throw ProtocolError("IPC message type is invalid");

    const std::uint32_t payloadSize = readU32(frame, 16);
    if (static_cast<std::uint64_t>(payloadSize) > static_cast<std::uint64_t>(maxPayloadSize))
        throw ProtocolError("IPC payload exceeds configured limit");
    if (static_cast<std::size_t>(payloadSize) != frame.size() - HeaderSize)
        throw ProtocolError("IPC frame length does not match its payload size");

    Message message;
    message.type = static_cast<MessageType>(rawType);
    message.requestId = readU64(frame, 8);
    message.payload.assign(frame.begin() + static_cast<std::ptrdiff_t>(HeaderSize), frame.end());
    return message;
}
} // namespace nexora::ipc
