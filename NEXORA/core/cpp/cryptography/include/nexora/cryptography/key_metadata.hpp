#pragma once
#include <cstdint>
#include <string>
#include <string_view>
namespace nexora::security::cryptography {
enum class KeyPurpose : std::uint8_t { KeyEncapsulation, Signing, DataEncryption };
enum class KeyState : std::uint8_t { Active, Rotating, Revoked, Destroyed };
struct KeyMetadata final {
    std::string id;
    KeyPurpose purpose{KeyPurpose::KeyEncapsulation};
    KeyState state{KeyState::Active};
    std::uint64_t createdAtUnix{0};
    std::uint64_t expiresAtUnix{0};
    std::uint64_t generation{1};
    std::string_view algorithm;
};
} // namespace nexora::security::cryptography
