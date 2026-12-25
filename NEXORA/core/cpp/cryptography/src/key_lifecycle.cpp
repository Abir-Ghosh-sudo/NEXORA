#include <nexora/cryptography/key_lifecycle.hpp>
#include <utility>
#include <mutex>
#include <cstddef>
namespace nexora::security::cryptography {
namespace {
runtime::Error keyError(runtime::ErrorCode code, std::string_view message) {
 return runtime::makeError(code,runtime::ErrorCategory::Security,
  runtime::ErrorSeverity::Error,message);
}
bool validPurpose(KeyPurpose purpose) noexcept {
 switch(purpose) {
  case KeyPurpose::KeyEncapsulation:
  case KeyPurpose::Signing:
  case KeyPurpose::DataEncryption:
   return true;
 }
 return false;
}
void emitAudit(const KeyAuditSink& audit, KeyAuditEvent event,
               std::string_view keyId) noexcept {
 if (!audit) return;
 try {
  audit(event, keyId);
 } catch (...) {
  // Audit observers must not change the result of a key-store transaction.
 }
}
bool validIdentifier(std::string_view value,std::size_t maximum,
                     bool allowColon=false) noexcept {
 if(value.empty() || value.size()>maximum) return false;
 const auto isAlphaNumeric=[](unsigned char character) noexcept {
  return (character>='a'&&character<='z') ||
   (character>='A'&&character<='Z') ||
   (character>='0'&&character<='9');
 };
 if(!isAlphaNumeric(static_cast<unsigned char>(value.front())) ||
    !isAlphaNumeric(static_cast<unsigned char>(value.back()))) return false;
 for(const char rawCharacter:value) {
  const auto character=static_cast<unsigned char>(rawCharacter);
  if(!isAlphaNumeric(character) && character!='-' && character!='_' &&
     character!='.' && !(allowColon&&character==':')) return false;
 }
 return true;
}
}
runtime::Result<bool> KeyLifecycleManager::create(
 const KeyMetadata& metadata,const std::vector<std::uint8_t>& blob) {
 std::lock_guard<std::recursive_mutex> lock(mutex_);
 if(!validIdentifier(metadata.id,128U,true) ||
    !validIdentifier(metadata.algorithm,64U) || !validPurpose(metadata.purpose) ||
    metadata.state!=KeyState::Active || blob.empty() ||
    metadata.generation==0U ||
    (metadata.expiresAtUnix!=0U && metadata.expiresAtUnix<=metadata.createdAtUnix))
  return runtime::Result<bool>::failure(keyError(runtime::ErrorCode::ConfigurationInvalid,
   "Invalid key metadata or protected key blob."));
 auto stored=store_.store(metadata,blob);
 if(!stored) return stored;
 if(!stored.value())
  return runtime::Result<bool>::failure(keyError(runtime::ErrorCode::SecurityViolation,
   "Key store declined to persist the key."));
 emitAudit(audit_, KeyAuditEvent::Stored,metadata.id);
 return runtime::Result<bool>::success(true);
}
runtime::Result<bool> KeyLifecycleManager::rotate(
 const KeyMetadata& oldKey,const KeyMetadata& replacement,
 const std::vector<std::uint8_t>& blob) {
 std::lock_guard<std::recursive_mutex> lock(mutex_);
 if(!validIdentifier(oldKey.id,128U,true) || !validPurpose(oldKey.purpose) ||
    oldKey.state!=KeyState::Active ||
    !validIdentifier(replacement.id,128U,true) || oldKey.id==replacement.id ||
    replacement.generation<=oldKey.generation ||
    replacement.purpose!=oldKey.purpose ||
    replacement.state!=KeyState::Active || blob.empty())
  return runtime::Result<bool>::failure(keyError(runtime::ErrorCode::ConfigurationInvalid,
   "Invalid key rotation metadata."));
 emitAudit(audit_, KeyAuditEvent::RotationStarted,oldKey.id);
 auto created=create(replacement,blob);
 if(!created) return created;
 auto revoked=revoke(oldKey);
 if(!revoked) {
  auto rollback=store_.erase(replacement.id);
  if(!rollback) {
   emitAudit(audit_, KeyAuditEvent::RotationRollbackFailed,replacement.id);
   return rollback;
  }
  if(!rollback.value()) {
   emitAudit(audit_, KeyAuditEvent::RotationRollbackFailed,replacement.id);
   return runtime::Result<bool>::failure(keyError(runtime::ErrorCode::SecurityViolation,
    "Key rotation failed and rollback did not remove the replacement key."));
  }
  emitAudit(audit_, KeyAuditEvent::RotationRolledBack,replacement.id);
  return revoked;
 }
 emitAudit(audit_, KeyAuditEvent::RotationCompleted,replacement.id);
 return runtime::Result<bool>::success(true);
}
runtime::Result<bool> KeyLifecycleManager::revoke(const KeyMetadata& metadata) {
 std::lock_guard<std::recursive_mutex> lock(mutex_);
 if(!validIdentifier(metadata.id,128U,true) || !validPurpose(metadata.purpose) ||
    (metadata.state!=KeyState::Active && metadata.state!=KeyState::Rotating))
  return runtime::Result<bool>::failure(keyError(runtime::ErrorCode::ConfigurationInvalid,
   "Invalid key revocation request."));
 auto erased=store_.erase(metadata.id);
 if(!erased) return erased;
 if(!erased.value())
  return runtime::Result<bool>::failure(keyError(runtime::ErrorCode::SecurityViolation,
   "Key store declined to erase the key."));
 emitAudit(audit_, KeyAuditEvent::Revoked,metadata.id);
 return runtime::Result<bool>::success(true);
}
runtime::Result<bool> KeyLifecycleManager::destroy(const KeyMetadata& metadata) {
 std::lock_guard<std::recursive_mutex> lock(mutex_);
 auto result=revoke(metadata);
 if(result) emitAudit(audit_, KeyAuditEvent::Destroyed,metadata.id);
 return result;
}
} // namespace nexora::security::cryptography
