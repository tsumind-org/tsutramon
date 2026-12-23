# AGENTS.md - tsutramon

> **ĐỌC FILE NÀY ĐẦU TIÊN trong mọi phiên làm việc mới.**

## Phần A - Quy ước chung của hệ sinh thái (KHÔNG SỬA Ở ĐÂY)

Toàn bộ quy ước chung nằm trong bản sao chỉ-đọc tại
[`.standards/AGENTS.md`](.standards/AGENTS.md). `MUST` đọc file đó trước.

Bản quy ước repo này đang dùng: xem [`.standards-version`](.standards-version).

| Cần gì | Đọc file nào |
| --- | --- |
| Điểm vào, nguyên tắc chung | `.standards/AGENTS.md` |
| Quy trình phiên, khóa file, bàn giao | `.standards/docs/AGENT_PROTOCOL.md` |
| Bảo mật bắt buộc | `.standards/docs/SECURITY_BASELINE.md` |
| Quy tắc `.gitignore` | `.standards/docs/GITIGNORE_POLICY.md` |
| Nhánh, commit, PR, phát hành | `.standards/docs/GIT_WORKFLOW.md` |
| Phiên bản, CHANGELOG | `.standards/docs/VERSIONING.md` |
| Giao diện và token (website) | `.standards/docs/DESIGN_SYSTEM.md` |
| Logo, favicon, icon ứng dụng | `.standards/docs/BRAND_ASSETS.md` |
| tsumind.com, ảnh đại diện, trang hồ sơ | `.standards/docs/ECOSYSTEM_IDENTITY.md` |
| Cấu trúc thư mục | `.standards/docs/PROJECT_STRUCTURE.md` |
| Chọn ngôn ngữ, framework | `.standards/docs/LANGUAGE_SELECTION.md` |
| Kiểm thử và chất lượng mã | `.standards/docs/TESTING_QUALITY.md` |
| Khả năng truy cập | `.standards/docs/ACCESSIBILITY.md` |

`MUST NOT` sửa bất kỳ file nào trong `.standards/`. Cập nhật bằng `scripts/sync-standards.sh --ref <nhãn>`.

## Phần B - Riêng của repo này

### B.1. Repo này là gì

- **Loại**: phần mềm desktop Windows (C++/MFC) + website sản phẩm tĩnh (Astro, `website/`).
- **Hình trạng**: A (ứng dụng đơn), giữ bố cục thư mục của mã kế thừa - xem B.4.
- **Stack**: C++17/20, MFC, Win32, MSBuild (VS 2022 v143); website Astro + Cloudflare Pages. Chi tiết: [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md).
- **Thứ tự nền tảng** (ADR-0009, `LANGUAGE_SELECTION.md` 5.3): Website → Windows (chỉ `x64`: bộ cài `.exe`, `.zip`, Scoop/winget - ADR-0005 của repo); Linux/macOS dừng - chưa có
  lịch; Android/iOS không áp dụng (phần mở rộng thanh tác vụ Windows); đang ở Windows. Chi tiết `docs/ARCHITECTURE.md`.
- **Đường mạng** (ADR-0008): chỉ E1 (bản kê phiên bản đã ký) và E2 (tải gói), khai ở `network-egress.json`; liên kết ngoài qua
  `CCommon::OpenExternal` (ADR-0003 của repo).
- **Website sản phẩm** (`PRODUCT_POLICY.md` 5.1): `tramon.tsumind.com`; bố cục khai ở `docs/ARCHITECTURE.md`.
- **Token nền tảng** (`SECURITY_BASELINE.md` 12.6): tầng 0 job `deploy` của workflow "Website" + Environment `production`; khẩn cấp từ máy
  `scripts/deploy-website.sh` (tầng 1 bó `cloudflare-tsumind-pages`, có trong kho `tsu-kv`; `--kiem` chỉ đọc trước); không có tầng 2.
- **Mức phân loại dữ liệu cao nhất**: D1 (cấu hình và lịch sử lưu lượng cục bộ trên máy người dùng; không gửi đi đâu).
- **Người liên hệ khi có sự cố**: chủ dự án TsuMIND (repo thuộc Organization `tsumind-org`, quản trị qua team `@tsumind-org/maintainers`).

### B.2. Chạy trong 5 phút

```bash
# Kiểm tra nhanh (Linux/WSL): URL, Việt hóa, cổng kiểm quy ước
python3 tools/check_urls.py && python3 tools/check_i18n.py && bash scripts/check-standards.sh
# Build ứng dụng: chỉ qua GitHub Actions (build.yml) hoặc Windows + VS 2022:
#   msbuild tsutramon_Lite.sln -p:Configuration="Release (lite)" -p:Platform=x64
# Website
cd website && npm ci && npm run build
```

### B.3. Ranh giới sở hữu file

| Vùng | Chủ sở hữu / quy tắc |
| --- | --- |
| `LICENSE`, `LICENSE_CN` | Giữ nguyên văn (giấy phép Anti 996 điều 1), `MUST NOT` sửa |
| `tsutramon/tinyxml2/`, `OpenHardwareMonitorApi/LibreHardwareMonitorLib.*` | Mã bên thứ ba, giữ nguyên thông báo bản quyền |
| `tsutramon/ForkConfig.h` | Nơi duy nhất khai URL của ứng dụng (`tools/check_urls.py` canh) |
| `assets/brand/source/` | Ảnh gốc logo (nguồn duy nhất của mọi logo/icon/favicon); đổi logo: xem `assets/brand/README.md` |
| `assets/brand/*.{png,webp,avif}`, `tsutramon/res/tsutramon.ico`, `notifyicon*.ico` (icon khay), `about_background_hd.bmp`, `website/public/` (favicon, icon PWA, og-image, `brand/`) | Sản phẩm sinh từ `tools/brand/build_brand.py`, không sửa tay |
| `tsutramon/skins/01_*` … `05_*` (skin TsuMIND) | Sinh từ `tools/skin_assets/*.py`, không sửa tay. Tên thư mục skin theo mẫu `<NN>_<TenMoTa>_<Sang\|Toi>`; đổi tên phải thêm vào `LegacyNames::kSkinRenames` + test |
| `tools/keys/update_signing_pub.pem` | Khóa công khai; khóa bí mật chỉ ở secret `UPDATE_SIGNING_KEY` (environment `release`) |

### B.4. Điểm lệch chuẩn đã biết

| Lệch ở đâu | Vì sao | Kế hoạch |
| --- | --- | --- |
| PROJECT_STRUCTURE: không có `src/`, `assets/`; mã ở `tsutramon/`, `include/`, script ở `tools/` | Bản phái sinh của mã C++/MFC có sẵn; dồn vào `src/` làm hỏng `.vcxproj`/`.sln` và khó đối chiếu với mã gốc (25/11/2026 chỉ đổi tên thư mục `tsudev-trafficmonitor/` → `tsutramon/`, ADR-0001 mục 3.5) | Giữ bố cục; script mới đặt trong `tools/` |
| TESTING_QUALITY: test tự động C++ phủ logic thuần của kênh cập nhật (`tests/UpdateSecurityTests.cpp`), tự tải gói + kiểm SHA-256 (`tests/UpdateDownloadTests.cpp`, tải gói phát hành thật) và cài tại chỗ, hoàn tác và tự mở lại (`tests/UpdateInstallTests.cpp`, gói phát hành thật), phân tích XML (`tests/XmlParsingTests.cpp`, mọi skin.xml thật), di trú tên (`tests/LegacyNamesTests.cpp`), thu vào mép (`tests/EdgeDockTests.cpp`), huy hiệu bản cũ (`tests/UpdateGateTests.cpp`), cảnh báo ổ đĩa (`tests/DiskHealthTests.cpp`), xuất lịch sử CSV (`tests/HistoryCsvTests.cpp`), danh sách trắng liên kết ngoài (`tests/ExternalLinkTests.cpp`), xoá dữ liệu tài khoản cũ (`tests/LegacyAccountCleanupTests.cpp`), tương phản icon khay (`tools/check_tray_icons.py`) - kèm ASan và 3 harness fuzz (`tests/fuzz/`); chưa phủ giao diện MFC | Mã giao diện MFC kế thừa khó tách để test; CI còn build `/WX` có chọn lọc + CodeQL + kiểm Việt hóa/URL/chữ bị cắt + build tái lập (build 2 lần, so SHA-256) | Logic thuần mới tách vào header không phụ thuộc MFC (như `UpdateSecurity.h`, `UpdateDownload.h`, `XmlParsing.h`, `ExternalLink.h`) và thêm test vào `tests/` (job "Kiểm thử C++" trong build.yml) |
| INSTALL_LOCATIONS: dữ liệu ở `%APPDATA%\tsutramon` thay vì `%APPDATA%\TsuMIND\TsuTramon` | Vị trí của các bản đã phát hành | Đổi ở PR riêng, kèm bước chép và test nâng cấp |
| LANGUAGE_SELECTION: C++/MFC | Kế thừa | Không đổi |
| BRAND_ASSETS mục 15-16: logo sản phẩm riêng `assets/brand/source/logo-tsutramon.png` = **chú cú viền trắng, nền trong suốt** (HD-0119 10/12/2026, tách khỏi ô xanh của ảnh thô SK1 ở `source/raw/` bằng `tools/brand/prepare_source.py`), sinh lại mọi icon/favicon/og bằng `tools/brand/build_brand.py`; không cắt vào cú ở cỡ nào; icon hệ điều hành đặt cú trên ô xanh đặc | Giữ dây chuyền một-ảnh-gốc riêng của sản phẩm (icon khay nhiều kiểu, ảnh hộp Giới thiệu, skin Logo/Đồ thị) thay vì chép `dist/` chung | Đổi logo ⇒ `assets/brand/README.md` mục Đổi logo |

### B.5. Việc riêng của repo cần biết trước khi sửa

- Giấy phép Anti 996: mọi bản phân phối kèm `LICENSE`, `LICENSE_CN`, `NOTICE.md` (release.yml đóng gói sẵn).
- `tsutramon/tsutramon.rc`, `OpenHardwareMonitorApi/app.rc` là **UTF-16 LE có BOM**; script `.ps1` có tiếng Việt lưu UTF-8 có BOM.
- Không push thẳng `main`: nhánh → PR → CI → squash merge. PR của máy tự duyệt + gộp theo `.standards/docs/AGENT_PROTOCOL.md`
  mục 6.3.1 (công cụ `duyet-pr.py --gop` chạy đứng riêng; tệp nhạy cảm thêm `--ra-doc-lap`, ADR-0024). Phát hành: README mục "Phát hành (người bảo trì)".
- Bật hook chặn secret: `git config core.hooksPath .githooks` (cần `gitleaks`).
