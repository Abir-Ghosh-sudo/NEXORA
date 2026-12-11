#pragma once
#include <cstdint>
#include <functional>
#include <mutex>
#include <string_view>
#include <utility>
#include <vector>
#include <nexora/cryptography/key_store.hpp>
namespace nexora::security::cryptography {
enum class KeyAuditEvent : std::uint8_t { Stored, RotationStarted, RotationCompleted, RotationRolledBack, RotationRollbackFailed, Revoked, Destroyed };
using KeyAuditSink = std::function<void(KeyAuditEvent, std::string_view)>;
class KeyLifecycleManager final {
public:
    explicit KeyLifecycleManager(KeyStore& store, KeyAuditSink audit = {})
        : store_(store), audit_(std::move(audit)) {}
    [[nodiscard]] runtime::Result<bool> create(
        const KeyMetadata& metadata, const std::vector<std::uint8_t>& protectedBlob);
    [[nodiscard]] runtime::Result<bool> rotate(
        const KeyMetadata& oldKey, const KeyMetadata& replacement,
        const std::vector<std::uint8_t>& protectedBlob);
    [[nodiscard]] runtime::Result<bool> revoke(const KeyMetadata& metadata);
    [[nodiscard]] runtime::Result<bool> destroy(const KeyMetadata& metadata);
private:
    KeyStore& store_;
    KeyAuditSink audit_;
    mutable std::recursive_mutex mutex_;
};
} // namespace nexora::security::cryptography
