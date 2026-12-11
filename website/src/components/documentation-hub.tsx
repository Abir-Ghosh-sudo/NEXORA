"use client";

import { useMemo, useState } from "react";

const sections = [
  { id: "overview", label: "Overview", group: "GETTING STARTED", title: "Welcome to NEXORA", intro: "NEXORA is an open-source developer platform bringing system foundations, developer workflows, and AI-assisted tooling into one modular ecosystem.", body: ["The project is developed in public. This documentation distinguishes current implementation from planned capabilities so you can understand what is available today.", "Use this guide to explore the repository, prepare a local build environment, understand the architecture, and review the security direction."], code: "git clone https://github.com/Abir-Ghosh-sudo/NEXORA.git\ncd NEXORA" },
  { id: "requirements", label: "Prerequisites", group: "GETTING STARTED", title: "Before you begin", intro: "Prepare a supported C/C++ toolchain and the build tools used by the native codebase.", body: ["A C17/C++20-capable compiler, CMake, and Git are the core requirements for native development. Exact platform requirements may vary by module.", "Use a clean build directory and keep generated files outside source folders. Check the repository README and CI workflows for the current verified toolchain matrix."], code: "git --version\ncmake --version\ncmake -S . -B build -DCMAKE_BUILD_TYPE=Debug" },
  { id: "build", label: "Build from source", group: "DEVELOPMENT", title: "Build NEXORA from source", intro: "Configure the project with CMake, compile the selected targets, and run the available tests.", body: ["Start with the repository's top-level CMake configuration. If a module is optional or has additional dependencies, follow that module's own documentation.", "Do not assume every planned subsystem is production-ready. Review build output and test results for the exact commit you are using."], code: "cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug\ncmake --build build --config Debug\nctest --test-dir build --output-on-failure" },
  { id: "architecture", label: "Architecture", group: "DEVELOPMENT", title: "A modular foundation", intro: "NEXORA separates native system foundations, developer-facing interfaces, and AI-oriented services into clear boundaries.", body: ["C and C++ are used for low-level and native components. Python supports AI and automation services, while TypeScript is intended for user-facing web experiences.", "Keep modules independently testable. Cross-module communication should use explicit interfaces rather than hidden global state."], code: "NEXORA/\n├── core/       # Native platform foundations\n├── apps/       # Application-level modules\n├── services/   # Supporting services\n├── docs/       # Engineering documentation\n└── website/    # Public website" },
  { id: "security", label: "Security model", group: "SECURITY", title: "Security by architecture", intro: "Security is a continuous engineering requirement, not a decorative feature label.", body: ["The target architecture includes zero-trust boundaries, least-privilege permissions, sandboxing, secure secret handling, and cryptographic agility.", "Post-quantum work is being developed with maintained cryptographic providers and hybrid designs. A design document or capability probe does not mean a feature is fully deployed or independently certified."], code: "Security status: inspect the current repository\nReview ADRs, provider configuration, tests, and CI\nNever commit credentials or private keys" },
  { id: "contribute", label: "Contributing", group: "COMMUNITY", title: "Build in the open", intro: "Contributions should be focused, testable, and consistent with the project's existing architecture.", body: ["Before opening a pull request, inspect nearby modules and existing conventions. Avoid introducing duplicate abstractions or unrelated formatting changes.", "Include tests for behavior changes, document security-sensitive decisions, and describe what you verified locally."], code: "git checkout -b feature/your-change\n# make a focused change\ncmake --build build\nctest --test-dir build --output-on-failure" },
];

export function DocumentationHub() {
  const [active, setActive] = useState("overview");
  const [query, setQuery] = useState("");
  const current = sections.find((item) => item.id === active) ?? sections[0];
  const filtered = useMemo(() => sections.filter((item) => (item.label + " " + item.title + " " + item.intro).toLowerCase().includes(query.toLowerCase())), [query]);
  const groups = ["GETTING STARTED", "DEVELOPMENT", "SECURITY", "COMMUNITY"];
  return <div className="docs-experience">
    <aside className="docs-sidebar">
      <div className="docs-sidebar-title">NEXORA DOCS <span>v0.1</span></div>
      <label className="docs-search"><span>⌕</span><input value={query} onChange={(event) => setQuery(event.target.value)} placeholder="Search documentation" aria-label="Search documentation" /><kbd>SEARCH</kbd></label>
      {groups.map((group) => <div className="docs-nav-group" key={group}><small>{group}</small>{filtered.filter((item) => item.group === group).map((item) => <button key={item.id} className={active === item.id ? "docs-nav-item active" : "docs-nav-item"} onClick={() => setActive(item.id)}>{item.label}<span>↗</span></button>)}</div>)}
      {filtered.length === 0 && <p className="docs-empty">No matching guides. Try another search.</p>}
      <a className="docs-github-link" href="https://github.com/Abir-Ghosh-sudo/NEXORA/tree/main/docs" target="_blank" rel="noreferrer">Browse repository docs ↗</a>
    </aside>
    <article className="docs-article" key={current.id}>
      <div className="docs-breadcrumb">DOCUMENTATION <span>/</span> {current.group}</div>
      <div className="docs-article-kicker">GUIDE · {String(sections.findIndex((item) => item.id === current.id) + 1).padStart(2, "0")}</div>
      <h2>{current.title}</h2><p className="docs-article-intro">{current.intro}</p>
      {current.body.map((paragraph) => <p className="docs-paragraph" key={paragraph}>{paragraph}</p>)}
      <div className="docs-code-heading"><span>TERMINAL</span><span>EXAMPLE</span></div>
      <pre className="docs-code"><code>{current.code}</code><button onClick={() => navigator.clipboard?.writeText(current.code)} aria-label="Copy code example">Copy</button></pre>
      <div className="docs-callout"><span>i</span><p><strong>Keep implementation status in view.</strong> Documentation evolves with the codebase. Verify current support in the repository and release notes before relying on a capability.</p></div>
      <div className="docs-pagination"><button disabled={sections.findIndex((item) => item.id === active) === 0} onClick={() => setActive(sections[Math.max(0, sections.findIndex((item) => item.id === active) - 1)].id)}>← Previous</button><button disabled={sections.findIndex((item) => item.id === active) === sections.length - 1} onClick={() => setActive(sections[Math.min(sections.length - 1, sections.findIndex((item) => item.id === active) + 1)].id)}>Next guide →</button></div>
    </article>
  </div>;
}