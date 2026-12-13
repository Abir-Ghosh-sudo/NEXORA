"use client";

import Image from "next/image";
import Link from "next/link";
import { usePathname } from "next/navigation";
import { useEffect, useState } from "react";
import { navigation, site } from "@/lib/site";

export function SiteHeader() {
  const pathname = usePathname();
  const [menuOpen, setMenuOpen] = useState(false);
  useEffect(() => { setMenuOpen(false); }, [pathname]);
  return <header className="site-header">
    <div className="nav-shell">
      <Link className="brand" href="/" aria-label="NEXORA home"><span className="brand-mark"><Image src="/nexora-logo.avif" alt="" width={36} height={36} priority /></span><span>{site.name}<small>DEVELOPER PLATFORM</small></span></Link>
      <nav className="main-nav" aria-label="Main navigation">{navigation.map((item) => <Link key={item.href} className={pathname === item.href ? "nav-link active" : "nav-link"} href={item.href}>{item.label}</Link>)}</nav>
      <div className="nav-actions"><Link className="nav-cta" href="/download">Get started ↗</Link><button className="menu-toggle" type="button" aria-label={menuOpen ? "Close navigation menu" : "Open navigation menu"} aria-expanded={menuOpen} aria-controls="mobile-navigation" onClick={() => setMenuOpen((open) => !open)}><span/><span/></button></div>
    </div>
    <nav id="mobile-navigation" className={menuOpen ? "mobile-nav open" : "mobile-nav"} aria-label="Mobile navigation" aria-hidden={!menuOpen}>{navigation.map((item) => <Link key={item.href} className={pathname === item.href ? "mobile-nav-link active" : "mobile-nav-link"} href={item.href}>{item.label}<span>↗</span></Link>)}<Link className="mobile-nav-link mobile-nav-cta" href="/download">Download center <span>↗</span></Link></nav>
  </header>;
}
