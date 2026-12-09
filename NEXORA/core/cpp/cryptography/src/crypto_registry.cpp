#include <nexora/cryptography/crypto_registry.hpp>
#include <algorithm>
#include <utility>
namespace nexora::security::cryptography {
runtime::Result<bool> CryptoRegistry::registerProvider(std::shared_ptr<CryptoProvider> provider) {
    if (!provider) return runtime::Result<bool>::failure(runtime::makeError(
        runtime::ErrorCode::SecurityViolation, runtime::ErrorCategory::Security,
        runtime::ErrorSeverity::Error, "Cannot register a null cryptography provider."));
    const auto& info = provider->info();
    if (info.id.empty() || info.displayName.empty() || info.version.empty())
        return runtime::Result<bool>::failure(runtime::makeError(
            runtime::ErrorCode::ConfigurationInvalid, runtime::ErrorCategory::Security,
            runtime::ErrorSeverity::Error, "Cryptography provider metadata must not be empty."));
    std::lock_guard<std::mutex> lock(mutex_);
    const auto duplicate = std::find_if(providers_.begin(), providers_.end(),
        [&info](const auto& current) { return current->info().id == info.id; });
    if (duplicate != providers_.end())
        return runtime::Result<bool>::failure(runtime::makeError(
            runtime::ErrorCode::ModuleAlreadyLoaded, runtime::ErrorCategory::Security,
            runtime::ErrorSeverity::Error, "Cryptography provider identifier is already registered."));
    providers_.push_back(std::move(provider));
    return runtime::Result<bool>::success(true);
}
std::vector<std::shared_ptr<const CryptoProvider>>
CryptoRegistry::providersFor(Algorithm algorithm) const {
    std::vector<std::shared_ptr<const CryptoProvider>> matches;
    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto& provider : providers_)
        if (provider->supports(algorithm)) matches.emplace_back(provider);
    return matches;
}
std::size_t CryptoRegistry::providerCount() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return providers_.size();
}
} // namespace nexora::security::cryptography
