// Nội dung trang lấy trực tiếp từ các tệp .md của repo (một nguồn duy nhất cho tài liệu).
import { readFileSync } from 'node:fs';
import { dirname, join, normalize } from 'node:path';
import { Marked } from 'marked';

// GHLINK-MAY: gọi API lúc build để lấy bản phát hành mới nhất; trang không dẫn tới kho mã (PRODUCT_POLICY 3.10)
const REPO = 'tsumind-org/tsutramon';
export const SITE = 'https://tramon.tsumind.com';
export const THU_LIEN_HE = 'contact@tsumind.com';
export const THU_BAO_MAT = 'security@tsumind.com';

// GitHub của hệ không được lộ trên trang, kể cả từ dữ liệu lúc build (PRODUCT_POLICY 3.10 điểm 7a). check-dist.mjs quét lại dist/.
const CHU = '(?:tsumind-org|tsudev-org|tsudev-tsudev|tsumind-tsudev|tsumind-dev|nguyentrangtinhsu)';
const KHO_HE = new RegExp(`(?:https?://)?(?:[\\w-]+\\.)*github(?:usercontent)?\\.com/(?:orgs/|users/)?${CHU}(?![\\w-])[\\w./%-]*|(?<![\\w./@-])${CHU}/[\\w.-]+`, 'gi');
export const laKhoHe = (url: string): boolean => url.search(KHO_HE) >= 0;

// Gốc repo: build chạy trong thư mục website/ (npm run build), nên gốc là thư mục cha.
const GOC = normalize(join(process.cwd(), '..'));

/** Tệp .md của repo -> đường dẫn trên website. Tệp khác của repo chỉ hiện tên, không có liên kết. */
const TRANG_MD: Record<string, string> = {
  'Help.md': '/docs/faq/',
  'KhoGiaoDien.md': '/docs/skins/',
  'HuongDanTaoSkin.md': '/docs/create-skin/',
  'Plugin.md': '/docs/plugins/',
  'PhatTrienPlugin.md': '/docs/plugin-development/',
  'UpdateLog/update_log_vi.md': '/changelog/',
  'SECURITY.md': '/security/',
  'PRIVACY.md': '/privacy/',
  'NOTICE.md': '/license/',
  'LICENSE_VI.md': '/license/#ban-dich-giay-phep',
  'LICENSE': '/license/#giay-phep-nguyen-van',
  'README.md': '/',
};

export function docTep(duongDan: string): string {
  return readFileSync(join(GOC, duongDan), 'utf8').replace(/^﻿/, '');
}

/** Slug kiểu GitHub: chữ thường, bỏ dấu câu, khoảng trắng -> "-" (giữ chữ có dấu tiếng Việt). */
function slug(text: string): string {
  // Bỏ thẻ HTML lặp tới khi hết (một lượt có thể để lại thẻ ghép lồng như "<scr<b>ipt>")
  let s = text.toLowerCase().trim();
  for (let truoc = ''; truoc !== s; ) {
    truoc = s;
    s = s.replace(/<[^<>]*>/g, '');
  }
  return s.replace(/[^\p{L}\p{N}\s_-]/gu, '').replace(/\s/g, '-');
}

// Địa chỉ trên website; chuỗi rỗng = không có trang tương ứng, chỉ hiện chữ.
function viTriLienKet(href: string, tepMd: string): string {
  if (laKhoHe(href)) return '';
  if (/^(https?:|mailto:|#)/.test(href)) return href;
  const [duong, neo] = href.split('#', 2);
  const tuyetDoi = normalize(join(dirname(tepMd), decodeURI(duong))).replace(/\\/g, '/').replace(/\/$/, '');
  if (tuyetDoi.startsWith('Screenshots/')) return '/anh/' + tuyetDoi.slice('Screenshots/'.length);
  if (tuyetDoi === 'README.md' && neo) return '';   // trang chủ không có các mục của README
  const trang = TRANG_MD[tuyetDoi];
  if (trang) return neo ? `${trang.split('#')[0]}#${neo}` : trang;
  return '';
}

/** Liên kết ngoài = http(s) tới host khác trang này (so hostname, không so chuỗi đầu: "tramon.tsumind.com.evil.example" là ngoài). */
function laNgoai(href: string): boolean {
  if (!/^https?:/i.test(href)) return false;
  try {
    return new URL(href).hostname.toLowerCase() !== new URL(SITE).hostname;
  } catch {
    return true;   // URL hỏng: coi là ngoài (thêm rel="noopener noreferrer")
  }
}

/** Chuyển Markdown của repo sang HTML: sửa liên kết tương đối, thêm id cho tiêu đề, rel cho liên kết ngoài. */
export function renderMd(tepMd: string, opts: { boTieuDeDau?: boolean; boDongNgonNgu?: boolean; haCap?: boolean } = {}): { html: string; tieuDe: string } {
  // Đoạn chỉ dành cho người đọc trong kho mã: <!-- web:bo --> ... <!-- /web:bo -->
  let md = docTep(tepMd).replace(/<!-- web:bo -->[\s\S]*?<!-- \/web:bo -->/g, '');
  if (opts.boDongNgonNgu) md = md.replace(/^\*\*[^\n]*\|[^\n]*\*\*\s*\n/, '');
  const tieuDe = md.match(/^#\s+(.+)$/m)?.[1]?.trim() ?? '';
  if (opts.boTieuDeDau) md = md.replace(/^#\s+.+\n/m, '');
  const marked = new Marked({ gfm: true });
  const daDung = new Map<string, number>();   // id tiêu đề phải duy nhất trong trang (nhật ký lặp "Sửa lỗi", "Bảo mật"... mỗi bản)
  const idDuyNhat = (goc: string): string => {
    const n = (daDung.get(goc) ?? 0) + 1;
    daDung.set(goc, n);
    return n === 1 ? goc : `${goc}-${n}`;
  };
  marked.use({
    renderer: {
      heading({ tokens, depth }) {
        const text = this.parser.parseInline(tokens);
        const cap = Math.min(6, depth + (opts.haCap ? 1 : 0));
        return `<h${cap} id="${idDuyNhat(slug(text))}">${text}</h${cap}>\n`;
      },
      link({ href, title, tokens }) {
        const text = this.parser.parseInline(tokens);
        const dich = viTriLienKet(href, tepMd);
        if (!dich) return text;
        const ngoai = laNgoai(dich) ? ' target="_blank" rel="noopener noreferrer"' : '';
        return `<a href="${dich}"${title ? ` title="${title}"` : ''}${ngoai}>${text}</a>`;
      },
      image({ href, title, text }) {
        return `<img src="${viTriLienKet(href, tepMd)}" alt="${text}"${title ? ` title="${title}"` : ''} loading="lazy">`;
      },
    },
  });
  const html = (marked.parse(md, { async: false }) as string)
    .replace(/<table>/g, '<div class="bang"><table>')
    .replace(/<\/table>/g, '</table></div>')
    // Khối mã có thể cuộn ngang: cho nhận focus để cuộn bằng bàn phím (WCAG 2.1.1, axe scrollable-region-focusable)
    .replace(/<pre>/g, '<pre tabindex="0">')
    .replace(KHO_HE, 'TsuTramon');
  return { html, tieuDe };
}

interface GoiTai { loai: 'cai' | 'nen'; kienTruc: string; ten: string; url: string; sha256: string; kichThuoc: number }
export interface BanPhatHanh { tag: string; phienBan: string; ngay: string; urlBam: string; goi: GoiTai[] }

// Đường tải trên website; functions/_middleware.js chuyển 302 tới tệp đính kèm Release.
const taiQua = (the: string, ten: string): string => `/tai/${encodeURIComponent(the)}/${encodeURIComponent(ten)}`;

let boNho: Promise<BanPhatHanh> | undefined;

/** Bản phát hành mới nhất, lấy lúc build từ GitHub (SHA-256 từ SHA256SUMS.txt). */
export function banMoiNhat(): Promise<BanPhatHanh> {
  boNho ??= (async () => {
    const res = await fetch(`https://api.github.com/repos/${REPO}/releases/latest`, {
      // Có GITHUB_TOKEN (CI) thì xác thực: lượt ẩn danh 60/giờ chung IP runner hay hết ⇒ 403 build hỏng.
      headers: { Accept: 'application/vnd.github+json', 'User-Agent': 'tsutramon-website', ...(process.env.GITHUB_TOKEN && { Authorization: `Bearer ${process.env.GITHUB_TOKEN}` }) },
    });
    if (!res.ok) throw new Error(`GitHub API ${res.status}`);
    const r = await res.json() as { tag_name: string; published_at: string; assets: { name: string; browser_download_url: string; size: number }[] };
    const sums = r.assets.find((a) => a.name === 'SHA256SUMS.txt');
    const bang = new Map<string, string>();
    if (sums) {
      const txt = await (await fetch(sums.browser_download_url)).text();
      for (const dong of txt.split('\n')) {
        const m = dong.trim().match(/^([0-9a-f]{64})\s+\*?(.+)$/);
        if (m) bang.set(m[2], m[1]);
      }
    }
    // Có bộ cài thì chỉ đưa bộ cài: gói .zip trong Release là tệp kỹ thuật cho cập nhật trong ứng dụng và Scoop (ADR-0005 điểm 2).
    // Bản <= 26.12.0101 chưa có bộ cài nên vẫn hiện các gói .zip; bản sao tên cũ *_Lite.zip không hiện.
    const thuTu = ['x64', 'x86', 'arm64ec'];
    const goi: GoiTai[] = [];
    for (const a of r.assets) {
      const m = a.name.match(/_windows-(x64|x86|arm64ec)(-setup\.exe|\.zip)$/);
      if (!m) continue;
      goi.push({ loai: m[2] === '.zip' ? 'nen' : 'cai', kienTruc: m[1], ten: a.name, url: taiQua(r.tag_name, a.name), sha256: bang.get(a.name) ?? '', kichThuoc: a.size });
    }
    goi.sort((a, b) => a.loai.localeCompare(b.loai) || thuTu.indexOf(a.kienTruc) - thuTu.indexOf(b.kienTruc));
    const boCai = goi.filter((g) => g.loai === 'cai');
    if (!goi.length) throw new Error(`Bản ${r.tag_name} không có gói Windows nào`);
    return {
      tag: r.tag_name,
      phienBan: r.tag_name.replace(/^[Vv]/, '').replace(/-vn$/, ''),   // V26.11.1202-vn (cũ) và v26.11.DDNN (VERSIONING 2.2)
      ngay: new Date(r.published_at).toLocaleDateString('en-GB', { timeZone: 'Asia/Ho_Chi_Minh' }),   // DD/MM/YYYY giờ VN (DESIGN_SYSTEM mục 4)
      urlBam: sums ? taiQua(r.tag_name, sums.name) : '',
      goi: boCai.length ? boCai : goi,
    };
  })();
  return boNho;
}

const TEN_KIEN_TRUC: Record<string, string> = {
  x64: 'Windows 64-bit (x64)',
  x86: 'Windows 32-bit (x86)',
  arm64ec: 'Windows trên ARM (ARM64EC)',
};
export const tenGoi = (g: GoiTai): string => `${g.loai === 'cai' ? 'Bộ cài' : 'Bản di động (.zip)'} cho ${TEN_KIEN_TRUC[g.kienTruc]}`;
