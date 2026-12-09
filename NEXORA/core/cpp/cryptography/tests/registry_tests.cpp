#include <nexora/cryptography/crypto_registry.hpp>
#include <cassert>
#include <iostream>
#include <memory>
namespace {
class TestProvider final : public nexora::security::cryptography::CryptoProvider {
public:
 explicit TestProvider(std::string_view id) : info_{id, "Test-only provider", "0.0-test"} {}
 [[nodiscard]] const nexora::security::cryptography::ProviderInfo& info() const noexcept override { return info_; }
 [[nodiscard]] bool supports(nexora::security::cryptography::Algorithm a) const noexcept override {
  return a == nexora::security::cryptography::Algorithm::MlKem768;
 }
private:
 nexora::security::cryptography::ProviderInfo info_;
};
}
int main() {
 using namespace nexora::security::cryptography;
 CryptoRegistry registry;
 assert(registry.providerCount() == 0U);
 assert(registry.registerProvider(std::make_shared<TestProvider>("test.provider")).hasValue());
 assert(registry.providerCount() == 1U);
 assert(registry.providersFor(Algorithm::MlKem768).size() == 1U);
 assert(registry.providersFor(Algorithm::MlDsa65).empty());
 const auto duplicate = registry.registerProvider(std::make_shared<TestProvider>("test.provider"));
 assert(duplicate.hasError());
 assert(duplicate.error().code == nexora::runtime::ErrorCode::ModuleAlreadyLoaded);
 assert(registry.registerProvider(nullptr).hasError());
 std::cout << "Cryptography registry tests passed.\n";
 return 0;
}
