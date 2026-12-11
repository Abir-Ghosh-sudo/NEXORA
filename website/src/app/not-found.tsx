import Link from "next/link";
export default function NotFound() {
  return <section className="page-shell section-wrap not-found-page"><div className="eyebrow">404 / ROUTE NOT FOUND</div><h1 className="page-title">This page is<br /><span>off the map.</span></h1><p className="page-intro">The page may have moved, or the link may be outdated. Head back to the NEXORA homepage or explore the documentation.</p><div className="hero-actions"><Link className="button primary" href="/">Back to homepage ↗</Link><Link className="button secondary" href="/docs">Open documentation ↗</Link></div></section>;
}
