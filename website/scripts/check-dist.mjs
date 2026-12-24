// Kiểm tra bản build: mọi trang có title đúng khuôn, og:site_name = TsuMIND, canonical, description 120-160 ký tự,
// không CSS nội tuyến (CSP), script duy nhất là /theme.js nạp chặn trong <head> trước stylesheet và được CSP cho phép,
// bộ chọn giao diện Sáng/Tối/Hệ thống là radiogroup ở chân trang, mặc định Tối; liên kết mở tab mới có rel đủ.
import { existsSync, readdirSync, readFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { chuyenHuong, DUONG_DAN_CU } from '../src/lib/chuyen-huong.mjs';

const dist = join(dirname(fileURLToPath(import.meta.url)), '../dist');
const loi = [];
const GOC = 'https://tramon.tsumind.com';
// GHLINK-MAY: mẫu dò địa chỉ kho mã của hệ trong bản dựng, không hiện trên trang
const KHO_HE = /github(?:usercontent)?\.com\/(?:orgs\/)?(?:tsumind-|tsudev-|nguyentrangtinhsu)[\w./-]*|(?<![\w./@-])(?:tsumind-(?:org|dev|tsudev)|tsudev-(?:org|tsudev))\/[\w.-]+/i; // TMNC-EXCEPTION: mẫu dò liên kết tới kho tên cũ
function duyet(thuMuc) {
  for (const e of readdirSync(thuMuc, { withFileTypes: true })) {
    const p = join(thuMuc, e.name);
    if (e.isDirectory()) duyet(p);
    else if (e.isFile() && e.name.endsWith('.html')) kiemTra(p, readFileSync(p, 'utf8'));
  }
}
function kiemTra(tep, html) {
  const ten = tep.slice(dist.length);
  const title = html.match(/<title>([^<]*)<\/title>/)?.[1] ?? '';
  if (!/(^| - )TsuTramon \| TsuMIND$/.test(title)) loi.push(`${ten}: title sai khuôn: ${title}`);
  if (!html.includes('<meta property="og:site_name" content="TsuMIND">')) loi.push(`${ten}: thiếu og:site_name TsuMIND`);
  if (!/<link rel="canonical" href="https:\/\/tramon\.tsumind\.com\//.test(html)) loi.push(`${ten}: thiếu canonical`);
  const mota = html.match(/<meta name="description" content="([^"]*)"/)?.[1] ?? '';
  const dai = [...mota.replace(/&[a-z#0-9]+;/g, 'x')].length;
  if (dai < 120 || dai > 160) loi.push(`${ten}: description ${dai} ký tự (cần 120-160)`);
  const script = [...html.matchAll(/<script(?![^>]*type="application\/ld\+json")[^>]*>/g)].map((m) => m[0]);
  if (script.join() !== '<script src="/theme.js">') loi.push(`${ten}: script ngoài /theme.js: ${script.join(' ')}`);
  const viTriScript = html.indexOf('<script src="/theme.js">');
  const viTriCss = html.search(/<link[^>]*rel="stylesheet"/);
  if (viTriScript < 0 || viTriScript > html.indexOf('</head>') || (viTriCss >= 0 && viTriScript > viTriCss)) loi.push(`${ten}: theme.js phải nằm trong <head>, trước stylesheet`);
  // Bộ chọn giao diện (phiếu 20261110-05): đúng ba lựa chọn, radiogroup, nằm ở chân trang; mặc định Tối.
  const luaChon = [...html.matchAll(/data-chon-giao-dien="([a-z]+)"/g)].map((m) => m[1]).join(',');
  if (luaChon !== 'light,dark,system') loi.push(`${ten}: bộ chọn giao diện cần đúng light,dark,system: ${luaChon}`);
  const viTriChon = html.indexOf('id="giao-dien"');
  if (viTriChon < html.indexOf('<footer') || !/id="giao-dien" role="radiogroup" aria-label="Giao diện"/.test(html)) loi.push(`${ten}: bộ chọn giao diện phải là radiogroup trong <footer>`);
  if (!/<html lang="vi" data-theme="dark" data-product="trafficmonitor">/.test(html)) loi.push(`${ten}: mặc định phải là data-theme="dark" + data-product="trafficmonitor"`);
  if (/<style[\s>]/.test(html) || / style="/.test(html)) loi.push(`${ten}: có CSS nội tuyến (CSP chặn)`);
  for (const a of html.matchAll(/<a [^>]*target="_blank"[^>]*>/g)) {
    if (!a[0].includes('rel="noopener noreferrer"')) loi.push(`${ten}: thiếu rel noopener noreferrer: ${a[0]}`);
  }
  // Không lộ GitHub của hệ, cả liên kết lẫn chữ (PRODUCT_POLICY 3.10, HD-0248)
  const lo = html.match(KHO_HE);
  if (lo) loi.push(`${ten}: lộ địa chỉ kho mã: ${lo[0]}`);
  if (/(?:-R|--repo|git clone) TsuTramon\b/.test(html)) loi.push(`${ten}: địa chỉ kho mã nằm trong khối lệnh - bọc đoạn đó bằng web:bo ở tệp .md nguồn`);
  // Liên kết nội bộ phải tới thẳng trang có thật, không qua đường dẫn cũ
  for (const m of html.matchAll(/ href="(\/(?!\/)[^"]*)"/g)) {
    const [duong, neo] = m[1].split('#');
    if (chuyenHuong(`${GOC}${duong}`)?.status === 302) continue; // nút tải /tai/<thẻ>/<tệp>
    const dich = join(dist, duong.endsWith('/') ? `${duong}index.html` : duong);
    if (!existsSync(dich)) loi.push(`${ten}: liên kết nội bộ hỏng: ${m[1]}`);
    else if (neo && !readFileSync(dich, 'utf8').includes(`id="${decodeURIComponent(neo)}"`)) loi.push(`${ten}: neo không có: ${m[1]}`);
  }
}
duyet(dist);
// Chuyển hướng (HD-0245): mỗi đường dẫn cũ 301 MỘT chặng tới trang có thật, giữ truy vấn, cả dạng thiếu "/" và tên miền cũ
for (const [cu, moi] of Object.entries(DUONG_DAN_CU)) {
  for (const nguon of [`${GOC}${cu}?a=1`, `${GOC}${cu.slice(0, -1)}?a=1`, `https://trafficmonitor.tsudev.com${cu}?a=1`]) {
    const ch = chuyenHuong(nguon);
    if (ch?.status !== 301 || ch.location !== `${GOC}${moi}?a=1`) loi.push(`chuyển hướng ${nguon} sai: ${JSON.stringify(ch)}`);
  }
  if (!existsSync(join(dist, moi, 'index.html'))) loi.push(`chuyển hướng ${cu}: đích ${moi} không có trang`);
  if (existsSync(join(dist, cu, 'index.html'))) loi.push(`đường dẫn cũ ${cu} vẫn còn trang`);
}
if (chuyenHuong('https://trafficmonitor.tsudev.com/x/?a=1')?.location !== `${GOC}/x/?a=1`) loi.push('tên miền cũ: không giữ đường dẫn');
if (!chuyenHuong(`${GOC}/tai/v26.12.0101/SHA256SUMS.txt`)?.location.endsWith('/releases/download/v26.12.0101/SHA256SUMS.txt')) loi.push('/tai/: không tới tệp Release');
if (chuyenHuong(`${GOC}/tai/v26.12.2401/tsutramon_26.12.2401_windows-x64-setup.exe`)?.status !== 302) loi.push('/tai/: không nhận tên bộ cài');
for (const xau of ['/', '/download/', '/constructor/', '/tai/', '/tai/v1/', '/tai/v1/a..b.zip', '/tai/main/x.zip', '/tai/v1/a%2Fb.zip', '/tai/v1/.env']) {
  if (chuyenHuong(`${GOC}${xau}`)) loi.push(`chuyển hướng nhầm: ${xau}`);
}
// sitemap khớp đúng các trang thật (trừ 404)
const trangThat = [];
function lietKe(thuMuc, duong) {
  for (const e of readdirSync(thuMuc, { withFileTypes: true })) {
    if (e.isDirectory()) lietKe(join(thuMuc, e.name), `${duong}${e.name}/`);
    else if (e.name === 'index.html') trangThat.push(duong);
  }
}
lietKe(dist, '/');
const sitemap = Array.from(readFileSync(join(dist, 'sitemap.xml'), 'utf8').matchAll(/<loc>([^<]+)<\/loc>/g), (m) => m[1].slice(GOC.length));
if (trangThat.sort().join() !== sitemap.sort().join()) loi.push(`sitemap lệch trang thật: ${trangThat.join(' ')} / ${sitemap.join(' ')}`);
// Trang /security/ (phiếu SEC2): kiểm bằng NỘI DUNG, mọi liên kết "Kiểm chứng" trỏ ra ngoài; security.txt trỏ Policy về trang này
const sec = existsSync(join(dist, 'security/index.html')) ? readFileSync(join(dist, 'security/index.html'), 'utf8') : '';
if (!sec.includes('id="bao-lo-hong"') || !sec.includes('mailto:security@tsumind.com')) loi.push('/security/: thiếu mục Báo lỗ hổng hoặc security@tsumind.com');
const kiemChung = [...sec.matchAll(/<a href="([^"]+)"[^>]*>Kiểm chứng ↗<\/a>/g)].map((m) => m[1]);
if (kiemChung.length < 3 || kiemChung.some((u) => !u.startsWith('https://') || new URL(u.replaceAll('&amp;', '&')).hostname === 'tramon.tsumind.com')) loi.push(`/security/: liên kết Kiểm chứng sai: ${kiemChung.join(' ')}`);
const stxt = readFileSync(join(dist, '.well-known/security.txt'), 'utf8');
if (KHO_HE.test(stxt) || !stxt.includes('Contact: mailto:security@tsumind.com') || !stxt.includes('Policy: https://tramon.tsumind.com/security/')) loi.push('security.txt: thiếu Contact security@tsumind.com hoặc Policy /security/');
// CSP của production (public/_headers -> dist/_headers): cho phép script cùng nguồn, không 'unsafe-inline'/'unsafe-eval'
const csp = readFileSync(join(dist, '_headers'), 'utf8').match(/Content-Security-Policy:\s*(.+)/)?.[1] ?? '';
const scriptSrc = csp.split(';').map((x) => x.trim()).find((x) => x.startsWith('script-src ')) ?? '';
if (!scriptSrc.split(/\s+/).includes("'self'")) loi.push(`_headers: CSP thiếu script-src 'self' (theme.js sẽ bị chặn): ${csp}`);
if (/'unsafe-(inline|eval)'/.test(csp)) loi.push(`_headers: CSP không được có 'unsafe-inline'/'unsafe-eval'`);
if (!existsSync(join(dist, 'theme.js'))) loi.push('thiếu dist/theme.js');
for (const l of loi) console.error('[check-dist] LỖI', l);
console.log(`[check-dist] ${loi.length} lỗi`);
process.exit(loi.length ? 1 : 0);
