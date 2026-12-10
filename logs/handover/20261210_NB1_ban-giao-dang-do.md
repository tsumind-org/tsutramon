# BÀN GIAO - Phase NB1 + HD-0098 (ĐÃ XONG 10/12/2026, PR #149 - chỉ còn là lịch sử)

- Nhánh `feat/nb1-du-lieu-o-thiet-bi` (worktree `../tsutramon-wt-nb1`). Phương án chủ dự án ĐÃ DUYỆT 10/12/2026 (mục 1).
- PR 0 xong: #148 đã gộp (deploy website là job của `website.yml`, đóng code scanning #15).

## 1. Phương án đã duyệt (không hỏi lại)
- Gỡ: `ProAuth.h`, `ProNet.h`, `ProRenewal.h`, `ProAccount.*`, `AccountSettingsDlg.*`, `SignInDlg.*`, tài nguyên `.rc`/`resource.h`,
  chuỗi `language/*.ini`, `.vcxproj*`, `stdafx.h` (WM_PRO_ACCOUNT_CHANGED), test `tests/Pro*`, `tests/fuzz/ProAuthFuzz.cpp` + corpus,
  bước tương ứng trong `build.yml`; `FORK_TSUMIND_*`, `FORK_VERSION_INFO_RAW_URL`; mục 4, 7 `allowlist-legacy.txt`.
- **Chủ dự án chốt: gỡ hẳn IP công cộng** (`GetInternetIp*` ở `Common.cpp:1012-1090`, 2 dòng `NetworkInfoDlg.cpp` mục 14-15 quanh
  dòng 221/497, `PUBLIC_IP_*`, ipify trong `FORK_TRUSTED_HOSTS`).
- Dọn một lần trên máy người dùng (không gọi mạng, có test): Credential Manager `tsudev/tsutramon/refresh_token`, tệp
  `tsudev_entitlement.jws`, `tsudev_jwks.json` trong thư mục cấu hình, mục `[tsudev_account]` (`CIniHelper::RemoveSection`).
- Bỏ thẻ "Tài khoản"; ô Chế độ ngoại tuyến sang Cài đặt chung (`IDD_GENERAL_SETTINGS_DIALOG`: nhóm "Ứng dụng" 7,7,145,90 - nới và
  đẩy các nhóm dưới); sửa chuỗi `IDS_OFFLINE_MODE_UPDATE_BLOCKED` (đang chỉ "Cài đặt > Tài khoản").
- Nút Ủng hộ: Cài đặt chung (cuối thẻ) + Giới thiệu (thay liên kết `IDC_STATIC_DONATE`), modal nguyên văn mẫu
  `UNG_HO_VA_MO_NGOAI_APP.md` mục 2.
- Mọi lối ra qua `CCommon::OpenExternal` (CHƯA viết): `ExternalLink::Check` → TaskDialog "Mở {dich} trên {mien}?", nút mặc định
  Huỷ, Esc = Huỷ, hiện URL; không được phép ⇒ không mở, ghi log scheme + host. Chỗ gọi: `LinkStatic.cpp:74`, `TsuTramon.cpp`
  (~1573-1587 Wiki/Hỏi đáp/Nhật ký). Mở thư mục/Task Manager giữ nguyên. `TsuTramon.cpp:734` mở `releases/latest` của
  `tsumind-org/tsutramon` thay vì link manifest. Liên kết người dịch (`AboutDlg.cpp:136-142`) thành chữ thường.
- ADR `docs/adr/0003-*.md` thay ADR-0002 (danh sách trắng + 2 repo ghi công; lệch mẫu: TaskDialog không có phông mono/in đậm tên miền).
- `network-egress.json` + `check-network-egress.sh` trong CI; `tools/check_urls.py`; `docs/THREAT_MODEL.md` (gồm rủi ro Scorecard cấu
  trúc #7-#11); PRIVACY/README/Help/AGENTS/UpdateLog/CHANGELOG; `website/src/pages/ung-ho.astro` bỏ khối Pro; phiếu `WEB`;
  "Kết quả" phiếu NB1R + HD-0098.

## 2. Đã làm trên nhánh
- `tsutramon/ExternalLink.h` + `tests/ExternalLinkTests.cpp` (55 phép kiểm ĐẠT, g++ ASan/UBSan) + `tests/fuzz/ExternalLinkFuzz.cpp`
  + corpus; bước CI thường/ASan trong `build.yml`. CÒN: bước fuzz CI (thay ProAuthFuzz), thêm header vào `.vcxproj`/`.filters`.

## 3. Ghi chú kỹ thuật
- `tsutramon.rc` là UTF-16 LE BOM + CRLF: sửa bằng Python (`encoding='utf-16'`, `newline=''`).
- `tools/check_i18n.py` đòi `English.ini` và `Vietnamese.ini` cùng khoá.

## 4. Kiểm chứng
- CI xanh; `git grep -iE "tsulic|pro_until|TsuBadge|ProPurchase|billing|tsumind\.com/pro|ipify|ProAccount"` (trừ `.standards/`,
  CHANGELOG, logs, ADR cũ) rỗng; thử thật Windows (nâng cấp từ 26.12.0101, modal Huỷ/Mở, hai nút Ủng hộ, chế độ máy bay).
