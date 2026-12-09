# NEXORA Architecture Baseline

**Status:** LOCKED BASELINE  
**Version:** 1.0 architecture baseline  
**Applies to:** NEXORA 0.x development and the 1.0 release  
**Last updated:** 2026-12-10

This document is the canonical architecture contract for NEXORA. New implementation work must follow it. A decision recorded as **LOCKED** must not be changed casually or silently. A change requires a written Architecture Decision Record (ADR), impact analysis, migration plan, and explicit approval before implementation.

This is an architecture baseline, not a claim that every planned subsystem already exists.

---

## 1. Product definition

NEXORA is an AI-first, cross-platform developer workspace and platform, with a Linux-based desktop distribution as a long-term delivery target.

**Product statement:** One Command. One Workspace. One AI Ecosystem.

NEXORA combines:
- A desktop developer workspace and IDE experience.
- A native platform core and system integration layer.
- Local and provider-independent AI capabilities.
- An agent and tool execution environment with explicit permissions.
- Extensible developer tools and integrations.
- A Linux desktop distribution built on an established distribution.

NEXORA is **not** a new operating-system kernel, a browser-only IDE, or a cloud-only product.

## 2. Locked technology decisions

| Area | Locked decision | Responsibility |
| --- | --- | --- |
| Core engine | C++20 | Runtime, services, orchestration, native APIs |
| Low-level system interfaces | C17 | OS-facing and low-level components where C is appropriate |
| AI and automation | Python | Model adapters, inference orchestration, RAG and agents |
| Desktop UI | TypeScript | Application UI and interaction layer |
| Experimental compute | Mojo | Optional isolated experiments; never a required runtime dependency for 1.0 |
| OS base | Ubuntu LTS | Linux distribution foundation |
| Linux desktop | KDE Plasma | Desktop shell and user-facing Linux environment |
| Primary targets | Windows and Linux | Development platform and desktop application support |
| Build system | CMake | Native C/C++ configuration, build and test orchestration |
| C standard | C17 | Required, extensions disabled |
| C++ standard | C++20 | Required, extensions disabled |

**Explicit exclusions**
- Rust is not part of the selected implementation stack.
- A custom kernel, custom bootloader, and replacement desktop environment are out of scope for 1.0.
- Mojo must not be required to build, install, or run the stable product.

## 3. System architecture

NEXORA uses a layered, modular architecture. Dependencies point inward toward stable contracts; lower-level modules must not depend on UI or product-specific feature modules.

```text
+--------------------------------------------------------------+
|                    PRESENTATION LAYER                        |
|        TypeScript UI | IDE | Dashboard | Settings             |
+-------------------------------+------------------------------+
                                | Versioned host/API contracts
+-------------------------------v------------------------------+
|                 DESKTOP APPLICATION SHELL                    |
|   Window lifecycle | Commands | UI bridge | Notifications    |
+-------------------------------+------------------------------+
                                |
+-------------------------------v------------------------------+
|                 APPLICATION / WORKSPACE LAYER                |
| Projects | Workspace | Tasks | Git | Extensions | Sessions    |
+-------------------------------+------------------------------+
                                |
+-------------------------------v------------------------------+
|                    NEXORA CORE ENGINE                         |
| Runtime | Configuration | Events | Logging | Diagnostics     |
| Scheduler | Threading | Memory | IPC | Service Registry       |
+-------------------------------+------------------------------+
                                |
+-------------------------------v------------------------------+
|                 PLATFORM ABSTRACTION LAYER                   |
| Filesystem | Processes | Environment | Hardware | OS services |
+-------------------------------+------------------------------+
                                |
+-------------------------------v------------------------------+
|                 OPERATING SYSTEM / HOST                      |
|            Windows host | Ubuntu LTS + KDE                    |
+--------------------------------------------------------------+

          Separate, permission-controlled AI service
+--------------------------------------------------------------+
|                       PYTHON AI RUNTIME                      |
| Provider adapters | Model router | RAG | Agents | Tools       |
| Context | Evaluation | Policy checks | AI task execution      |
+--------------------------------------------------------------+
```

The diagram describes logical boundaries. It does not require every box to be a separate process or library.

### 3.1 Presentation layer

- TypeScript owns presentation, navigation, editor surfaces, panels, accessibility, and user interaction.
- UI components must not directly access arbitrary operating-system resources.
- Native capabilities are exposed through a narrow, typed, versioned host bridge.
- UI state and business rules must not become the source of truth for core system state.

### 3.2 Desktop application shell

- Owns application startup/shutdown, windows, menus, command routing, notifications, and the UI-to-native bridge.
- Validates every request crossing the bridge.
- Applies permission checks before privileged operations.
- Must not embed AI provider credentials in frontend code.

### 3.3 Application and workspace layer

- Owns project/workspace lifecycle, sessions, task workflows, Git integration, extension management, and user-facing orchestration.
- Calls core services through public interfaces.
- Does not duplicate runtime, logging, configuration, or platform abstractions.

### 3.4 Core engine

The C++ core provides reusable platform capabilities:
- Runtime lifecycle and service ownership.
- Configuration and validated settings.
- Typed event dispatch.
- Logging and diagnostics.
- Threading and task scheduling.
- Memory/resource management.
- IPC and service discovery.
- Common error/result contracts.

Core modules must be independently testable and must not depend on the TypeScript UI or Python implementation.

### 3.5 Platform abstraction

- OS-specific behavior is isolated behind interfaces.
- Platform implementations are selected at build/runtime boundaries.
- Feature code must not scatter Windows/Linux conditional logic across unrelated modules.
- Unsupported platform operations return explicit, structured errors.

### 3.6 Python AI runtime

- Runs as an independently managed service/process, not as a dependency of the C++ core library.
- Provides provider-independent model interfaces and adapters.
- Owns model routing, prompt/context assembly, retrieval, agent orchestration, evaluation, and AI-specific tool planning.
- Exposes versioned service contracts; the desktop shell/core mediate access.
- Can be disabled or unavailable without preventing non-AI editor, terminal, project, and core workflows from starting.
- Model providers are adapters; application features must not bind directly to one vendor SDK.

## 4. Dependency rules

The following rules are mandatory:

1. Core modules may depend on standard libraries and explicitly approved lower-level core contracts.
2. Platform-specific implementations depend on core interfaces; core interfaces never depend on platform implementations.
3. Application/workspace features depend on core and platform contracts, not the reverse.
4. The UI communicates through the host/API boundary; it does not link to native internals.
5. The Python AI runtime communicates through versioned service contracts; C++ headers must not include Python implementation details.
6. AI tools require explicit capabilities and authorization. A model response is never authorization.
7. Plugins cannot bypass the host permission system.
8. No circular module dependencies.
9. Public headers must not expose private implementation details unnecessarily.
10. Shared cross-layer data contracts must be versioned and validated at boundaries.

## 5. Core module map

The native core is organized by capability under `NEXORA/core/cpp/`.

| Module | Responsibility | Current repository status |
| --- | --- | --- |
| Runtime | Lifecycle, status, result/error foundations | Present |
| Logging | Structured records, loggers and sinks | Present |
| Diagnostics | Diagnostic events, formatting, sinks and dispatch | Present |
| Configuration | Typed values, stores, validation, parsing and snapshots | Present |
| Events | Typed in-process event bus | Present; CI verification pending for latest commit |
| Threading | RAII thread lifecycle, cooperative stop requests and worker exception capture | Present; CI verification pending |
| Task Scheduler | Fixed worker pool, priority queues, future results, drain/cancel shutdown | Present; CI verification pending |
| Memory | PMR tracking resource, allocation statistics and RAII buffers | Present; CI verification pending |
| IPC | Versioned transport-neutral frame protocol and strict payload validation | Present |
| C Foundation | C17 status contract and dynamic byte buffer | Present |
| C Platform | OS/architecture detection, logical processor count and environment lookup | Present; CI verification pending |
| C Filesystem | Binary file I/O, metadata and basic directory operations | Present; CI verification pending |
| Platform | OS, process and hardware abstraction | Planned |
| Security | Permissions, secrets and policy enforcement | Planned |

The status column is a repository snapshot, not a release-readiness claim.

## 6. AI architecture

AI functionality is provider-independent and permission-controlled.

### Required logical components
- Provider interface and provider adapters.
- Model capability registry and model router.
- Prompt templates and context assembly.
- Workspace/document indexing interfaces.
- Retrieval pipeline and citation/evidence tracking.
- Agent planner and bounded execution loop.
- Tool registry with capability declarations.
- Human approval gates for sensitive operations.
- Execution logs, evaluation and failure reporting.

### AI safety boundaries
- Read-only operations are the default.
- File writes, shell execution, network access, package installation, Git mutations, and other consequential actions require explicit capability grants and policy checks.
- Destructive or externally visible actions require user approval.
- Tool inputs are validated independently of model output.
- Secrets are never added to prompts or ordinary logs.
- The system must remain usable when remote model providers are unavailable.

## 7. Data and persistence

- User projects remain ordinary files in user-selected workspaces.
- Configuration is accessed through the Configuration module, not ad-hoc global variables.
- Runtime state, caches, indexes, and session data are separated from project source files.
- Persistence engines are hidden behind interfaces so they can be replaced without changing feature logic.
- Secrets must use an operating-system credential store or an approved encrypted secret service; plaintext credentials must not be committed or stored in ordinary configuration files.
- Data formats and migrations must be versioned.
- Backup/export and recovery behavior must be designed before persistent user data is introduced.

A specific database engine and vector-store vendor are intentionally not frozen in this baseline. They must be selected through ADRs after workload, portability, licensing, and offline requirements are evaluated.

## 8. Security architecture

Security is a platform capability, not a UI-only feature.

- Least privilege is the default.
- Every privileged operation has an identifiable caller and permission.
- AI-generated plans and tool calls are untrusted input.
- Plugins and external integrations receive only declared capabilities.
- Secrets are isolated from source code, logs, telemetry, and model context.
- Network access is explicit and configurable.
- Audit records cover security-sensitive actions.
- Updates and extension packages must have integrity checks.
- Failure to authorize an operation must fail closed.

Plugin sandbox technology and package-signing format require separate ADRs before marketplace release.

## 9. UI architecture

The desktop experience is organized into stable work surfaces:
- Application shell and navigation.
- Dashboard and workspace switcher.
- Project explorer and file manager.
- Code editor and diagnostics.
- Integrated terminal and task output.
- AI assistant and agent control center.
- Git and source-control views.
- Plugin/extension manager.
- Settings, notifications, and system monitor.

UI requirements:
- Shared design tokens and reusable components.
- Dark, light, and system themes.
- Loading, empty, success, and error states for every data-driven surface.
- Keyboard navigation and accessible controls.
- Long-running tasks must expose progress, cancellation where supported, and useful errors.
- UI must not freeze while background work executes.
- Risky actions must show the exact action and target before approval.

The UI framework, editor engine, and desktop webview/container technology are not frozen yet. They require explicit ADRs before implementation is coupled to a specific framework.

## 10. OS and distribution strategy

- NEXORA's Linux distribution is based on Ubuntu LTS and KDE Plasma.
- NEXORA customizes the desktop experience, defaults, branding, tools, and installer/integration layer.
- NEXORA does not maintain a custom kernel or bootloader for 1.0.
- Windows support targets the NEXORA desktop developer application and native services; it does not imply that the Ubuntu distribution runs on Windows.
- OS-specific features must be optional behind platform interfaces where practical.
- The product must distinguish the desktop application from the Linux distribution in packaging and release documentation.

## 11. Build, quality and testing

- CMake is the canonical native build system.
- C17 and C++20 are required with language extensions disabled.
- Every module owns its CMake target, public headers, implementation, and tests.
- Public module targets use the `NEXORA::ModuleName` namespace.
- Unit tests are registered with CTest.
- CI must configure, build, and run tests on supported compiler/platform combinations.
- Tests must cover success, invalid input, error propagation, lifecycle, and relevant concurrency behavior.
- Sanitizers are used on supported GCC/Clang CI jobs.
- A feature is not considered complete solely because it compiles; its tests and integration checks must pass.

## 12. Canonical repository organization

The current native CMake project remains in `NEXORA/`. New code must follow the established module pattern.

```text
repository/
├── .github/
│   └── workflows/
├── docs/
│   └── ARCHITECTURE.md
├── NEXORA/
│   ├── CMakeLists.txt
│   ├── core/
│   │   ├── cpp/
│   │   │   └── <module>/
│   │   │       ├── CMakeLists.txt
│   │   │       ├── include/nexora/<module>/
│   │   │       ├── src/
│   │   │       └── tests/
│   │   ├── c/
│   │   └── python/
│   ├── platform/
│   │   ├── windows/
│   │   └── linux/
│   ├── services/
│   │   └── ai/
│   └── apps/
│       ├── desktop/
│       └── ui/
├── README.md
└── .gitignore
```

Directories are introduced when their first real implementation is ready; empty placeholder trees are not required. Existing module paths must not be moved just to match this illustration.

## 13. 1.0 scope boundary

### Required for the 1.0 foundation
- Stable native core and platform contracts.
- Workspace/project lifecycle.
- Desktop shell and essential developer UI.
- Editor, file explorer, terminal and build/test workflows.
- Configuration, logging, diagnostics, events and task execution.
- Optional AI assistant with provider abstraction and permission controls.
- Windows and Linux desktop application packaging.
- Documentation, recovery/error handling, security review and automated tests.

### Deferred beyond the initial 1.0 baseline unless explicitly re-scoped
- Custom kernel or bootloader.
- Replacing KDE Plasma with a custom desktop environment.
- Mandatory cloud account or cloud-only execution.
- A proprietary model required for basic product operation.
- Unrestricted autonomous shell or filesystem agents.
- A full public plugin marketplace before sandboxing, signing and permissions are ready.
- Mandatory Mojo runtime dependency.

The long-term vision may contain more features than the first stable release. Release scope is determined by working, tested, documented capabilities—not by a feature-count target.

## 14. Decisions still requiring ADRs

These are deliberately open and must not be chosen implicitly during implementation:

1. Desktop host/container and UI framework.
2. UI-to-native bridge protocol and generated contract format.
3. C++-to-Python local service transport and lifecycle supervision.
4. Local metadata database and vector-store implementation.
5. Editor engine and language-server integration strategy.
6. Plugin sandbox and extension package/signing format.
7. Installer/update technology for Windows and the Ubuntu-based distribution.
8. Telemetry, crash-reporting and privacy defaults.

Each ADR must document context, options, decision, consequences, security impact, portability impact, and migration strategy.

## 15. Architecture change-control policy

From this baseline onward:

- This file is the single source of truth for architecture.
- Feature implementation must conform to the locked decisions and dependency rules.
- A developer must not introduce a new framework, language, database, provider dependency, or cross-layer dependency without documenting the decision.
- Proposed changes require an ADR under `docs/adr/`.
- Breaking changes require migration steps and tests.
- Update this document only when an ADR is accepted.
- Keep implementation status separate from architecture intent.
- CI passing is required before a module is marked verified.

**Lock statement:** The technology stack, layered boundaries, core ownership, Python AI-service separation, Ubuntu LTS + KDE distribution strategy, Windows/Linux targets, and 1.0 exclusions above are the NEXORA architecture baseline. Implementation should now proceed within these boundaries.


## Filesystem sandbox security boundary

The C++ `SandboxRoot` API is the security-oriented filesystem entry point.
On POSIX, read, write, and remove operations traverse from a retained directory
descriptor and reject symlink path components. Read and write operations enforce
a 64 MiB per-file limit. Writes reject existing files with multiple hard links
so modifying a name inside the sandbox cannot silently modify a second hard-link
name outside it.

The generic `FileSystem` facade remains a low-level caller-path API and is not
a sandbox. `SandboxRoot::resolve()` is a path-policy convenience only; a
returned path is not a race-free authorization token and must not be passed to
privileged path-based operations. Windows handle-relative sandbox operations
remain unsupported until reparse-point and handle validation are implemented.
These guarantees do not replace OS process isolation, filesystem quotas, or
privilege separation.
