#pragma once
#include <cstdint>
#include <string_view>
#include <vector>
#include <nexora/cryptography/key_metadata.hpp>
#include <nexora/runtime/result.hpp>
namespace nexora::security::cryptography {
/**
 * Platform adapters protect private key bytes using OS vault/TPM facilities.
 * A successful erase must securely destroy secret material while retaining a
 * durable tombstone for the key ID. Stores must reject future writes using a
 * retired ID, including after process restart. load() must not return retired
 * secret material. Boolean results are true only when the operation completed.
 */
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
