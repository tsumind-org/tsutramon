# ADR-0006: Bản Microsoft Store (MSIX)

- **Trạng thái**: ĐANG DÙNG - chủ dự án mở tài khoản Partner Center và giao làm gói (24/12/2026)
- **Ngày**: 24/12/2026
- **Liên quan**: ADR-0004, ADR-0005; `.standards/docs/DISTRIBUTION_TRUST.md` 1.1; `docs/store/antivirus.md`

## 1. Bối cảnh

Bộ cài `.exe` chưa ký nên bị SmartScreen cảnh báo và một số antivirus báo nhầm. Microsoft Store ký lại gói MSIX bằng chứng thư của Microsoft, không
mất phí, và là đường ký miễn phí duy nhất dự án dùng được.

## 2. Quyết định

1. Nộp gói MSIX x64 lên Store. Danh tính gói do Partner Center cấp, khai một chỗ ở khoá `msix` của `packaging/package.json` và **không đổi**. Mã Store
   `9PNWDPHWTR13`.
2. `tools/make_msix.ps1` dựng gói chưa ký từ đúng thư mục tệp của gói `.zip`. `tools/test_msix.ps1` ký một bản sao bằng chứng thư tạm rồi cài, mở, thoát và
   gỡ trên CI ở mọi PR. Tệp nộp Store là artifact của job "Build x64" trên `main`.
3. Cùng một `TsuTramon.exe` cho mọi kênh; ứng dụng nhận ra mình chạy trong gói lúc chạy (`StoreApp.h`).
4. Trong bản Store:
   - ứng dụng không tự thay tệp và không bị khoá khi có bản mới; chỉ gắn huy hiệu và nhắc cập nhật trong Store (như Scoop, ADR-0004 điểm 5);
   - khởi động cùng Windows dùng `StartupTask`, tắt sẵn. Khoá Run trong gói bị ảo hoá nên không có tác dụng;
   - cấu hình và lịch sử nằm trong thư mục riêng của gói.

## 3. Hệ quả

- **Gỡ bản Store thì Windows xoá luôn cấu hình và lịch sử** trong thư mục của gói, khác bộ cài `.exe`.
- Máy đã có `%APPDATA%\TsuMIND\TsuTramon` của bản `.exe` thì bản Store dùng tiếp cấu hình đó; tệp này không mất khi gỡ bản Store. Chỉ có
  `%APPDATA%\tsutramon` (tới 26.12.2403) thì bản Store chép vào thư mục riêng của gói (`LocalState`), chỗ cũ còn nguyên. Ghi thẳng vào `LocalState`,
  không trông vào ảo hoá `%APPDATA%`: máy đã có `%APPDATA%\TsuMIND` của ứng dụng khác thì Windows ghi ra ngoài gói (thử trên CI 24/12/2026).
- Đang dùng bản Store 26.12.2402 mà cài thêm bản `.exe` có cấu hình ở chỗ mới: bản Store kế tiếp dùng chung chỗ của bản `.exe`; dữ liệu riêng
  trước đó còn trong gói, không hiện nữa. Chấp nhận vì tổ hợp hiếm và không mất tệp.
- Thư mục cài chỉ đọc nên bản Store không thêm được plugin hay giao diện tự làm. Ai cần thì dùng bộ cài `.exe`.
- Không chạy song song với bản `.exe` (cùng mutex).
- Microsoft duyệt mỗi bản, thường 1-3 ngày làm việc; bản Store có thể ra sau GitHub.
- Tên `TsuTramon` trên Store được giữ tới khoảng 24/03/2027; phải nộp bản đầu trước ngày đó.
