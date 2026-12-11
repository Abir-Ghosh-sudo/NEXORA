import Link from "next/link";
import { capabilities, site } from "@/lib/site";
import { LiveTerminal } from "@/components/live-terminal";
import { ArchitectureExplorer } from "@/components/architecture-explorer";
import { HomepageSections } from "@/components/homepage-sections";

export default function HomePage() {
  return <>
    <section className="hero section-wrap">
      <div className="hero-copy">
        <div className="eyebrow"><i /> OPEN-SOURCE DEVELOPER ECOSYSTEM</div>
        <h1>Everything you need.<br /><span>One environment.</span></h1>
        <p className="hero-lede">{site.tagline} A modular platform bringing native foundations, developer workflows, and AI-assisted tools into one coherent ecosystem.</p>
        <div className="hero-actions">
          <Link className="button primary" href="/docs">Explore documentation <span>↗</span></Link>
          <a className="button secondary" href={site.repository} target="_blank" rel="noreferrer">Explore the source <span>↗</span></a>
        </div>
        <div className="hero-meta"><span>MODULAR BY DESIGN</span><i /> <span>OPEN SOURCE</span><i /> <span>SECURITY MINDED</span></div>
      </div>
      <div className="hero-visual"><div className="orbit orbit-one" /><div className="orbit orbit-two" /><LiveTerminal /><label className="float-chip">⌘ &nbsp; Unified workspace</label><label className="float-chip lower">◉ &nbsp; Security-first foundations</label><span className="hero-index">N / 001</span></div>
    </section>
    <div className="ticker"><div>DEVELOPER TOOLS <b>✳</b> SYSTEM FOUNDATIONS <b>✳</b> AI WORKFLOWS <b>✳</b> OPEN ECOSYSTEM <b>✳</b> CRYPTOGRAPHIC AGILITY <b>✳</b> DEVELOPER TOOLS <b>✳</b></div></div>
    <section className="section-wrap section-block platform-section" id="platform">
      <div className="section-heading"><div><div className="eyebrow">THE PLATFORM</div><h2>One ecosystem.<br /><span>Multiple possibilities.</span></h2></div><p>NEXORA is being built as a modular developer platform. Explore the direction, see what is under active development, and follow the work as it evolves.</p></div>
      <div className="capability-grid">{capabilities.map((item) => <article className="capability-card" key={item.number}><div className="card-top"><span>{item.number}</span><small>{item.status}</small></div><h3>{item.title}</h3><p>{item.description}</p></article>)}</div>
      <div className="center"><Link className="text-link" href="/features">Explore the platform <span>→</span></Link></div>
    </section>
    <section className="architecture-section" id="architecture"><div className="section-wrap architecture-layout"><div className="architecture-copy"><div className="eyebrow">01 / SYSTEM ARCHITECTURE</div><h2>Clear boundaries.<br /><span>Connected by design.</span></h2><p>A modular architecture keeps the native foundation, platform services, AI workflows, and user experience understandable and independently evolvable.</p><Link className="text-link" href="/docs">Read the architecture guide <span>→</span></Link></div><ArchitectureExplorer /></div></section>
    <HomepageSections />
    <section className="section-wrap section-block platform-section"><div className="section-heading"><div><div className="eyebrow">THE BUILDING BLOCKS</div><h2>Designed to work<br /><span>better together.</span></h2></div><p>Explore the capabilities shaping NEXORA. Status labels describe the current project direction and are intentionally conservative.</p></div><div className="capability-grid">{capabilities.slice(0,3).map((item) => <article className="capability-card compact-card" key={item.number}><div className="card-top"><span>{item.number}</span><small>{item.status}</small></div><h3>{item.title}</h3><p>{item.description}</p></article>)}</div><div className="center"><Link className="text-link" href="/features">View all platform capabilities <span>→</span></Link></div></section>
    <section className="security-band"><div className="section-wrap security-inner"><div><div className="eyebrow">SECURITY IS A FOUNDATION</div><h2>Trust is not an add-on.<br /><span>It is engineered in.</span></h2></div><div><p>Cryptographic agility, post-quantum exploration, key lifecycle design, strict communication profiles, and explicit trust boundaries guide the security work.</p><div className="security-tags"><span>HYBRID PQC</span><span>ZERO TRUST</span><span>LEAST PRIVILEGE</span></div><Link className="text-link" href="/security">Explore the security approach <span>→</span></Link></div></div></section>
    <section className="section-wrap final-cta"><div className="eyebrow">FOLLOW THE BUILD</div><h2>The ecosystem is taking shape.</h2><p>Follow development, explore the technical foundations, and help shape what comes next.</p><div className="hero-actions"><Link className="button primary" href="/developers">Developer hub <span>↗</span></Link><a className="button secondary" href={site.repository} target="_blank" rel="noreferrer">Star on GitHub <span>↗</span></a></div></section>
  </>;
}
