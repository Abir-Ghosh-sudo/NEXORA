# NEXORA Python API — 90-Commit Implementation Plan

## Rules
- All implementation commits target `main` directly.
- A commit must contain a coherent, reviewable change; the count is a delivery target, never a reason to split trivial edits.
- Each public API must have tests, documentation, explicit ownership/lifetime rules, and platform-aware behavior.
- Python callbacks must never be invoked from native worker threads without correct GIL acquisition and reference ownership.
- Configuration and runtime data remain local. No cloud services, API keys, telemetry, or network dependency are introduced.
- A feature is complete only after its native build and relevant tests pass in CI.

## Configuration API (commits 1–25)
1. Audit configuration headers, parser, serializer, manager, schema, watcher, and current tests.
2. Document the Python configuration API contract and supported value types.
3. Add native configuration C ABI design and opaque-handle ownership contract.
4. Add C ABI status codes and error-message retrieval.
5. Add C ABI manager create/destroy lifecycle.
6. Add C ABI conversion helpers for null and boolean values.
7. Add C ABI conversion helpers for integer and floating-point values.
8. Add C ABI conversion helpers for strings.
9. Add C ABI conversion helpers for arrays and objects.
10. Add C ABI key lookup and typed value access.
11. Add C ABI key set and remove operations.
12. Add C ABI key enumeration and count operations.
13. Add C ABI JSON parse/load entry point.
14. Add C ABI JSON serialize/save entry point.
15. Add C ABI schema field registration.
16. Add C ABI schema validation and required-field validation.
17. Add C ABI file load and save with explicit error propagation.
18. Add CPython native manager object and deterministic deallocation.
19. Add Python ConfigManager get/set/remove/contains/keys methods.
20. Add Python JSON load/save and path-like argument handling.
21. Add Python schema builder and validation result surface.
22. Add configuration unit tests for types, nested values, and invalid inputs.
23. Add configuration file tests for missing, malformed, and unwritable files.
24. Add configuration CMake registration and package exports.
25. Add configuration API reference and usage examples.

## Events API (commits 26–40)
26. Audit EventBus semantics, subscription IDs, exception behavior, and concurrency.
27. Define Python event payload contract and supported serialization types.
28. Add native event bridge with opaque subscription handles.
29. Add native event bridge registration and removal tests.
30. Add CPython event bus object lifecycle.
31. Add Python subscribe API with stable subscription tokens.
32. Add Python unsubscribe and idempotent close behavior.
33. Add Python publish API and payload validation.
34. Add callback reference ownership and GIL-safe dispatch.
35. Define callback exception policy and surface callback failures safely.
36. Add re-entrant publish and subscribe-during-dispatch tests.
37. Add unsubscribe-during-dispatch and bus-close tests.
38. Add concurrent publish/subscribe stress tests.
39. Register Events API tests in CMake/CI.
40. Document events API, callback threading, and lifecycle guarantees.

## Threading and Task API (commits 41–57)
41. Audit Thread and TaskScheduler contracts and edge cases.
42. Define Python thread cancellation and join semantics.
43. Add native thread handle API with opaque ownership.
44. Add native thread start/stop/join/status functions.
45. Add CPython Thread object lifecycle and state.
46. Add GIL-safe Python callable execution bridge.
47. Add cooperative cancellation token exposure.
48. Add exception capture and Python exception propagation.
49. Add Python join timeout and self-join protection.
50. Add native task scheduler handle and lifecycle API.
51. Add Python task submission and Future-compatible result surface.
52. Add task cancellation and shutdown modes.
53. Add synchronization primitives only where backed by the native threading layer.
54. Add thread lifecycle and cancellation tests.
55. Add task result, failure, and cancellation tests.
56. Add concurrency stress tests and sanitizer-ready test targets.
57. Document thread/task safety, GIL behavior, and shutdown rules.

## Runtime Service API (commits 58–67)
58. Audit Runtime lifecycle and define what qualifies as a managed service.
59. Specify service states, identifiers, dependencies, and ownership.
60. Add native service registry and lifecycle model.
61. Add service registration and duplicate-name validation.
62. Add service start/stop and state transition rules.
63. Add dependency ordering and rollback on startup failure.
64. Add CPython service manager and service handle.
65. Add Python service registration and lifecycle methods.
66. Add lifecycle, failure, dependency, and shutdown tests.
67. Document service lifecycle and Runtime integration.

## Filesystem API audit (commits 68–82)
68. Audit native filesystem C API contracts and platform differences.
69. Fix path conversion, empty path, null byte, and encoding edge cases.
70. Audit file read sizing and file-change race behavior.
71. Audit write semantics and partial-write/error reporting.
72. Add atomic replace/write support if native core provides safe primitives.
73. Audit metadata fields, timestamp units, and file type mapping.
74. Audit directory create/remove behavior and non-empty directories.
75. Add recursive directory operations only with explicit safe semantics.
76. Add path traversal and symlink behavior tests.
77. Add permission-denied and missing-path tests.
78. Add large-file and zero-byte file tests.
79. Add Windows/POSIX behavior coverage and conditional tests.
80. Normalize Python exception mapping for all filesystem operations.
81. Add filesystem API tests to CMake/CI.
82. Document filesystem guarantees and security boundaries.

## Unified Python SDK (commits 83–90)
83. Define stable top-level package layout and public API naming.
84. Integrate configuration exports and module namespaces.
85. Integrate events exports and module namespaces.
86. Integrate threading/task exports and module namespaces.
87. Integrate runtime services and filesystem exports.
88. Add package-wide import, compatibility, and lifecycle tests.
89. Add complete SDK documentation and end-to-end examples.
90. Run full native/Python CI matrix, fix regressions, and publish the completed API milestone.
