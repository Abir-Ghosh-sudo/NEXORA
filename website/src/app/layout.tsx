import type { Metadata, Viewport } from "next";
import "./globals.css";
import "./observe-noir.css";
import "./editorial-home.css";
import { SiteHeader } from "@/components/site-header";
import { SiteFooter } from "@/components/site-footer";
import { site } from "@/lib/site";

export const metadata: Metadata = {
  ...(process.env.NEXT_PUBLIC_SITE_URL ? { metadataBase: new URL(process.env.NEXT_PUBLIC_SITE_URL) } : {}),
  title: { default: "NEXORA — One Developer Ecosystem", template: "%s — NEXORA" },
  description: site.description,
  applicationName: site.name,
  keywords: ["NEXORA", "open source", "developer platform", "C++", "AI workflows", "developer tools"],
  openGraph: { title: "NEXORA — One Command. One Workspace.", description: site.description, type: "website", siteName: site.name },
  twitter: { card: "summary_large_image", title: "NEXORA — One Developer Ecosystem", description: site.description },
  robots: { index: true, follow: true },
};
export const viewport: Viewport = { themeColor: "#0a0a0a", colorScheme: "dark" };

export default function RootLayout({ children }: Readonly<{ children: React.ReactNode }>) {
  return <html lang="en"><body><a className="skip-link" href="#main-content">Skip to content</a><SiteHeader /><main id="main-content">{children}</main><SiteFooter /></body></html>;
}
