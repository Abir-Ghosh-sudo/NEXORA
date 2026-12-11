import type { MetadataRoute } from "next";
export default function sitemap(): MetadataRoute.Sitemap {
  const base = process.env.NEXT_PUBLIC_SITE_URL;
  if (!base) return [];
  const routes = ["/", "/features", "/docs", "/security", "/download", "/developers", "/releases", "/support"];
  return routes.map((route) => ({ url: new URL(route, base).toString(), changeFrequency: route === "/" ? "weekly" : "monthly", priority: route === "/" ? 1 : 0.7 }));
}
