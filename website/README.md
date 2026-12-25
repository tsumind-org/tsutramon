# Website tramon.tsumind.com

Trang sản phẩm của tsutramon: [Astro](https://astro.build) dựng trang tĩnh; JavaScript phía trình duyệt chỉ có
`public/theme.js` (bộ chọn giao diện Sáng/Tối/Hệ thống ở chân trang, mặc định Tối, khóa `tsudev-theme` như tsumind.com (TMNC-EXCEPTION: khoá chung ECOSYSTEM_IDENTITY mục 3);
nạp chặn trong `<head>`, CSP `script-src 'self'`, không script nội tuyến),
host trên Cloudflare Pages (dự án `tsutramon`).

* Nội dung tài liệu lấy trực tiếp từ các tệp `.md` ở gốc repo (`Help.md`, `KhoGiaoDien.md`, `SECURITY.md`...), ảnh từ `Screenshots/`
  - sửa tài liệu ở đó, không sửa trong `website/`.
* Thông tin bản phát hành (phiên bản, liên kết, SHA-256) lấy từ GitHub Releases lúc build.
* Tài sản thương hiệu (`public/favicon*`, `apple-touch-icon.png`, `android-chrome-*`, `og-image.png`, `brand/`) sinh bằng
  `tools/brand/build_brand.py` từ ảnh gốc `assets/brand/source/`; không sửa tay. Trang dùng `<AnhThuongHieu>` (AVIF -> WebP -> PNG).
* Đường dẫn cũ và nút tải `/tai/<thẻ>/<tệp>`: quy tắc ở `src/lib/chuyen-huong.mjs`, chạy trong `functions/_middleware.js`. Chỉ thêm, không xoá.
* Trang không được lộ địa chỉ kho mã (PRODUCT_POLICY 3.10): đoạn chỉ dành cho người đọc trong repo bọc bằng `<!-- web:bo -->` ... `<!-- /web:bo -->`
  (đặt dấu mở ở cuối dòng trước nếu dòng sau là mục danh sách). `check-dist.mjs` chặn nếu còn sót, và kiểm liên kết nội bộ, neo, sitemap, chuyển hướng.
* Font Be Vietnam Pro tự host (SIL OFL 1.1), token màu sao nguyên văn từ `tsumind-standards/tokens/tokens.css`.
* Header bảo mật (HSTS, CSP chặt, `X-Frame-Options: DENY`...) ở `public/_headers`; `security.txt` ở `public/.well-known/`.
  `scripts/check-dist.mjs` chạy sau mỗi lần build để kiểm tra title, `og:site_name`, canonical, độ dài mô tả và chặn CSS/JS nội tuyến.

```bash
cd website
npm ci
npm run dev       # xem thử ở http://localhost:4321
npm run build     # dựng vào dist/ và kiểm tra
npm run check:a11y   # axe-core WCAG 2.2 AA mọi trang, Sáng + Tối (lần đầu: npx playwright install chromium)
npm run check:theme  # bộ chọn giao diện trong Chromium, với CSP của production
../scripts/deploy-website.sh --kiem   # chỉ đọc: đúng tài khoản Cloudflare, dự án Pages, đủ tên miền
npm run deploy                         # = ../scripts/deploy-website.sh: kiểm như trên, build, deploy (chỉ khẩn cấp)
# Production deploy qua CI (tầng 0, ADR-0003): job `deploy` của workflow "Website" chạy sau khi build xanh trên main, dùng secret
# CLOUDFLARE_API_TOKEN của environment `production`. Từ máy: bó cloudflare-tsumind-pages trong kho, script tự gọi tsu-kv
# (ADR-0058 bộ quy ước; Account API token, Cloudflare Pages: Edit + CLOUDFLARE_ACCOUNT_ID). Không token riêng dự án. KHÔNG dùng `wrangler login` chung.
# Dự án Pages: tsudev-trafficmonitor (giữ tên, hạ tầng đang chạy); tên miền tramon.tsumind.com + tramon.tsudev.com
# (gắn ở Cloudflare: Pages > dự án > Custom domains; tên cũ giữ tới TM11). TMNC-EXCEPTION: tên dự án Pages/tên miền cũ.
```

Sau mỗi lần phát hành bản mới, chạy lại `npm run deploy` để trang cập nhật phiên bản và mã SHA-256.
