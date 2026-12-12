# Cryptography Engine Gap Audit

Audit baseline: repository tree at `main`, commit `35300a45f6237c93c66ce601928406ec29e9949f`.
Audit scope: `NEXORA/core/cpp/cryptography`, its CMake integration, provider CI, and security documentation.

This is an implementation gap register, not a certification or independent security audit.

## Existing implementation retained

- Provider-neutral algorithm, policy, registry, provider-info, key metadata, key-store, and key-lifecycle abstractions.
- Optional OpenSSL 3.5.10 provider build with runtime version gating and capability probes.
- ML-KEM-768 key generation, encapsulation, and decapsulation through EVP.
- ML-DSA-65 key generation, signing, and verification through EVP.
- TLS 1.3 strict hybrid profile using X25519MLKEM768 and ML-DSA-65 authentication, with handshake negative tests.
- Move-only secret byte container using OpenSSL cleansing.
- Key lifecycle create/rotate/revoke/destroy logic and in-memory test store.
- NIST/ACVP sample KAT source files for ML-KEM and ML-DSA.
- Dedicated PQC CI workflow, provider matrix, ADRs, and threat model.

These components must be extended and tested, not recreated.

## Confirmed gaps from source inspection

1. **No public AEAD operation API.** AES-256-GCM is only capability-probed. There is no encrypt/decrypt interface, nonce policy, AAD handling, tag validation API, or negative test suite.
2. **No public HKDF API.** HKDF and SHA-384 are only capability-probed. No extract/expand wrapper or test vectors are wired into the public module.
3. **No hybrid key-agreement composition API.** ML-KEM-768 exists and X25519 is probed, but a provider-neutral combiner that binds both shared secrets to a transcript/context and derives a final key is absent.
4. **No production key-store adapter.** The interface documents OS vault/TPM expectations, but no Windows DPAPI/CNG, Linux Secret Service, macOS Keychain, or TPM adapter is present in the module tree.
5. **Key lifecycle durability is delegated but not implemented.** There is no persistent tombstone/anti-resurrection store, load/use path in the lifecycle manager, or crash-recovery protocol for rotation.
6. **No private-key serialization/import/export policy layer.** Current KEM/signature APIs return raw EVP key handles; there is no documented encrypted-at-rest format or controlled import/export boundary.
7. **Provider loading policy is incomplete.** The OpenSSL provider currently loads the default provider by name, but does not enforce an explicit provider search path/property query or expose a fail-closed initialization result. A constructed provider can exist with a null provider handle.
8. **Capability probes are not operational self-tests.** Probes show algorithm availability but do not prove that keygen/operation works or that the loaded provider is the intended trusted module.
9. **TLS configuration is a mutating helper, not a complete client/server policy.** It does not itself configure certificate trust, hostname verification, identity selection, or application-level transcript binding; callers/tests must do these correctly.
10. **Secret-memory guarantees are limited.** `SecureBytes` cleanses its owned vector but does not lock pages, prevent copies made before construction, or guarantee compiler/allocator/platform-level non-retention. API documentation must state this precisely.
11. **KAT and CI coverage needs verification.** The KAT test sources and workflow exist, but no workflow run was inspected during this audit. The exact provenance/version of the vector files and whether all cases are consumed must be checked.
12. **Build integration remains optional and platform coverage is narrow.** The PQC workflow builds on Ubuntu; no verified Windows/MSVC or macOS provider build is recorded here.

## 40-commit execution rule

Use commits only for independently reviewable implementation, test, build, or documentation changes that close a confirmed gap above. Do not create empty commits, cosmetic-only commits, duplicate existing components, or claim production readiness from compile success alone.

Suggested work order:
- Provider initialization, configuration, and operational self-tests.
- SecureBytes contract and secret-handling tests.
- HKDF-SHA-384 API and official test vectors.
- AES-256-GCM API, nonce strategy, AAD, authentication-failure behavior, and tests.
- X25519 + ML-KEM-768 hybrid agreement and context/transcript-bound KDF.
- Key-store adapter contracts and platform-specific implementations with threat-model review.
- Durable key lifecycle, tombstones, atomic rotation, recovery, and concurrency tests.
- Key serialization/import/export controls.
- TLS policy boundaries, certificate verification examples, interoperability, and negative tests.
- CI provenance, vector provenance, sanitizer/platform matrix, SBOM and release gates.

## Explicit non-claims

- No FIPS validation or certification is claimed.
- No independent cryptographic audit is claimed.
- No OS vault, TPM, secure-page-locking, or production key persistence implementation is claimed until corresponding code and tests exist.
- Hybrid TLS tests do not by themselves establish application-level hybrid key derivation or secure application protocol design.
