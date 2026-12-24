# ADR-0005: Chỉ phát hành x64, thêm bộ cài .exe

- **Trạng thái**: ĐANG DÙNG - chủ dự án uỷ quyền chọn phương án (24/12/2026)
- **Ngày**: 24/12/2026
- **Liên quan**: phiếu KN5R; `.standards/docs/INSTALL_LOCATIONS.md` mục 3; ADR-0009 của bộ quy ước mục 2.2.1; ADR-0001 mục 3.2

## 1. Bối cảnh

- Trang Tải về chỉ đưa tệp `.zip` vì dự án chưa từng có bộ cài: `release.yml` chỉ đóng gói `.zip` và website liệt kê đúng những tệp đó.
- `TsuTramon.exe` cần `mfc140u.dll`, `msvcp140.dll`, `vcruntime140.dll`, `vcruntime140_1.dll` nhưng gói không kèm. Windows mới cài không có sẵn các tệp này
  nên không mở được app.
- Lượt tải bản 26.12.0101 tới 24/12/2026: x64 134, x86 27, ARM64EC 8 (gồm cả lượt tự kiểm và máy quét).

## 2. Quyết định

1. Chỉ dựng và phát hành **x64**. Windows 11 trên ARM chạy bản x64. Job `Build x86`, `Build ARM64EC` trong `build.yml` chỉ chạy tay
   (`kien_truc_phu`); giữ tên job vì ruleset của `main` còn đòi hai check này.
2. Người dùng chỉ thấy **một tệp**: bộ cài `tsutramon_<v>_windows-x64-setup.exe` (trang Tải về, trang chủ). Release vẫn kèm
   `tsutramon_<v>_windows-x64.zip` làm gói kỹ thuật cho cập nhật trong ứng dụng và Scoop; website không đưa gói này. Bỏ bản sao tên cũ `tsudev-trafficmonitor_*_Lite.zip`: kho Scoop đã chuyển sang tên mới.
3. Bộ cài dùng Inno Setup 6 (`packaging/windows/tsutramon.iss`), cài theo người dùng vào `%LOCALAPPDATA%\Programs\TsuMIND\TsuTramon`, không UAC.
   Cấu hình ở `%APPDATA%\TsuMIND\TsuTramon` (tới 26.12.2403: `%APPDATA%\tsutramon`); gỡ cài đặt giữ lại dữ liệu này.
4. Cả hai tệp kèm DLL chạy của Visual C++.
5. Cập nhật trong ứng dụng vẫn thay tệp tại chỗ từ gói `.zip`, rồi ghi lại số phiên bản trong danh sách ứng dụng của Windows
   (`UpdateInstall::SyncInstalledVersion`).
6. `tools/test_installer.ps1` cài, mở app, cài đè khi app đang chạy và gỡ, trên máy Windows của CI ở mọi PR và trước mỗi bản phát hành.

## 3. Hệ quả

- Bản x86 và ARM64EC đã cài (26.12.0101 trở về trước) nhận liên kết tới gói x64. Chúng chỉ tải gói về để người dùng tự giải nén nên không bị thay tệp sai
  kiến trúc. Windows 32-bit dừng ở 26.12.0101; plugin 32-bit phải đổi sang bản 64-bit.
- Bộ cài chưa ký Authenticode (chi phí 0): SmartScreen có thể cảnh báo, máy bật Smart App Control sẽ chặn (đã gặp thật 24/12/2026, sự kiện CodeIntegrity 3077, bản 26.12.2402). SignPath Foundation đòi
  giấy phép OSI (Anti 996 không thuộc), Azure Artifact Signing không mở cho cá nhân ở Việt Nam; đường miễn phí còn lại là Microsoft
  Store (gói MSIX, Store ký lại), cần tài khoản Partner Center của chủ dự án.
