import Image from "next/image";
import Link from "next/link";
import { site } from "@/lib/site";

export function SiteFooter() {
  return <footer className="site-footer">
    <div className="footer-top">
      <div className="footer-brand-block"><Link className="brand" href="/"><span className="brand-mark"><Image src="/nexora-logo.avif" alt="" width={36} height={36} /></span><span>{site.name}<small>ONE ECOSYSTEM</small></span></Link><p className="footer-note">Build with clarity. Create without boundaries.</p><span className="footer-open-source">OPEN SOURCE · BUILT IN THE OPEN</span></div>
      <div className="footer-links">
        <div><b>EXPLORE</b><Link href="/features">Platform</Link><Link href="/download">Download</Link><Link href="/releases">Releases & roadmap</Link></div>
        <div><b>RESOURCES</b><Link href="/docs">Documentation</Link><Link href="/security">Security center</Link><Link href="/developers">Developer hub</Link></div>
        <div><b>COMMUNITY</b><a href={site.repository} target="_blank" rel="noreferrer">GitHub ↗</a><a href={site.repository + "/issues"} target="_blank" rel="noreferrer">Issues ↗</a><Link href="/support">Support</Link></div>
      </div>
    </div>
    <div className="footer-bottom"><span>© {new Date().getFullYear()} NEXORA Project</span><span>Capabilities are labelled by current status.</span><a href={site.repository} target="_blank" rel="noreferrer">View source ↗</a></div>
  </footer>;
}
