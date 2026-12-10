# NEXORA Hybrid TLS Profile

## Required profile
- TLS 1.3 only for the hybrid profile.
- Key exchange group: `X25519MLKEM768`, as implemented by the selected OpenSSL provider.
- Use OpenSSL's TLS implementation and standardized group negotiation. NEXORA does not combine KEM and X25519 shared secrets.
- No automatic fallback to X25519-only or older TLS versions.

## Failure behavior
If the provider or peer cannot negotiate the required group, the connection fails under the strict profile. A future compatibility mode must be a separate explicit policy, show the weaker profile to the user, be scoped to a destination, and emit an audit event. It must never be silently selected by negotiation failure.

## Verification
A successful configuration call only proves that the local TLS context accepted the group configuration. It does not prove that a peer negotiated that group. Release tests must complete a client/server handshake, inspect the negotiated group, and include a peer that lacks hybrid support to prove strict failure.

## Certificate signatures
Hybrid key establishment does not automatically make certificate authentication post-quantum. Certificate signature algorithms and trust-chain migration require a separate design and interoperability plan.
