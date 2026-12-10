#include <nexora/cryptography/key_lifecycle.hpp>
#include <cassert>
#include <iostream>
#include <map>
namespace {
class FakeStore final : public nexora::security::cryptography::KeyStore {
public:
 nexora::runtime::Result<bool> store(const nexora::security::cryptography::KeyMetadata& m,
  const std::vector<std::uint8_t>& blob) override {
  if(blob.empty()) return failure();
  entries[m.id]=blob; return nexora::runtime::Result<bool>::success(true);
 }
 nexora::runtime::Result<std::vector<std::uint8_t>> load(std::string_view id) override {
  auto it=entries.find(std::string(id));
  if(it==entries.end()) return nexora::runtime::Result<std::vector<std::uint8_t>>::failure(
   nexora::runtime::makeError(nexora::runtime::ErrorCode::ResourceUnavailable,
    nexora::runtime::ErrorCategory::Security,nexora::runtime::ErrorSeverity::Error,"missing"));
  return nexora::runtime::Result<std::vector<std::uint8_t>>::success(it->second);
 }
 nexora::runtime::Result<bool> erase(std::string_view id) override {
  if(failErase) return failure();
  entries.erase(std::string(id)); return nexora::runtime::Result<bool>::success(true);
 }
 static nexora::runtime::Result<bool> failure() {
  return nexora::runtime::Result<bool>::failure(nexora::runtime::makeError(
   nexora::runtime::ErrorCode::SecurityViolation,nexora::runtime::ErrorCategory::Security,
   nexora::runtime::ErrorSeverity::Error,"fake store failure"));
 }
 std::map<std::string,std::vector<std::uint8_t>> entries;
 bool failErase{false};
};
}
int main() {
 using namespace nexora::security::cryptography;
 FakeStore store; std::vector<KeyAuditEvent> events;
 KeyLifecycleManager manager(store,[&](KeyAuditEvent e,std::string_view){events.push_back(e);});
 KeyMetadata first{"k1",KeyPurpose::Signing,KeyState::Active,1,100,1,"ML-DSA-65"};
 KeyMetadata second{"k2",KeyPurpose::Signing,KeyState::Active,2,200,2,"ML-DSA-65"};
 assert(manager.create(first,{1,2,3}).hasValue());
 assert(manager.rotate(first,second,{4,5,6}).hasValue());
 assert(store.entries.count("k1")==0U && store.entries.count("k2")==1U);
 assert(manager.revoke(second).hasValue());
 assert(store.entries.empty());
 assert(events.size()>=5U);
 assert(manager.create(first,{}).hasError());
 FakeStore failingStore;
 KeyLifecycleManager failingManager(failingStore);
 assert(failingManager.create(first,{7,8}).hasValue());
 failingStore.failErase=true;
 assert(failingManager.rotate(first,second,{9,10}).hasError());
 assert(failingStore.entries.count("k1")==1U);
 assert(failingStore.entries.count("k2")==0U);
 std::cout<<"Key lifecycle tests passed.\n";
 return 0;
}
