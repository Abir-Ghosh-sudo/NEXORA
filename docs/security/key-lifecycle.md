# Cryptographic Key Lifecycle Contract

## Key material boundary

Callers provide a protected key blob to `KeyLifecycleManager`. Implementations of `KeyStore` persist that protected blob using an OS credential vault or TPM-backed facility where available. Plaintext private key bytes must not be written to ordinary application configuration, logs, or unprotected files.

The current repository provides the provider-neutral interface and a test fake. Production Linux Secret Service, Windows DPAPI, and TPM-backed adapters are not yet implemented; no platform vault integration is claimed.

## Identity and metadata

- Key IDs are bounded ASCII identifiers and must not contain path separators or control characters.
- Algorithm identifiers are owned strings, not borrowed views.
- Purpose, state, generation, and expiry metadata are validated before persistence.
- A rotation must retain the key purpose and strictly increase the generation.

## Lifecycle semantics

- Create persists a new active key.
- Rotate persists the replacement before retiring the old key. If retiring the old key fails, the replacement is rolled back. Rollback success and failure are separate audit events.
- Revoke and destroy securely erase secret material.
- A successful erase must retain a durable tombstone for the key ID. A key ID must never be reused, including after the manager process restarts.
- Stores must reject writes for tombstoned IDs and must not return secret material for them.

## Concurrency and audit

The lifecycle manager serializes create, rotate, revoke, and destroy operations within one process. Platform stores must also enforce atomic uniqueness and durable tombstone semantics across processes and restarts; an in-process mutex is not a substitute for backend transactions.

Audit events identify stored, rotation, rollback, revoke, and destroy transitions. Audit sinks should be durable and must not record protected key bytes or other secret material.

## Release requirements

A production backend must demonstrate:
- OS-vault/TPM protection and access-control behavior.
- Atomic create and tombstone enforcement across concurrent processes.
- Crash-safe rotation and rollback behavior.
- Secret erasure and recovery semantics.
- Platform-specific integration tests on supported operating systems.

Until those backends and tests exist, key lifecycle support is a foundation, not a production key vault.
