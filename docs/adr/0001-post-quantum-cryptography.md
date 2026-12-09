# ADR-0001: Hybrid and Post-Quantum Cryptography

- **Status:** Accepted
- **Date:** 2026-12-10
- **Scope:** NEXORA security architecture and future cryptography implementation
- **Decision owners:** NEXORA project maintainers

## Context

NEXORA must protect network sessions, software updates, plugins, identities, and sensitive local data while remaining compatible with supported Windows and Linux environments. The architecture should prepare for cryptographically relevant quantum computers without inventing proprietary cryptographic primitives or silently weakening security when a provider lacks support.

Post-quantum algorithms are not a replacement for the rest of the security architecture. Identity, authorization, sandboxing, secure storage, protocol correctness, patching, and operational controls remain necessary.

## Decision

NEXORA adopts a **hybrid, crypto-agile cryptography architecture**. Classical and post-quantum mechanisms are combined where a protocol and a vetted implementation support the combination. Negotiation and policy must be authenticated and downgrade-resistant.

### Approved algorithm profile

| Purpose | Initial profile | Notes |
| --- | --- | --- |
| Hybrid key establishment | X25519 + ML-KEM-768 | Use a vetted, interoperable hybrid construction; do not concatenate or combine shared secrets ad hoc. |
| Post-quantum KEM | ML-KEM-768 | NIST FIPS 203. |
| Post-quantum signatures | ML-DSA-65 | NIST FIPS 204; use for package, plugin, and update signing after format and interoperability decisions. |
| Alternative signature family | SLH-DSA | NIST FIPS 205; retain as an alternative/independent algorithm family where operationally justified. |
| Symmetric authenticated encryption | AES-256-GCM | Enforce unique nonces per key and authenticated-data handling. |
| Key derivation | HKDF-SHA-384 | Derive purpose-separated keys from protocol-approved input key material. |

This table is the initial target profile, not a claim that these algorithms are already implemented or enabled in every NEXORA component.

### Protocol and provider requirements

1. Use established, maintained cryptographic libraries and protocol implementations with documented security review and supported platform builds.
2. Do not write or modify production cryptographic primitives in-house.
3. Do not design a proprietary key exchange, signature format, TLS extension, or hybrid combiner.
4. For network transport, use a maintained TLS implementation that supports the selected hybrid group. Do not bolt algorithms onto a custom TLS implementation.
5. If the platform/provider cannot negotiate the required hybrid profile, fail according to an explicit compatibility policy. Any classical-only compatibility mode must be opt-in, visible, scoped, and auditable; never silently downgrade.
6. Authenticate algorithm negotiation and bind the negotiated profile to the session transcript using the selected protocol's standard mechanism.
7. Keep algorithm identifiers, provider selection, key formats, and policy versioned so algorithms can be replaced without changing application-level APIs.

### Key management requirements

- Separate keys by purpose; never reuse a signing key as a key-establishment or data-encryption key.
- Prefer OS credential stores and hardware-backed key protection (such as TPM-backed facilities) when available.
- Define key generation, access control, rotation, revocation, backup/recovery, and destruction before production use.
- Do not write private keys, raw secrets, or sensitive key material to logs, telemetry, crash reports, prompts, or ordinary configuration files.
- Use authenticated encryption for stored sensitive data; define nonce management and associated-data conventions.
- Secret zeroization must use supported library/platform facilities and must not be described as guaranteed where the compiler or runtime cannot guarantee it.

## Consequences

### Positive

- Establishes a migration path toward post-quantum security while preserving interoperability where hybrid support exists.
- Keeps cryptographic implementation delegated to vetted providers.
- Makes algorithm migration and provider replacement an explicit architectural capability.
- Gives update, plugin, and package integrity a post-quantum signature target.

### Costs and limitations

- Hybrid handshakes and post-quantum signatures can increase message sizes, CPU use, memory use, and compatibility constraints.
- Provider support differs by operating system, library version, TLS stack, and peer; compatibility must be tested rather than assumed.
- Key lifecycle, trust roots, certificate/signature formats, and update verification need separate implementation design and review.
- This decision alone does not make NEXORA quantum-safe or secure.

## Implementation sequence

1. Add a provider-neutral C++ cryptography contract and typed errors without implementing primitives.
2. Select and pin an audited provider through a separate dependency review; verify its licensing, maintenance, platform support, and algorithm coverage.
3. Implement ML-KEM-768 and ML-DSA-65 adapters behind the contract, with known-answer tests and interoperability tests from authoritative test vectors.
4. Integrate hybrid key establishment through the chosen TLS/protocol provider; test downgrade behavior and peer compatibility.
5. Add OS-backed key storage, lifecycle operations, audit events, and secure failure behavior.
6. Integrate signature verification into package/plugin/update workflows only after canonical formats, trust roots, and rotation/revocation are specified.
7. Require security review and supported-platform CI before enabling features by default.

## Validation and acceptance criteria

- No production cryptographic primitive is implemented in NEXORA source.
- Provider and algorithm versions are pinned and recorded in the software bill of materials.
- Known-answer and negative tests cover malformed inputs, invalid keys, signature failures, and key/nonce misuse.
- Hybrid handshake interoperability and downgrade tests pass on supported platforms/providers.
- Secrets do not appear in logs, diagnostics, crash reports, or ordinary configuration.
- Unsupported algorithms fail closed unless a documented, user-visible compatibility policy explicitly permits a restricted fallback.
- Documentation distinguishes planned, implemented, and verified capabilities.

## Deferred decisions

The following require additional ADRs or implementation design before production integration:

- Cryptographic provider/library and exact supported versions.
- TLS implementation and supported hybrid group negotiation.
- Certificate and code-signing container formats.
- Package/plugin/update trust-root provisioning and rotation.
- OS credential-store and TPM integration per platform.
- Compatibility policy for peers without hybrid support.

## References

- NIST FIPS 203: Module-Lattice-Based Key-Encapsulation Mechanism (ML-KEM).
- NIST FIPS 204: Module-Lattice-Based Digital Signature Algorithm (ML-DSA).
- NIST FIPS 205: Stateless Hash-Based Digital Signature Standard (SLH-DSA).
- RFC 8446: The Transport Layer Security (TLS) Protocol Version 1.3.

