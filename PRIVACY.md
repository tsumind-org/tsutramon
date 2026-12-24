# Quyền riêng tư và chế độ ngoại tuyến - TsuTramon

TsuTramon chạy đủ mọi tính năng **mà không cần tài khoản và không cần mạng**. Trang này liệt kê đầy đủ mọi kết nối
mạng mà ứng dụng có thể mở, khi nào mở và gửi đi những gì - để bạn tự kiểm chứng. Chính sách quyền riêng tư chung của
hệ sinh thái TsuMIND: [tsumind.com/privacy](https://tsumind.com/privacy).

## Tóm tắt

* Ứng dụng **không có tài khoản** và **không gửi dữ liệu nào của bạn** lên mạng. Cấu hình và lịch sử lưu lượng chỉ nằm
  trên máy (`%AppData%\TsuMIND\TsuTramon`, tới bản 26.12.2403 là `%AppData%\tsutramon`, hoặc thư mục chương trình; bản Microsoft Store cài mới dùng thư mục riêng của gói trong
  `%LocalAppData%\Packages`, Windows xoá khi bạn gỡ ứng dụng). Không đo đếm (telemetry), không quảng cáo, không mã định
  danh. Nút **Xuất CSV...** (Thống kê lưu lượng) chỉ ghi tệp vào nơi bạn chọn trên máy.
* TsuTramon đọc địa chỉ IP và địa chỉ MAC của máy chỉ để hiện trong hộp Chi tiết kết nối mạng, không lưu và không gửi đi.
  Tên card mạng bạn chọn hoặc ẩn nằm trong cấu hình; nhật ký gỡ lỗi (mặc định tắt) ghi tên các card.
* **Chế độ ngoại tuyến hoàn toàn** (Cài đặt Chung): ứng dụng **không tự kết nối ra ngoài** - không kiểm tra bản cập
  nhật. Plugin bên thứ ba tự quản lý kết nối của chúng.

## Mọi kết nối của ứng dụng

| Kết nối | Khi nào | Gửi đi | Nhận về |
| --- | --- | --- | --- |
| GitHub: thông tin phiên bản có chữ ký (`version_signed.xml` + `.sig`) | Khi khởi động (tuỳ chọn "Tự động kiểm tra bản cập nhật mới") hoặc bấm "Kiểm tra phiên bản mới" | Không có dữ liệu của bạn (yêu cầu GET thông thường) | Số phiên bản, liên kết tải, SHA-256 - chỉ tin khi chữ ký hợp lệ |
| GitHub: gói cập nhật `.zip` | Chỉ khi bạn đồng ý cập nhật; bản Microsoft Store không tải gói này | Không | Gói zip, chỉ dùng khi SHA-256 khớp |
| Trang web (Trợ giúp, Nhật ký thay đổi, Kho giao diện...) | Chỉ khi bạn bấm liên kết **và đồng ý** ở hộp thoại hiện địa chỉ | Mở trình duyệt mặc định của bạn | - |

**Chế độ ngoại tuyến hoàn toàn chặn mọi dòng trên** (trừ việc bạn tự bấm liên kết mở trình duyệt).

## Dữ liệu của bản cũ

Bản 26.12.0101 trở về trước có đăng nhập tài khoản tuỳ chọn. Bản mới tự xoá khi khởi động (không gọi mạng): phiên đăng
nhập trong Windows Credential Manager, hai tệp trạng thái Pro trong thư mục cấu hình và mục tài khoản trong
`config.ini`.

## Kiểm chứng

Mọi kết nối của ứng dụng được khai trong mã nguồn và kiểm tự động ở mỗi lần thay đổi.<!-- web:bo --> Mã nguồn mở tại
[tsumind-org/tsutramon](https://github.com/tsumind-org/tsutramon): đường mạng khai ở
[`network-egress.json`](./network-egress.json); quyết định ở
[ADR-0003](./docs/adr/0003-du-lieu-o-thiet-bi-go-tai-khoan-pro.md).<!-- /web:bo --> Cách kiểm bản tải về là bản thật:
[Bảo mật](./SECURITY.md).
