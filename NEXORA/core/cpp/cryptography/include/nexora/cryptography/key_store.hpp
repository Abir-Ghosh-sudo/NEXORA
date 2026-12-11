#pragma once
#include <cstdint>
#include <string_view>
#include <vector>
#include <nexora/cryptography/key_metadata.hpp>
#include <nexora/runtime/result.hpp>
namespace nexora::security::cryptography {
/** Platform adapters protect private key bytes using OS vault/TPM facilities.\n * Boolean results must be true only when the requested operation completed.\n */
class KeyStore {
public:
    virtual ~KeyStore() = default;
    [[nodiscard]] virtual runtime::Result<bool> store(
        const KeyMetadata& metadata, const std::vector<std::uint8_t>& protectedBlob) = 0;
    [[nodiscard]] virtual runtime::Result<std::vector<std::uint8_t>> load(
        std::string_view keyId) = 0;
    [[nodiscard]] virtual runtime::Result<bool> erase(std::string_view keyId) = 0;
};
} // namespace nexora::security::cryptography
