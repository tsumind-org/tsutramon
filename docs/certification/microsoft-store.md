# Hồ sơ Microsoft Store

Kênh ký miễn phí của TsuTramon (ADR-0006). Bảng dưới là giá trị điền ở Partner Center; sửa ở đây trước, điền sau.

- **Tài khoản**: cá nhân TsuMIND, dùng chung cho mọi app của hệ, tạo 24/12/2026.
- **Phí**: 0 đồng. Nguyên văn trên storedeveloper.microsoft.com, đối chiếu 24/12/2026: "To publish on the Microsoft Store, you need a developer
  account. Both individual developers and companies can register for free. Publishing is free, and Microsoft takes a percentage of paid app revenue."
- **Mã Store**: `9PNWDPHWTR13`. Tên `TsuTramon` giữ từ 24/12/2026, phải nộp bản đầu trong 3 tháng.
- **Trạng thái**: submission 1 (26.12.2402) đã nộp 24/12/2026, đang chờ Microsoft duyệt. Bản Store không tự thay tệp nên không dính lỗi cập nhật
  của 26.12.2402; duyệt xong thì nộp 26.12.2403 trở lên.

## 1. Giá trị điền

| Trang | Trường | Giá trị | Nguồn |
| --- | --- | --- | --- |
| Pricing and availability | Markets, Audience | Mọi thị trường, công khai | |
| Pricing and availability | Base price | USD - United States, 0 | `PRODUCT_POLICY.md` mục 3 |
| Properties | Category | Utilities + tools | |
| Properties | Personal information | Yes, `https://tramon.tsumind.com/privacy/` | Chính sách Store 10.5.1 buộc mọi ứng dụng Win32 khai trang quyền riêng tư (đối chiếu 24/12/2026); ứng dụng hiện địa chỉ IP, MAC trên máy, không gửi đi |
| Properties | Website | `https://tramon.tsumind.com/` | |
| Properties | Support contact info | `https://tramon.tsumind.com/feedback/` | |
| Properties | Sao lưu dữ liệu lên OneDrive | Không chọn (trang tự chọn sẵn, phải bỏ) | dữ liệu chỉ nằm trên máy |
| Properties | Generative AI, mua hàng ngoài Store | Không chọn | ứng dụng không có tính năng này |
| Age ratings | App type | All Other App Types | tiện ích, không có nội dung người dùng hay giao tiếp |
| Packages | Gói | artifact `tsutramon_microsoft-store_<commit>` của job "Build x64" trên `main` | `tools/make_msix.ps1` |
| Store listings | Ngôn ngữ | Tiếng Việt | ADR-0021 của bộ quy ước |
| Store listings | Ảnh | 3 ảnh 1920x1080, `logo-hop.png`, `logo-poster.png` trong `assets/store/` | `tools/brand/anh_store.py`: ảnh giao diện từ `Screenshots/vi`, ảnh logo từ `assets/brand/source` |
| Submission options | Restricted capabilities, Notes | mục 3 | manifest |

## 2. Trang cửa hàng (tiếng Việt)

**Mô tả ngắn**: Xem tốc độ mạng, CPU và RAM ngay trên màn hình hoặc thanh tác vụ Windows.

**Mô tả**:

> TsuTramon hiện tốc độ tải lên, tải xuống, mức dùng CPU và RAM trong một cửa sổ nhỏ trên màn hình hoặc ngay trên thanh tác vụ Windows.
>
> - Cửa sổ nổi và cửa sổ trên thanh tác vụ, bật riêng từng cái.
> - 13 giao diện sáng và tối đi kèm; đổi được phông chữ, màu sắc và mục hiển thị.
> - Lịch sử lưu lượng theo ngày, xuất ra tệp CSV.
> - Báo khi lưu lượng, CPU hoặc RAM vượt mức bạn đặt; cảnh báo ổ đĩa sắp đầy hoặc có lỗi.
> - Chi tiết kết nối mạng trên máy.
>
> Miễn phí, không quảng cáo, không cần tài khoản. Cấu hình và lịch sử chỉ nằm trên máy bạn. Ứng dụng chỉ kết nối mạng để xem có bản mới hay không, và tắt
> được bằng Chế độ ngoại tuyến hoàn toàn.
>
> Bản Microsoft Store không thêm được plugin và giao diện tự làm. Gỡ ứng dụng thì cấu hình và lịch sử cũng bị xoá.

**Từ khoá**: tốc độ mạng, lưu lượng mạng, CPU, RAM, thanh tác vụ

**Bản quyền**: © 2026 TsuMIND. Dựa trên TrafficMonitor, © 2019 zhongyang219. Mã nguồn mở, giấy phép Anti 996 kèm trong gói.

## 3. Ghi chú cho người chứng nhận (tiếng Anh)

`runFullTrust`:

> TsuTramon is a classic Win32 (C++/MFC) desktop utility packaged as MSIX, so it needs runFullTrust to run. It uses full trust to read network interface
> counters, CPU and memory usage through Win32 APIs and to place its small window on the taskbar. It runs as the current user, never asks for administrator
> rights, and installs no driver or service.

Notes for certification:

> No account or sign-in is needed. After launch, a small floating window shows upload and download speed, and an owl icon appears in the notification area.
> Right-click the floating window or the icon to open the menu; the last item exits the app. The interface is in Vietnamese only. Start with Windows is off by
> default and uses a StartupTask. The app checks a signed version file on GitHub to tell the user about new versions; the Store build never downloads or
> replaces program files itself.

## 4. Mỗi bản mới

1. Gộp PR nâng phiên bản, lấy tệp `.msix` từ artifact của lần chạy trên `main`.
2. Tạo submission mới, thay gói, đối chiếu bảng mục 1, chủ dự án xác nhận rồi mới gửi.
3. Ghi ngày gửi và kết quả vào mục 5; bị từ chối thì chép nguyên văn lý do.

## 5. Nhật ký

- 24/12/2026: mở tài khoản, giữ tên, tạo submission 1; lưu nháp giá, thuộc tính, ghi chú cho người duyệt. Xếp hạng độ tuổi xong (chủ dự án tự đồng ý
  điều khoản IARC): IARC 3+, PEGI 3+, ESRB Everyone, USK Everyone, ClassInd và PCBP mọi lứa tuổi.
- 24/12/2026: **nộp submission 1**, chủ dự án uỷ quyền nộp trong phiên. Gói `tsutramon_26.12.2402_windows-x64.msix` dựng từ commit `5cd48f5`, SHA-256
  `7fcbf9020360789a4ce786ccc7488c2adcc29e8d41fa22452f5cd8814fc8cc40`. Sáu phần đều Complete, trạng thái "In certification".
