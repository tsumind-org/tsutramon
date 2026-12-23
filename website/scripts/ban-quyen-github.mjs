// Chụp số liệu GitHub cho trang /license/ (phiếu 20261125-BQ1): tác giả, đồng tác giả, contributors của repo gốc
// TrafficMonitor + repo tsutramon, danh sách phiên bản (Release).
//
//   node scripts/ban-quyen-github.mjs           # tải, ghi src/data/ban-quyen.json + ảnh đại diện public/ban-quyen/anh/
//   node scripts/ban-quyen-github.mjs --check   # chỉ báo bản chụp có lệch GitHub không (exit 1 nếu lệch)
//
// Vì sao BẢN CHỤP đã commit (giống tsumind `scripts/eco-contributors.js`): trang là tệp tĩnh, CSP `img-src 'self'`
// `connect-src` không mở GitHub, người xem KHÔNG gọi GitHub (không lộ IP cho bên thứ ba), build không phụ thuộc mạng.
// Ảnh đại diện tải về 80 px (GitHub tự thu nhỏ, `?s=80`) và tự host. Action `.github/workflows/ban-quyen.yml` chạy
// hằng tuần, đổi thì đẩy nhánh + mở PR.
//
// Lọc (bài học AKB LES-20261125-1630-f807): bot (`type: Bot`, đuôi `[bot]`), tài khoản tự động GitHub không gắn
// `Bot` (ImgBotApp, claude, weblate...), tài khoản của chủ dự án (đã là "Tác giả"). Commit không gắn tài khoản GitHub
// (anon) không tính. Có `GITHUB_TOKEN` thì dùng (CI; máy cục bộ: `GITHUB_TOKEN=$(gh auth token) node ...`).
import { existsSync, mkdirSync, readFileSync, readdirSync, rmSync, writeFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const WEB = join(dirname(fileURLToPath(import.meta.url)), '..');
const OUT = join(WEB, 'src', 'data', 'ban-quyen.json');
const ANH = join(WEB, 'public', 'ban-quyen', 'anh');

// GHLINK-MAY: gọi API chụp số liệu; tệp dữ liệu chỉ ghi TEN, không ghi địa chỉ kho (PRODUCT_POLICY 3.10)
const REPO = 'tsumind-org/tsutramon';
const TEN = 'TsuTramon';
const REPO_GOC = 'zhongyang219/TrafficMonitor';
const TAC_GIA_GOC = 'zhongyang219';
/** Tài khoản GitHub của chủ dự án (TsuMIND) - hiện chung một chữ "Tác giả", không tính là contributor. */
const CHU_DU_AN = ['tsumind-dev', 'tsumind-tsudev', 'tsudev-tsudev', 'nguyentrangtinhsu', 'b4djl1h']; // TMNC-EXCEPTION: tên tài khoản cũ
/** Tài khoản tự động không phải người (GitHub không gắn `type: Bot`). */
const TU_DONG = ['imgbotapp', 'claude', 'copilot', 'github-actions', 'web-flow', 'actions-user', 'weblate', 'dependabot'];
const BO_QUA = new Set([...CHU_DU_AN, ...TU_DONG].map((l) => l.toLowerCase()));
const TRAN_TRANG = 20; // 2000 mục - trần an toàn, vượt là dừng chứ không lặp mãi
const LOGIN_RE = /^[A-Za-z0-9](?:[A-Za-z0-9-]{0,38})$/;

function loi(msg) {
  console.error(`[ban-quyen-github] LỖI: ${msg}`);
  process.exit(1);
}

function headers() {
  const h = { Accept: 'application/vnd.github+json', 'X-GitHub-Api-Version': '2022-11-28', 'User-Agent': 'tsutramon-website' };
  if (process.env.GITHUB_TOKEN) h.Authorization = `Bearer ${process.env.GITHUB_TOKEN}`;
  return h;
}

async function layJson(url) {
  const res = await fetch(url, { headers: headers(), signal: AbortSignal.timeout(20000) });
  if (res.status === 204) return { body: [], next: null };
  if (!res.ok) loi(`${url}: GitHub trả HTTP ${res.status} (${(await res.text()).slice(0, 200)})`);
  const next = /<([^>]+)>;\s*rel="next"/.exec(res.headers.get('link') || '');
  return { body: await res.json(), next: next ? next[1] : null };
}

async function layHet(url) {
  const all = [];
  for (let trang = 0; url; trang++) {
    if (trang >= TRAN_TRANG) loi(`${url}: quá ${TRAN_TRANG} trang`);
    const { body, next } = await layJson(url);
    if (!Array.isArray(body)) loi(`${url}: phản hồi không phải mảng`);
    all.push(...body);
    url = next;
  }
  return all;
}

const laNguoi = (c) => {
  const login = String(c.login || '');
  return LOGIN_RE.test(login) && c.type !== 'Bot' && !/\[bot\]$/i.test(login) && !BO_QUA.has(login.toLowerCase());
};

async function contributors(repo) {
  const ds = await layHet(`https://api.github.com/repos/${repo}/contributors?per_page=100`);
  return ds.map((c) => ({ login: String(c.login || ''), id: Number(c.id), type: c.type, hoSo: String(c.html_url || ''), commit: Number(c.contributions) || 0 }));
}

/** Tên hiển thị trên hồ sơ GitHub (có thể trống). */
async function tenHienThi(login) {
  const { body } = await layJson(`https://api.github.com/users/${encodeURIComponent(login)}`);
  const ten = typeof body.name === 'string' ? body.name.trim().slice(0, 80) : '';
  return ten && ten !== login ? ten : '';
}

/** Ngày theo giờ Việt Nam, DD/MM/YYYY. */
const ngayVN = (iso) => new Intl.DateTimeFormat('en-GB', { timeZone: 'Asia/Ho_Chi_Minh', day: '2-digit', month: '2-digit', year: 'numeric' }).format(new Date(iso));

async function phienBan() {
  const ds = await layHet(`https://api.github.com/repos/${REPO}/releases?per_page=100`);
  const latest = (await layJson(`https://api.github.com/repos/${REPO}/releases/latest`)).body;
  return ds
    .filter((r) => !r.draft && r.published_at)
    .sort((a, b) => b.published_at.localeCompare(a.published_at))
    .map((r) => {
      const tag = String(r.tag_name);
      if (!/^[A-Za-z0-9._-]{1,40}$/.test(tag)) loi(`tag lạ: ${tag}`);
      return {
        tag,
        ngay: ngayVN(r.published_at),
        moiNhat: tag === latest.tag_name,
        thuNghiem: Boolean(r.prerelease),
      };
    });
}

async function taiAnh(id) {
  if (!Number.isSafeInteger(id) || id <= 0) loi(`id tài khoản không hợp lệ: ${id}`);
  for (const ext of ['png', 'jpg']) if (existsSync(join(ANH, `${id}.${ext}`))) return `${id}.${ext}`;
  const res = await fetch(`https://avatars.githubusercontent.com/u/${id}?s=80&v=4`, { signal: AbortSignal.timeout(20000) });
  if (!res.ok) loi(`ảnh đại diện ${id}: HTTP ${res.status}`);
  const buf = Buffer.from(await res.arrayBuffer());
  if (buf.length > 200_000) loi(`ảnh đại diện ${id} quá lớn (${buf.length} byte)`);
  const ext = buf.subarray(0, 8).equals(Buffer.from([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a])) ? 'png'
    : buf[0] === 0xff && buf[1] === 0xd8 ? 'jpg' : loi(`ảnh đại diện ${id} không phải PNG/JPEG`);
  writeFileSync(join(ANH, `${id}.${ext}`), buf);
  return `${id}.${ext}`;
}

async function main() {
  const check = process.argv.includes('--check');
  const [goc, cuaMinh, dsPhienBan] = await Promise.all([contributors(REPO_GOC), contributors(REPO), phienBan()]);

  const chu = cuaMinh.filter((c) => CHU_DU_AN.includes(c.login.toLowerCase()));
  const tacGiaGoc = goc.find((c) => c.login === TAC_GIA_GOC) || loi(`không thấy ${TAC_GIA_GOC} trong contributors repo gốc`);
  const nguoi = (ds) => ds.filter(laNguoi).sort((a, b) => b.commit - a.commit || a.login.localeCompare(b.login));
  const dongGopGoc = nguoi(goc).filter((c) => c.login !== TAC_GIA_GOC);
  const dongGopMinh = nguoi(cuaMinh);

  // Mỗi người MỘT lần (người góp ở cả hai repo chỉ tải tên/ảnh một lần, chỉ đếm một lần trong N).
  const hoSo = new Map();
  for (const c of [tacGiaGoc, ...dongGopGoc, ...dongGopMinh]) hoSo.set(c.login, { id: c.id });
  if (!check) mkdirSync(ANH, { recursive: true });
  for (const [login, h] of hoSo) {
    h.ten = await tenHienThi(login);
    h.anh = check ? '' : await taiAnh(h.id);
  }
  const the = (c) => ({ login: c.login, hoSo: c.hoSo, ten: hoSo.get(c.login).ten, commit: c.commit, anh: hoSo.get(c.login).anh });

  const noiDung = {
    nguon: `GitHub REST /repos/{owner}/{repo}/contributors + /releases; scripts/ban-quyen-github.mjs`,
    tacGia: { ten: 'TsuMIND', repo: TEN, commit: chu.reduce((s, c) => s + c.commit, 0) },
    dongTacGia: { repo: REPO_GOC, ...the(tacGiaGoc) },
    // N trong "Author: TsuMIND + N Contributors" = mọi người KHÁC chủ dự án, đếm cả repo gốc (kể cả tác giả gốc).
    soContributors: hoSo.size,
    contributors: [
      { repo: REPO_GOC, ds: dongGopGoc.map(the) },
      { repo: TEN, ds: dongGopMinh.map(the) },
    ],
    phienBan: dsPhienBan,
  };

  // Đọc thẳng, bắt ENOENT - không kiểm existsSync trước (tránh kiểm-rồi-dùng, CodeQL js/file-system-race).
  let cu = null;
  try {
    cu = JSON.parse(readFileSync(OUT, 'utf8'));
  } catch (e) {
    if (e.code !== 'ENOENT') throw e;
  }
  const boNgay = (o) => (o ? JSON.stringify({ ...o, chupNgay: undefined }, (k, v) => (k === 'anh' ? undefined : v)) : '');
  const giongCu = boNgay(cu) === boNgay(noiDung);
  console.log(`N = ${noiDung.soContributors}; repo gốc ${dongGopGoc.length} (+ tác giả gốc), ${REPO} ${dongGopMinh.length}; ${dsPhienBan.length} phiên bản`);
  console.log(`Contributors: ${[...hoSo.keys()].join(', ')}`);
  if (check) {
    if (!giongCu) loi('bản chụp src/data/ban-quyen.json lệch GitHub - chạy lại không có --check');
    console.log('Bản chụp khớp GitHub.');
    return;
  }
  if (giongCu) {
    console.log('Không đổi - giữ nguyên tệp.');
  } else {
    noiDung.chupNgay = ngayVN(new Date().toISOString());
    writeFileSync(OUT, JSON.stringify({ chupNgay: noiDung.chupNgay, ...noiDung }, null, 2) + '\n');
    console.log(`Đã ghi ${OUT}`);
  }
  // Ảnh của người không còn trong danh sách: xoá (không giữ dữ liệu cá nhân thừa).
  const can = new Set([...hoSo.values()].map((h) => h.anh));
  for (const f of readdirSync(ANH)) if (!can.has(f)) rmSync(join(ANH, f));
}

await main();
