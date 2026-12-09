#pragma once
#include <nexora/cryptography/algorithm.hpp>
#include <nexora/cryptography/provider_info.hpp>
namespace nexora::security::cryptography {
/** Capability discovery only; implementations must delegate crypto to vetted libraries. */
class CryptoProvider {
public:
    virtual ~CryptoProvider() = default;
    [[nodiscard]] virtual const ProviderInfo& info() const noexcept = 0;
    [[nodiscard]] virtual bool supports(Algorithm algorithm) const noexcept = 0;
};
} // namespace nexora::security::cryptography
