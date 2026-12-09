#pragma once
#include <nexora/runtime/result.hpp>
namespace nexora::security::cryptography {
enum class KeyEstablishmentProfile { HybridX25519MlKem768, ClassicalX25519 };
/** Hybrid is the default; classical-only compatibility requires explicit opt-in. */
struct CryptoPolicy final {
    bool requireHybridKeyEstablishment{true};
    bool allowClassicalOnlyCompatibility{false};
    [[nodiscard]] runtime::Result<bool> validate(KeyEstablishmentProfile profile) const {
        if (profile == KeyEstablishmentProfile::HybridX25519MlKem768)
            return runtime::Result<bool>::success(true);
        if (!requireHybridKeyEstablishment && allowClassicalOnlyCompatibility)
            return runtime::Result<bool>::success(true);
        return runtime::Result<bool>::failure(runtime::makeError(
            runtime::ErrorCode::SecurityViolation,
            runtime::ErrorCategory::Security,
            runtime::ErrorSeverity::Error,
            "Classical-only key establishment is not permitted by policy."
        ));
    }
};
} // namespace nexora::security::cryptography
