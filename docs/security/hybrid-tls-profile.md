# NEXORA Strict Hybrid TLS Profile

## Required profile

- TLS 1.3 only.
- Key exchange group: `X25519MLKEM768`, using OpenSSL's standardized hybrid group. NEXORA does not combine KEM and X25519 shared secrets itself.
- TLS authentication signature scheme: `mldsa65` (ML-DSA-65) only.
- TLS early data (0-RTT) is disabled.
- TLS renegotiation is disabled.
- The profile fails closed if the provider cannot configure either the hybrid group or ML-DSA-65 authentication.

## Peer identity

The profile configures protocol and algorithm negotiation; it does not create a trust policy. Applications must configure trusted roots, certificate-chain validation, hostname verification, and revocation policy before connecting. A successful handshake must be checked for the expected negotiated group and peer identity.

## Downgrade behavior

A peer that offers only classical key exchange, classical certificate authentication, or TLS 1.2 must fail under this strict profile. There is no automatic fallback to X25519-only, RSA/ECDSA-only authentication, or older TLS versions.

Any future compatibility mode must be a separate explicit policy, show the weaker profile to the user, be scoped to a destination, and emit an audit event. It must never be silently selected by negotiation failure.

## Verification

The end-to-end test completes a client/server handshake using an ML-DSA-65 certificate and the X25519MLKEM768 group. It also verifies trusted certificate acceptance, hostname mismatch rejection, untrusted certificate rejection, classical-only key-exchange rejection, classical-only signature rejection, and TLS 1.2 downgrade rejection.

This test demonstrates the selected OpenSSL build's local interoperability. It is not a claim of browser/public-PKI compatibility or formal certification.
