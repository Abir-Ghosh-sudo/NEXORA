import type { Metadata } from "next";
import { site } from "@/lib/site";

export const metadata: Metadata = { title: "Download" };

const platforms = [
  {
    index: "01",
    name: "Linux",
    detail: "Linux installation packages and supported-system guidance will be published with a verified release.",
    target: "Ubuntu-based distribution",
  },
  {
    index: "02",
    name: "Windows",
    detail: "Windows installation packages and supported-system guidance will be published with a verified release.",
    target: "Windows desktop",
  },
];

export default function Download() {
  return (
    <div className="download-page editorial-container">
      <header className="download-hero">
        <div className="mono-eyebrow"><i /> DOWNLOAD CENTER / RELEASES</div>
        <h1>Your next workspace<br /><em>starts here.</em></h1>
        <p>
          Official NEXORA builds will appear here when release artifacts are ready.
          Until then, explore the source and follow verified development updates.
        </p>
        <div className="download-meta">
          <span>01 — LINUX</span><i /><span>02 — WINDOWS</span><i /><span>OFFICIAL BUILDS ONLY</span>
        </div>
      </header>

      <section className="download-platform-grid" aria-label="Available platform downloads">
        {platforms.map((platform) => (
          <article className="download-platform" key={platform.index}>
            <div className="download-platform-top">
              <span>{platform.index} / PLATFORM</span>
              <span className="download-status">NOT RELEASED</span>
            </div>
            <div className="download-platform-main">
              <div className="download-platform-mark" aria-hidden="true">{platform.name === "Linux" ? "⌘" : "▦"}</div>
              <div>
                <h2>{platform.name}</h2>
                <span>{platform.target}</span>
              </div>
            </div>
            <p>{platform.detail}</p>
            <div className="download-platform-bottom">
              <span>INSTALLER</span>
              <span>COMING WITH VERIFIED RELEASE</span>
            </div>
          </article>
        ))}
      </section>

      <aside className="download-integrity-note">
        <div>
          <div className="mono-eyebrow">RELEASE INTEGRITY</div>
          <h2>No unofficial binaries.</h2>
          <p>
            There are no official downloadable binaries yet. Avoid third-party packages
            claiming to be NEXORA builds. Verified releases will include version notes,
            requirements, checksums, and signature-verification guidance.
          </p>
        </div>
        <a href={site.repository + "/releases"} target="_blank" rel="noreferrer">
          VIEW GITHUB RELEASES <span>↗</span>
        </a>
      </aside>
      <div className="download-footerline">
        <span>NEXORA / DOWNLOAD CENTER</span>
        <span>PACKAGES PUBLISHED AFTER VERIFICATION</span>
      </div>
    </div>
  );
}
