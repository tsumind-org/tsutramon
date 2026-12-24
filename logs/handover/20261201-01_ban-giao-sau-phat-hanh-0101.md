# PHIẾU BÀN GIAO - Sau phát hành TsuTramon 26.12.0101 (P10 xuất CSV, PRO3, sửa hộp thoại chọn tệp)

- **Mã phiếu**: 20261201-01
- **Từ**: phiên tsutramon-89 - **Đến**: phiên kế tiếp của repo này
- **Thời điểm**: 01/12/2026 - **Trạng thái**: ĐÓNG
- **Nhánh git**: không có nhánh dang dở. Không file nào khoá. Máy chủ dự án vẫn chạy bản 2502 portable
  (`Downloads\tsutramon_26.11.2502_windows-x64`); gói 0101 x64 đã tải sẵn ở `Downloads\tsutramon_26.12.0101_windows-x64.zip`.

## 1. Trạng thái hiện tại

- Bản Latest: **TsuTramon `v26.12.0101`** (01/12/2026) - tên/logo TsuTramon/TsuMIND, xuất lịch sử CSV (P10), màn Pro 3.7.3
  (PRO3), sửa IFileDialog treo trên Windows 11 (luồng UI là MTA do `winrt::init_apartment()` ⇒ `CFileDialogEx` chạy trên luồng
  STA riêng; AKB ISS-20261201-1932-e61e). Vẫn kèm tệp `*_Lite.zip` tên cũ.
- Đã kiểm: SHA256SUMS 6/6, attestation 6/6, chữ ký manifest; 2502 → 0101 tự cập nhật thật trên Windows.
- VT arm64ec 1/72 Malwarebytes `Malware.Heuristic.2108` (x64/x86 0/72) - `docs/store/antivirus.md`.

## 2. Việc còn lại (từ trên xuống)

1. TM7b: TM5 (issuer `tsumind.com/oidc`), TK1 (tsumind-standards #134 ADR-0003), winget #477193, TM10 (email) - kiểm đầu phiên.
2. Phiếu TM1 scoop-bucket: có `tsutramon.json` ⇒ bỏ bản sao `*_Lite.zip` ở bản sau.
3. VT arm64ec: đo lại sau vài ngày; Malwarebytes ticket 8706403 (thêm SHA-256 0101 nếu cần).
4. Thử 2 nút Duyệt (Tùy chọn > Cửa sổ chính / Thanh tác vụ) trên Windows - cùng mã `CFileDialogEx` đã thử với Lưu.

## 3. Lưu ý / bẫy

- Workflow VirusTotal đưa Release về nháp khi có cờ: kiểm engine (`/api/v3/files/<sha>`), cờ quen ⇒ `gh release edit --draft=false --latest`.
- Website build cần `GITHUB_TOKEN=$(gh auth token --user tsudev-tsudev)` (API GitHub) và mạng tới `pkg.tsudev.com`.
- Thử Windows: `%TEMP%\tsutramon-thu\p10\thu_p10.ps1` (CSV + Pro), `%TEMP%\tsutramon-thu\capnhat\thu.ps1` (tự cập nhật).
  Khởi động bản thử có thể làm app của máy thoát - kiểm và mở lại sau khi thử.
- `curl -I` URL tải Release in JWT tạm của GitHub ⇒ hook Zero Secret Exposure báo; chỉ in mã HTTP.

## 4. File liên quan / đang khóa

| Đường dẫn | Lý do | Còn khóa? |
| --- | --- | --- |
| (không) | | Không |

## 5. Kết quả xử lý (mỗi phiên ghi một dòng)

- 01/12/2026 23:10 (tsutramon-41): mục 4 XONG (2 nút Duyệt ĐẠT trên gói x64 0101); mục 3 đo lại VT arm64ec 1/65 vẫn cờ Malwarebytes; mục 1-2 điều kiện chưa đạt (issuer cũ, #134/#477193 OPEN, TM10 chưa báo, scoop chưa có `tsutramon.json`). Phiếu vẫn MỞ.
- **24/12/2026 (tsutramon)**: Đóng: việc còn lại nằm ở `docs/PLAN.md` và `logs/STATE.md`.
