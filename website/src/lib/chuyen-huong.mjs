// Chuyển hướng của website, chạy ở functions/_middleware.js (Cloudflare Pages); check-dist.mjs kiểm từng đường.
// Đường dẫn đã công bố là hợp đồng (URL_AND_UI_TERMS.md, HD-0245): app đã cài, README và kết quả tìm kiếm còn dùng nên 301 giữ
// VĨNH VIỄN. Chỉ thêm dòng; không xoá, không dùng lại đường dẫn cũ cho nội dung khác.
const HOST = 'tramon.tsumind.com';
// Tên miền cũ, giữ đường dẫn + truy vấn (ADR-0001 mục 3.6). KHÔNG gỡ: bản app <= 26.11.1202 còn trỏ tới.
const HOST_CU = 'trafficmonitor.tsudev.com';

export const DUONG_DAN_CU = {
  '/tai-ve/': '/download/',
  '/huong-dan/': '/docs/',
  '/huong-dan/hoi-dap/': '/docs/faq/',
  '/huong-dan/kho-giao-dien/': '/docs/skins/',
  '/huong-dan/tu-lam-giao-dien/': '/docs/create-skin/',
  '/huong-dan/plugin/': '/docs/plugins/',
  '/huong-dan/phat-trien-plugin/': '/docs/plugin-development/',
  '/nhat-ky/': '/changelog/',
  '/bao-mat/': '/security/',
  '/quyen-rieng-tu/': '/privacy/',
  '/ban-quyen/': '/license/',
  '/ung-ho/': '/', // UNGHO-MAY: trang đã bỏ (ADR-0047), app cũ còn mở đường dẫn này nên chuyển về trang chủ
};

// Nút tải dẫn /tai/<thẻ>/<tệp> trên chính website (HD-0248); tệp cài chỉ nằm ở Release, website không giữ bản sao.
// GHLINK-MAY: đích chuyển hướng tải tệp đính kèm Release, không hiện trên trang
const KHO_TEP = 'https://github.com/tsumind-org/tsutramon/releases/download';
const TAI = /^\/tai\/([Vv]\d+(?:\.\d+)*(?:-vn)?)\/([A-Za-z0-9][A-Za-z0-9_-]*(?:\.[A-Za-z0-9_-]+)*)$/;

/** @param {string | URL} dia @returns {{ status: 301 | 302, location: string } | null} */
export function chuyenHuong(dia) {
  const url = new URL(dia);
  const tai = TAI.exec(url.pathname);
  if (tai) return { status: 302, location: `${KHO_TEP}/${tai[1]}/${tai[2]}` };
  const khoa = url.pathname.endsWith('/') ? url.pathname : `${url.pathname}/`;
  const moi = Object.hasOwn(DUONG_DAN_CU, khoa) ? DUONG_DAN_CU[khoa] : null;
  if (!moi && url.hostname !== HOST_CU) return null;
  if (moi) url.pathname = moi;
  if (url.hostname === HOST_CU) { // gộp đổi tên miền + đổi đường dẫn vào MỘT chặng
    url.hostname = HOST;
    url.protocol = 'https:';
    url.port = '';
  }
  return { status: 301, location: url.toString() };
}
