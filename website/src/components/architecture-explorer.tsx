"use client";
import { useState } from "react";

const layers = [
  { id: "core", number: "01", title: "Native core", subtitle: "C17 / C++20", description: "System-level foundations, runtime building blocks, configuration, diagnostics, and carefully scoped native modules.", items: ["Runtime foundations", "Configuration", "Diagnostics & logging"] },
  { id: "services", number: "02", title: "Platform services", subtitle: "MODULAR SERVICES", description: "Shared services connect platform capabilities through explicit interfaces and predictable boundaries.", items: ["Service interfaces", "Permissions & policy", "Storage adapters"] },
  { id: "ai", number: "03", title: "AI workflows", subtitle: "PYTHON / MODEL ROUTING", description: "A planned layer for model integrations, automation, context-aware assistance, and repeatable developer workflows.", items: ["Model integrations", "Agent workflows", "Context & retrieval"] },
  { id: "interface", number: "04", title: "User experience", subtitle: "TYPESCRIPT / UI", description: "A developer-facing workspace designed to make complex tools feel coherent, accessible, and easy to navigate.", items: ["Workspace UI", "Command surfaces", "Extensions"] },
];

export function ArchitectureExplorer() {
  const [active, setActive] = useState("core");
  const selected = layers.find((layer) => layer.id === active) ?? layers[0];
  return <div className="architecture-explorer">
    <div className="architecture-stack" aria-label="Explore architecture layers">
      {layers.map((layer, index) => <button type="button" key={layer.id} className={active === layer.id ? "architecture-node active" : "architecture-node"} onClick={() => setActive(layer.id)} aria-pressed={active === layer.id}>
        <span className="architecture-node-number">{layer.number}</span><span className="architecture-node-copy"><strong>{layer.title}</strong><small>{layer.subtitle}</small></span><span className="architecture-node-arrow">↗</span>{index < layers.length - 1 && <i className="architecture-connector" />}
      </button>)}
    </div>
    <article className="architecture-detail" aria-live="polite">
      <div className="architecture-detail-top"><span>SELECTED LAYER</span><b>{selected.number} / 04</b></div>
      <div className="architecture-detail-icon">{selected.number}</div>
      <h3>{selected.title}</h3><p>{selected.description}</p>
      <ul>{selected.items.map((item) => <li key={item}><span>↗</span>{item}</li>)}</ul>
      <small className="architecture-hint">SELECT A LAYER TO EXPLORE</small>
    </article>
  </div>;
}
