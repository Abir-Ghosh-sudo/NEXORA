# NEXORA Website

Official public website and documentation portal for NEXORA.

## Local development

Requirements: Node.js 20.9+ and npm.

```bash
cd website
npm install
npm run dev
```

Open http://localhost:3000.

## Commands

- `npm run dev` — start the development server.
- `npm run build` — create a production build.
- `npm run start` — serve the production build.
- `npm run lint` — run ESLint.

## Structure

- `src/app` — routes and page layouts.
- `src/components` — shared navigation and page components.
- `src/lib` — site metadata and content.
- `public` — static assets.

The website is intentionally isolated from the root C/C++ CMake build. Public product status must remain accurate: planned capabilities are not presented as released features. Download links remain placeholders until signed release artifacts are published.
