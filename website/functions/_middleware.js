// Mọi chuyển hướng 301/302 của website; quy tắc và lý do ở src/lib/chuyen-huong.mjs. Dùng middleware vì _redirects không lọc theo
// tên miền và không gộp được đổi tên miền + đổi đường dẫn vào một chặng.
import { chuyenHuong } from '../src/lib/chuyen-huong.mjs';

export async function onRequest({ request, next }) {
  const ch = chuyenHuong(request.url);
  if (!ch) return next();
  return new Response(null, {
    status: ch.status,
    headers: { Location: ch.location, 'Cache-Control': ch.status === 301 ? 'public, max-age=86400' : 'no-store' },
  });
}
