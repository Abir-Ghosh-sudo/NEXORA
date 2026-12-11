import type { Metadata } from "next";
import { DocumentationHub } from "@/components/documentation-hub";

export const metadata: Metadata = {
  title: "Documentation",
  description: "Guides for understanding, building, and contributing to NEXORA.",
};

export default function DocsPage() {
  return <div className="docs-page section-wrap">
    <div className="docs-page-heading">
      <div><div className="eyebrow">THE KNOWLEDGE BASE</div><h1 className="page-title">Documentation<span>.</span></h1><p className="page-intro">Everything you need to explore the architecture, build from source, and contribute to the NEXORA ecosystem.</p></div>
      <div className="docs-version"><span className="status-pulse" /> DOCUMENTATION IN PROGRESS</div>
    </div>
    <DocumentationHub />
  </div>;
}