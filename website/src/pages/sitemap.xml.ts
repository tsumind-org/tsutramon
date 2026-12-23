import { SITE } from '../lib/noi-dung';

// check-dist.mjs so danh sách này với các trang thật trong dist/.
const TRANG = ['/', '/download/', '/docs/', '/docs/faq/', '/docs/skins/', '/docs/create-skin/', '/docs/plugins/',
  '/docs/plugin-development/', '/changelog/', '/security/', '/privacy/', '/license/', '/feedback/'];

export function GET() {
  const body = `<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">\n${TRANG.map((p) => `  <url><loc>${SITE}${p}</loc></url>`).join('\n')}\n</urlset>\n`;
  return new Response(body, { headers: { 'Content-Type': 'application/xml; charset=utf-8' } });
}
