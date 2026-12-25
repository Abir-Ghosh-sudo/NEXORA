#include <nexora/cryptography/key_lifecycle.hpp>
#include <algorithm>
#include <atomic>
#include <functional>
#include <cassert>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <stdexcept>
#include <thread>
namespace {
using namespace nexora::security::cryptography;
class FakeStore final : public KeyStore {
public:
 nexora::runtime::Result<bool> store(const KeyMetadata& metadata,
  const std::vector<std::uint8_t>& blob) override {
  if(blob.empty() || entries.contains(metadata.id) ||
     retiredIds.contains(metadata.id)) return failure();
  if(falseStoreIds.contains(metadata.id)) return nexora::runtime::Result<bool>::success(false);
  entries.emplace(metadata.id,blob);
  return nexora::runtime::Result<bool>::success(true);
 }
 nexora::runtime::Result<std::vector<std::uint8_t>> load(std::string_view id) override {
  auto it=entries.find(std::string(id));
  if(it==entries.end()) return nexora::runtime::Result<std::vector<std::uint8_t>>::failure(
   nexora::runtime::makeError(nexora::runtime::ErrorCode::ResourceUnavailable,
    nexora::runtime::ErrorCategory::Security,nexora::runtime::ErrorSeverity::Error,"missing"));
  return nexora::runtime::Result<std::vector<std::uint8_t>>::success(it->second);
 }
 nexora::runtime::Result<bool> erase(std::string_view id) override {
  const std::string key(id);
  if(falseEraseIds.contains(key)) return nexora::runtime::Result<bool>::success(false);
  if(failEraseIds.contains(key) || entries.erase(key)==0U) return failure();
  retiredIds.insert(key);
  return nexora::runtime::Result<bool>::success(true);
 }
 static nexora::runtime::Result<bool> failure() {
  return nexora::runtime::Result<bool>::failure(nexora::runtime::makeError(
   nexora::runtime::ErrorCode::SecurityViolation,nexora::runtime::ErrorCategory::Security,
   nexora::runtime::ErrorSeverity::Error,"fake store failure"));
 }
 std::map<std::string,std::vector<std::uint8_t>> entries;
 std::set<std::string> failEraseIds;
 std::set<std::string> falseStoreIds;
 std::set<std::string> falseEraseIds;
 std::set<std::string> retiredIds;
};
}
int main() {
 using namespace nexora::security::cryptography;

 // Algorithm identifiers are owned, not borrowed from caller storage.
 std::string temporaryAlgorithm = "ML-KEM-768";
 const KeyMetadata ownedAlgorithm{
  "owned-algorithm", KeyPurpose::KeyEncapsulation, KeyState::Active,
  1, 0, 1, temporaryAlgorithm};
 temporaryAlgorithm.assign("overwritten");
 assert(ownedAlgorithm.algorithm == "ML-KEM-768");
 FakeStore store;
 std::vector<KeyAuditEvent> events;
 KeyLifecycleManager manager(store,[&](KeyAuditEvent event,std::string_view){events.push_back(event);});
 const KeyMetadata first{"k1",KeyPurpose::Signing,KeyState::Active,1,100,1,"ML-DSA-65"};
 const KeyMetadata second{"k2",KeyPurpose::Signing,KeyState::Active,2,200,2,"ML-DSA-65"};

 // Creation validation, persistence, duplicate protection and retrieval.
 assert(manager.create(first,{1,2,3}).hasValue());
 assert(manager.create(first,{4,5,6}).hasError());
 assert(store.load("k1").hasValue());
 assert(manager.create(KeyMetadata{"",KeyPurpose::Signing,KeyState::Active,1,0,1,"ML-DSA-65"},{1}).hasError());
 assert(manager.create(KeyMetadata{"bad-state",KeyPurpose::Signing,KeyState::Revoked,1,0,1,"ML-DSA-65"},{1}).hasError());
 assert(manager.create(KeyMetadata{"bad-generation",KeyPurpose::Signing,KeyState::Active,1,0,0,"ML-DSA-65"},{1}).hasError());
 assert(manager.create(KeyMetadata{"bad-expiry",KeyPurpose::Signing,KeyState::Active,10,10,1,"ML-DSA-65"},{1}).hasError());
 assert(manager.create(KeyMetadata{"bad-algorithm",KeyPurpose::Signing,KeyState::Active,1,0,1,""},{1}).hasError());
 assert(manager.create(KeyMetadata{"bad algorithm",KeyPurpose::Signing,KeyState::Active,1,0,1,"ML-DSA-65"},{1}).hasError());
 assert(manager.create(KeyMetadata{"bad-expiry-order",KeyPurpose::Signing,KeyState::Active,10,9,1,"ML-DSA-65"},{1}).hasError());
 assert(manager.create(KeyMetadata{"bad-long-algorithm",KeyPurpose::Signing,KeyState::Active,1,0,1,std::string(65,'A')},{1}).hasError());
 assert(manager.create(KeyMetadata{"bad-leading-algorithm",KeyPurpose::Signing,KeyState::Active,1,0,1,"-ML-DSA-65"},{1}).hasError());
 const KeyMetadata maximumId{
  std::string(128,'a'),KeyPurpose::Signing,KeyState::Active,1,0,1,"ML-DSA-65"};
 assert(manager.create(maximumId,{1,2,3}).hasValue());
 assert(manager.revoke(maximumId).hasValue());
 assert(manager.create(KeyMetadata{".",KeyPurpose::Signing,KeyState::Active,1,0,1,"ML-DSA-65"},{1}).hasError());
 assert(manager.create(KeyMetadata{"-leading",KeyPurpose::Signing,KeyState::Active,1,0,1,"ML-DSA-65"},{1}).hasError());
 assert(manager.create(KeyMetadata{"trailing-",KeyPurpose::Signing,KeyState::Active,1,0,1,"ML-DSA-65"},{1}).hasError());
 assert(manager.create(KeyMetadata{"bad/id",KeyPurpose::Signing,KeyState::Active,1,0,1,"ML-DSA-65"},{1}).hasError());
 assert(manager.create(KeyMetadata{"bad-purpose",static_cast<KeyPurpose>(255),KeyState::Active,1,0,1,"ML-DSA-65"},{1}).hasError());
 assert(manager.create(KeyMetadata{std::string(129,'a'),KeyPurpose::Signing,KeyState::Active,1,0,1,"ML-DSA-65"},{1}).hasError());
 assert(manager.create(KeyMetadata{"empty-blob",KeyPurpose::Signing,KeyState::Active,1,0,1,"ML-DSA-65"},{}).hasError());

 // A successful Result carrying false is not a successful persistence operation.
 FakeStore declinedStore;
 declinedStore.falseStoreIds.insert("declined");
 KeyLifecycleManager declinedManager(declinedStore);
 const KeyMetadata declined{"declined",KeyPurpose::Signing,KeyState::Active,1,0,1,"ML-DSA-65"};
 assert(declinedManager.create(declined,{1}).hasError());
 assert(declinedStore.entries.empty());

 // Rotation rejects invalid transitions and commits the replacement atomically.
 auto sameId=first; sameId.generation=2;
 assert(manager.rotate(first,sameId,{7}).hasError());
 auto stale=second; stale.generation=1;
 assert(manager.rotate(first,stale,{7}).hasError());
 auto wrongPurpose=second; wrongPurpose.purpose=KeyPurpose::DataEncryption;
 assert(manager.rotate(first,wrongPurpose,{7}).hasError());
 auto inactiveOld=first; inactiveOld.state=KeyState::Revoked;
 assert(manager.rotate(inactiveOld,second,{7}).hasError());
 assert(manager.rotate(first,second,{4,5,6}).hasValue());
 assert(!store.entries.contains("k1") && store.entries.contains("k2"));
 assert(store.retiredIds.contains("k1"));
 assert(manager.create(first,{1,2,3}).hasError());
 assert(store.load("k2").hasValue());

 // A store that declines deletion must not be reported as a successful revoke.
 FakeStore eraseDeclinedStore;
 KeyLifecycleManager eraseDeclinedManager(eraseDeclinedStore);
 assert(eraseDeclinedManager.create(first,{3,4}).hasValue());
 eraseDeclinedStore.falseEraseIds.insert("k1");
 assert(eraseDeclinedManager.revoke(first).hasError());
 assert(eraseDeclinedStore.entries.contains("k1"));
 assert(!eraseDeclinedStore.retiredIds.contains("k1"));
 eraseDeclinedStore.falseEraseIds.clear();
 assert(eraseDeclinedManager.revoke(first).hasValue());
 assert(eraseDeclinedStore.retiredIds.contains("k1"));

 // Revocation and destruction are idempotency-safe and auditable.
 assert(manager.revoke(second).hasValue());
 assert(store.entries.empty());
 assert(store.retiredIds.contains("k2"));
 assert(manager.create(second,{1,2,3}).hasError());
 KeyLifecycleManager restartedManager(store);
 assert(restartedManager.create(second,{1,2,3}).hasError());
 assert(manager.revoke(second).hasError());
 const KeyMetadata third{"k3",KeyPurpose::KeyEncapsulation,KeyState::Active,3,0,1,"ML-KEM-768"};
 assert(manager.create(third,{8,9}).hasValue());
 assert(manager.destroy(third).hasValue());
 assert(store.entries.empty());
 assert(manager.destroy(third).hasError());
 assert(std::find(events.begin(),events.end(),KeyAuditEvent::RotationCompleted)!=events.end());
 assert(std::find(events.begin(),events.end(),KeyAuditEvent::Destroyed)!=events.end());
 const auto rotationStarted=std::find(
  events.begin(),events.end(),KeyAuditEvent::RotationStarted);
 assert(rotationStarted!=events.end());
 const auto replacementStored=std::find(
  rotationStarted+1,events.end(),KeyAuditEvent::Stored);
 assert(replacementStored!=events.end());
 const auto oldKeyRevoked=std::find(
  replacementStored+1,events.end(),KeyAuditEvent::Revoked);
 assert(oldKeyRevoked!=events.end());
 const auto rotationCompleted=std::find(
  oldKeyRevoked+1,events.end(),KeyAuditEvent::RotationCompleted);
 assert(rotationCompleted!=events.end());

 // If retiring the old key fails, the newly written key is rolled back.
 FakeStore failingStore;
 std::vector<KeyAuditEvent> failedRotationEvents;
 KeyLifecycleManager failingManager(failingStore,[&](KeyAuditEvent event,std::string_view) {
  failedRotationEvents.push_back(event);
 });
 assert(failingManager.create(first,{7,8}).hasValue());
 failingStore.failEraseIds.insert("k1");
 assert(failingManager.rotate(first,second,{9,10}).hasError());
 assert(failingStore.entries.contains("k1"));
 assert(!failingStore.entries.contains("k2"));
 assert(failingStore.retiredIds.contains("k2"));
 assert(failingManager.create(second,{1,2,3}).hasError());
 assert(std::find(failedRotationEvents.begin(),failedRotationEvents.end(),
  KeyAuditEvent::RotationRolledBack)!=failedRotationEvents.end());

 // Audit callbacks are observers: exceptions must not interrupt key transactions.
 FakeStore throwingAuditStore;
 KeyLifecycleManager throwingAuditManager(throwingAuditStore,
  [](KeyAuditEvent, std::string_view) { throw std::runtime_error("audit sink failed"); });
 assert(throwingAuditManager.create(first,{1,2,3}).hasValue());
 assert(throwingAuditStore.entries.contains("k1"));
 assert(throwingAuditManager.rotate(first,second,{4,5,6}).hasValue());
 assert(!throwingAuditStore.entries.contains("k1"));
 assert(throwingAuditStore.entries.contains("k2"));
 assert(throwingAuditManager.revoke(second).hasValue());
 assert(throwingAuditStore.entries.empty());

 // Concurrent creation of one key identifier is serialized: exactly one wins.
 FakeStore concurrentStore;
 KeyLifecycleManager concurrentManager(concurrentStore);
 const KeyMetadata concurrentKey{
  "concurrent",KeyPurpose::Signing,KeyState::Active,1,0,1,"ML-DSA-65"};
 std::atomic<unsigned int> concurrentSuccesses{0U};
 auto createConcurrently=[&] {
  if(concurrentManager.create(concurrentKey,{1,2,3}).hasValue())
   concurrentSuccesses.fetch_add(1U);
 };
 std::thread firstCreator(createConcurrently);
 std::thread secondCreator(createConcurrently);
 firstCreator.join();
 secondCreator.join();
 assert(concurrentSuccesses.load()==1U);
 assert(concurrentStore.entries.size()==1U);

 // Concurrent rotations from the same generation cannot both commit.
 FakeStore concurrentRotationStore;
 KeyLifecycleManager concurrentRotationManager(concurrentRotationStore);
 assert(concurrentRotationManager.create(first,{1,2,3}).hasValue());
 const KeyMetadata concurrentReplacementA{
  "rotation-a",KeyPurpose::Signing,KeyState::Active,2,0,2,"ML-DSA-65"};
 const KeyMetadata concurrentReplacementB{
  "rotation-b",KeyPurpose::Signing,KeyState::Active,2,0,2,"ML-DSA-65"};
 std::atomic<unsigned int> rotationSuccesses{0U};
 auto rotateConcurrently=[&](const KeyMetadata& replacement) {
  if(concurrentRotationManager.rotate(first,replacement,{4,5,6}).hasValue())
   rotationSuccesses.fetch_add(1U);
 };
 std::thread firstRotation(rotateConcurrently,std::cref(concurrentReplacementA));
 std::thread secondRotation(rotateConcurrently,std::cref(concurrentReplacementB));
 firstRotation.join();
 secondRotation.join();
 assert(rotationSuccesses.load()==1U);
 assert(concurrentRotationStore.entries.size()==1U);
 assert(concurrentRotationStore.entries.contains("rotation-a") !=
        concurrentRotationStore.entries.contains("rotation-b"));

 // A failed rollback is surfaced instead of being silently ignored.
 FakeStore rollbackFailureStore;
 std::vector<KeyAuditEvent> rollbackFailureEvents;
 KeyLifecycleManager rollbackFailureManager(rollbackFailureStore,
  [&](KeyAuditEvent event,std::string_view) { rollbackFailureEvents.push_back(event); });
 assert(rollbackFailureManager.create(first,{7,8}).hasValue());
 rollbackFailureStore.failEraseIds.insert("k1");
 rollbackFailureStore.failEraseIds.insert("k2");
 assert(rollbackFailureManager.rotate(first,second,{9,10}).hasError());
 assert(rollbackFailureStore.entries.contains("k2"));
 assert(std::find(rollbackFailureEvents.begin(),rollbackFailureEvents.end(),
  KeyAuditEvent::RotationRollbackFailed)!=rollbackFailureEvents.end());

 std::cout<<"Key lifecycle validation, rotation, revocation and rollback tests passed.\n";
 return 0;
}
