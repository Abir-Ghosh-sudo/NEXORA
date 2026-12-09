#pragma once
#include <cstddef>
#include <memory>
#include <mutex>
#include <vector>
#include <nexora/cryptography/crypto_provider.hpp>
#include <nexora/runtime/result.hpp>
namespace nexora::security::cryptography {
/** Provider registry; registration does not establish trust or execute crypto. */
class CryptoRegistry final {
public:
    [[nodiscard]] runtime::Result<bool> registerProvider(std::shared_ptr<CryptoProvider> provider);
    [[nodiscard]] std::vector<std::shared_ptr<const CryptoProvider>> providersFor(Algorithm algorithm) const;
    [[nodiscard]] std::size_t providerCount() const noexcept;
private:
    mutable std::mutex mutex_;
    std::vector<std::shared_ptr<CryptoProvider>> providers_;
};
} // namespace nexora::security::cryptography
