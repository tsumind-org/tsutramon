# Kiến trúc - tsutramon

## Thành phần

| Thành phần | Thư mục | Công nghệ |
| --- | --- | --- |
| Ứng dụng giám sát mạng/CPU/RAM | `tsutramon/` | C++ (MFC, Win32, Direct2D), MSBuild VS 2022 v143 |
| Giao diện plugin (API v8) | `include/PluginInterface.h` | C++ thuần ảo, DLL nạp từ thư mục `plugins` |
| Plugin mẫu | `PluginDemo/` | C++/MFC DLL |
| Đo nhiệt độ (chỉ bản đầy đủ, không phát hành) | `OpenHardwareMonitorApi/` | C++/CLI + LibreHardwareMonitor (MPL-2.0) |
| Website sản phẩm | `website/` | Astro (tĩnh), Cloudflare Pages |
| Công cụ kiểm và sinh tài sản | `tools/`, `scripts/` | Python 3, Bash, PowerShell |

## Mạng

Ứng dụng chỉ tự gọi mạng để cập nhật, mọi URL khai trong `tsutramon/ForkConfig.h`:

1. Kiểm tra cập nhật: tải `version_signed.xml` + chữ ký từ Releases của repo, xác minh ECDSA P-256 (Windows CNG) bằng khóa công khai nhúng sẵn.
2. Tải gói cập nhật khi người dùng đồng ý, kiểm SHA-256, thay tệp tại chỗ và tự mở lại (`UpdateInstall.h`).

Không tài khoản, không tra IP công cộng. Liên kết trang web: danh sách trắng `ExternalLink.h` + xác nhận (ADR-0003). Đường mạng khai ở `network-egress.json`.

`GetURL` chỉ nhận HTTPS, có timeout, giới hạn 1 MB, URL cuối sau chuyển hướng phải thuộc `FORK_TRUSTED_HOSTS`.

## Phân loại dữ liệu (SECURITY_BASELINE mục 2)

| Dữ liệu | Mức | Nơi lưu | Thời hạn |
| --- | --- | --- | --- |
| Cấu hình (`config.ini`), lịch sử lưu lượng | D1 | Máy người dùng (thư mục chương trình hoặc `%AppData%\TsuMIND\TsuTramon`; chỗ của bản cũ tự chép sang ở lần chạy đầu - `AppDataMigration.h`) | Do người dùng xóa |
| Dung lượng trống, tình trạng ổ đĩa, đường dẫn và kích thước đĩa ảo WSL (`DiskMonitor.cpp`, chỉ đọc) | D1 | Chỉ trong bộ nhớ, không ghi ra ngoài | Theo phiên chạy |
| Tên card mạng, IP, MAC (hiển thị) | D1 | Chỉ trong bộ nhớ, không ghi ra ngoài | Theo phiên chạy |

Không có tài khoản, không thu thập, không gửi dữ liệu người dùng đi đâu.

## Vị trí cài đặt (INSTALL_LOCATIONS, HD-0071, DP-0003)

| Loại | Chuẩn | Hiện tại |
| --- | --- | --- |
| Chương trình | `%LOCALAPPDATA%\Programs\TsuMIND\TsuTramon` | Bộ cài Inno Setup theo người dùng (`packaging/windows/tsutramon.iss`, ADR-0005): đúng chuẩn, không UAC. Bản di động `.zip`: người dùng tự chọn thư mục |
| Dữ liệu | `%APPDATA%\TsuMIND\TsuTramon` | Đúng chuẩn từ bản sau 26.12.2403 (Phase DL1); trước đó ở `%APPDATA%\tsutramon`, lần chạy đầu tự chép, chỗ cũ giữ tới TM11. Chế độ di động: cạnh chương trình |
| Tạm khi cập nhật | Cùng ổ với chương trình | `<thư mục chương trình>\.tsutramon-cap-nhat`, tự dọn ở lần mở kế |
| Lối tắt | Nhóm `TsuMIND` | Bộ cài: `TsuMIND\TsuTramon` ở Start Menu. Bản di động: không tạo |

Bản Microsoft Store (MSIX, ADR-0006): Windows cài vào thư mục chỉ đọc, dữ liệu ở thư mục riêng của gói, tự khởi động qua `StartupTask`.

Bản cài qua Scoop/winget: app không tự ghi đè tệp, chỉ hiện lệnh cập nhật. Chuẩn cho phép gọi ngầm trình quản lý gói; chưa làm vì
Scoop từ chối cập nhật khi app đang chạy.

## Chuỗi tin cậy bản phát hành

Tag có chữ ký SSH → `release.yml` (duyệt environment `release`) build → `SHA256SUMS.txt` + chứng thực build (attest-build-provenance) + `version_signed.xml` ký bằng secret `UPDATE_SIGNING_KEY` → Release nháp → VirusTotal sạch → job `cong-bo` công khai Release, sau đó nâng bản kê. Bản bị gắn cờ hoặc chưa quét được ở lại nháp, kèm Issue. Chi tiết: [SECURITY.md](../SECURITY.md).

## Nền tảng theo giai đoạn (LANGUAGE_SELECTION 5.3, ADR-0009)

- **Loại**: phần mềm desktop gắn thanh tác vụ Windows (đọc bộ đếm mạng/CPU/RAM của Windows).
- **Thứ tự**: Website → Windows. Giai đoạn hiện tại: **Windows** (website `tramon.tsumind.com` đã chạy; bộ cài `.exe`, gói `.zip`, Scoop; winget và Microsoft Store đang chuẩn bị). Chỉ `x64` (ADR-0005).
- **Android, iOS**: không áp dụng - sản phẩm là phần mở rộng thanh tác vụ Windows, không có bản tương đương trên điện thoại.
- **Linux, macOS**: dừng, chưa có lịch (chờ chủ dự án ấn định, ADR-0009 mục 4). Chưa từng phát hành, không có job CI cho hai nền tảng này.
- **Cổng sang giai đoạn kế**: không có - Windows là nền tảng duy nhất áp dụng.
- **Ngôn ngữ (5.2)**: giữ C++/MFC kế thừa (mục 8 điểm 5, không viết lại). Mã đọc dữ liệu không tin cậy (XML cập nhật, `skin.xml`) có fuzz
  (`tests/fuzz/`) + ASan; `/WX` có chọn lọc. Mô hình mối đe doạ: [THREAT_MODEL.md](THREAT_MODEL.md).

## Website sản phẩm (PRODUCT_POLICY 5.1)

- **Host**: `tramon.tsumind.com` (Astro tĩnh, Cloudflare Pages, `website/`).
- **Kiểu hero**: bố cục `trinh-dien` - ảnh chụp ứng dụng thật xếp lớp (cửa sổ chính, cửa sổ nổi, khay) trên hoạ tiết `duong-bieu-do` tĩnh.
- **Thứ tự khối trang chủ**: mở đầu `trinh-dien` → Tính năng → Ảnh chụp → An toàn từ khâu build tới cập nhật → Mã nguồn và giấy phép.
- **Trang riêng**: Tải về (nền tảng, cài bằng lệnh có nút chép, SHA-256, chứng thực), Hướng dẫn, Nhật ký, Bảo mật, Quyền riêng tư,
  Giấy phép, Góp ý. Không biểu mẫu gửi dữ liệu.
