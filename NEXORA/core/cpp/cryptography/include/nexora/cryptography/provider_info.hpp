#pragma once
#include <string_view>
namespace nexora::security::cryptography {
/** Descriptive metadata; not an audit, attestation, or proof of trust. */
struct ProviderInfo final {
    std::string_view id;
    std::string_view displayName;
    std::string_view version;
};
} // namespace nexora::security::cryptography
