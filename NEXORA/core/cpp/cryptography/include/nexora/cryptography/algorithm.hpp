#pragma once

#include <cstdint>
#include <string_view>

namespace nexora::security::cryptography {

enum class Algorithm : std::uint8_t {
    X25519,
    MlKem768,
    MlDsa65,
    SlhDsa,
    Aes256Gcm,
    HkdfSha384
};

enum class AlgorithmPurpose : std::uint8_t {
    KeyEstablishment,
    DigitalSignature,
    AuthenticatedEncryption,
    KeyDerivation
};

[[nodiscard]]
constexpr AlgorithmPurpose purposeOf(Algorithm algorithm) noexcept {
    switch (algorithm) {
        case Algorithm::X25519:
        case Algorithm::MlKem768:
            return AlgorithmPurpose::KeyEstablishment;
        case Algorithm::MlDsa65:
        case Algorithm::SlhDsa:
            return AlgorithmPurpose::DigitalSignature;
        case Algorithm::Aes256Gcm:
            return AlgorithmPurpose::AuthenticatedEncryption;
        case Algorithm::HkdfSha384:
            return AlgorithmPurpose::KeyDerivation;
    }
    return AlgorithmPurpose::KeyEstablishment;
}

[[nodiscard]]
constexpr std::string_view algorithmName(Algorithm algorithm) noexcept {
    switch (algorithm) {
        case Algorithm::X25519: return "X25519";
        case Algorithm::MlKem768: return "ML-KEM-768";
        case Algorithm::MlDsa65: return "ML-DSA-65";
        case Algorithm::SlhDsa: return "SLH-DSA";
        case Algorithm::Aes256Gcm: return "AES-256-GCM";
        case Algorithm::HkdfSha384: return "HKDF-SHA-384";
    }
    return "Unknown";
}

} // namespace nexora::security::cryptography
