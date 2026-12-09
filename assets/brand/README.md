# Thương hiệu tsutramon

Một ảnh gốc, một script, mọi logo/icon/favicon sinh ra từ đó. **Không sửa tay** sản phẩm sinh ra.

| Tệp | Là gì |
| --- | --- |
| `source/raw/logo-tsutramon-raw.png` | **Ảnh thô** chủ dự án đưa (10/12/2026, SK1): ô vuông bo góc chú cú xanh lam trên nền sáng có bóng đổ, 1408x768. Giữ nguyên để truy nguồn và làm lại. |
| `source/logo-tsutramon.png` | **Ảnh gốc** 1024x1024 RGBA nền trong suốt, sinh từ ảnh thô bằng `tools/brand/prepare_source.py` (khớp hình học ô bo góc + siêu phân giải EDSR x4). Nguồn duy nhất của mọi sản phẩm bên dưới. |
| `brand.json` | Cấu hình: ô cắt dấu hiệu thu gọn, màu nền đặc/màu nhấn, tham số tách nền (chỉ cho ảnh gốc kiểu cũ nền đen) |
| `fonts/BeVietnamPro-*.ttf` | Phông vẽ chữ lên og-image và ảnh hộp thoại Giới thiệu (SIL OFL 1.1, `fonts/OFL.txt`) |
| `logo-tsutramon.{png,webp,avif}` | Logo đầy đủ, **nền trong suốt**, 1024x1024 (sinh ra) |
| `mark-tsutramon.{png,webp,avif}` | Dấu hiệu thu gọn: mặt cú phóng to cắt từ logo, ô bo góc 512x512 - dùng cho icon <= 40 px (sinh ra) |

## Sinh lại

```bash
python3 -m venv .venv && .venv/bin/pip install "pillow>=11.3" numpy scipy
.venv/bin/python tools/brand/build_brand.py            # ~2 phút (nén PNG/AVIF mức cao)
.venv/bin/python tools/brand/build_brand.py --check    # chỉ kiểm, không ghi
# Skin mang logo và dấu hiệu nhỏ trên skin đồ thị (cần phông Segoe UI cho ảnh xem trước):
cd tools/skin_assets && ../../.venv/bin/python make_skins.py --font /mnt/c/Windows/Fonts/segoeui.ttf --only 02_LogoTsuTramon_Toi \
  && ../../.venv/bin/python make_skins_dothi.py --font /mnt/c/Windows/Fonts/segoeui.ttf
```

Sản phẩm: icon ứng dụng `tsutramon/res/tsutramon.ico` (16-256; <= 40 px dùng dấu hiệu thu gọn, <= 20 px ô cắt
chặt hơn cho mắt to), icon vùng thông báo (khay) `notifyicon{,2,3,4,5}.ico` (16-64: mặt cú màu cho taskbar tối/sáng, cú khoét
trắng/đen đơn sắc, cú tròn viền xanh lơ - các kiểu trong "Đổi Icon khay hệ thống"), ảnh đầu hộp thoại Giới thiệu `about_background_hd.bmp`, và trong `website/public/`: `favicon.ico`
(16-256), `favicon-{16,32,96}x*.png`, `apple-touch-icon.png` (180, nền đặc), `android-chrome[-maskable]-{192,512}x*.png`
(maskable chừa vùng an toàn 80%), `og-image.png` (1200x630), `brand/{logo,mark}-tsutramon.{png,webp,avif}`.

## Đổi logo

1. Đặt ảnh thô vào `source/raw/logo-tsutramon-raw.png` rồi tạo ảnh gốc trong suốt (bỏ nền sáng + bóng đổ, mép là
   đường cong toán học nên không viền trắng, không vỡ hạt):

   ```bash
   .venv/bin/pip install "opencv-contrib-python-headless>=4.10,<5"     # OpenCV 5 không đọc được mô hình .pb
   curl -sSLo /tmp/EDSR_x4.pb https://raw.githubusercontent.com/Saafke/EDSR_Tensorflow/master/models/EDSR_x4.pb
   .venv/bin/python tools/brand/prepare_source.py --raw assets/brand/source/raw/logo-tsutramon-raw.png --sr-model /tmp/EDSR_x4.pb
   ```

   Script kiểm SHA-256 ghim của mô hình (không commit, 38 MB); EDSR trên CPU mất ~7 phút. Bỏ `--sr-model` thì phóng LANCZOS.
   Logo dạng khác (không phải ô bo góc) ⇒ thay ảnh gốc trực tiếp bằng PNG vuông >= 1024 px nền trong suốt.
2. Đo lại `mark_box` / `mark_small_box` trong `brand.json` (ô vuông quanh mặt cú; ô nhỏ chặt hơn cho mắt to ở 16-20 px).
3. Chạy `build_brand.py` + sinh lại skin như trên, xem icon ở 16/32/48 px, `tools/check_tray_icons.py` (>= 3:1) và og-image,
   rồi commit ảnh thô, ảnh gốc lẫn sản phẩm.

## Vì sao không có SVG

Logo là ảnh minh họa có chuyển màu và tia sáng; dò nét ra SVG làm mất chi tiết rõ rệt. Thay vào đó website dùng
`<picture>` AVIF -> WebP -> PNG (component `website/src/components/AnhThuongHieu.astro`), mọi cỡ icon thu nhỏ bằng LANCZOS
từ bản gốc kèm làm nét nhẹ ở cỡ <= 48 px, nên hiển thị sắc nét trên màn hình mật độ cao.

## Quy ước

Lệch BRAND_ASSETS (logo sản phẩm riêng thay dấu hiệu cú chung) - ghi ở `AGENTS.md` mục B.4.
