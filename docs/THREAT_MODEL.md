# THREAT_MODEL - TsuTramon

Cập nhật 24/12/2026 (ADR-0003, ADR-0004). Chi tiết biện pháp: [SECURITY.md](../SECURITY.md), kiến trúc: [ARCHITECTURE.md](ARCHITECTURE.md).

## 1. Tài sản và ranh giới tin cậy

| Tài sản | Ranh giới |
| --- | --- |
| Máy người dùng (ứng dụng chạy quyền người dùng; bản đầy đủ chạy quyền Quản trị) | Tệp skin, plugin, cấu hình, tệp ngôn ngữ là đầu vào không tin cậy |
| Kênh cập nhật | Máy chủ GitHub và đường truyền không được tin: chỉ tin chữ ký ECDSA + SHA-256 |
| Khoá ký phát hành | Chỉ ở secret environment `release` |

## 2. Mối đe doạ và biện pháp

| Mối đe doạ | Biện pháp | Còn lại |
| --- | --- | --- |
| Bản cập nhật giả | Bản kê ký ECDSA P-256, SHA-256, danh sách máy chủ ở mọi bước chuyển hướng; trước khi thay tệp: băm lại khi giữ khoá ghi, kiểm phiên bản và kiến trúc trong gói | Lộ khoá ký |
| Gói hoặc tệp mới bị thay trên đĩa lúc cập nhật | Gói bị khoá ghi từ lúc băm tới khi giải nén xong; `tar.exe` gọi bằng đường dẫn tuyệt đối | Mã độc cùng quyền người dùng sửa được thư mục chương trình bất cứ lúc nào, không riêng lúc cập nhật; người dùng tự chạy app bằng quyền Quản trị thì rủi ro này thành leo thang quyền |
| Liên kết dẫn người dùng tới trang giả (skin, plugin, bản kê) | Danh sách trắng ghim trong mã + hộp thoại xác nhận (ADR-0003); test và fuzz | Plugin tự mở trình duyệt |
| Người dùng ở lại bản cũ có lỗ hổng | Modal khoá khi có bản mới, kiểm khi mở và mỗi 6 giờ (ADR-0004) | Người dùng tắt kiểm cập nhật hoặc bật ngoại tuyến; bản 26.12.0101 trở về trước chưa có modal |
| Liên kết thư mục (junction) đặt sẵn trong thư mục tạm khi cập nhật | Chỉ gỡ liên kết, không xoá vào đích; có test | Khe đua rất nhỏ khi chạy quyền Quản trị trong thư mục người thường ghi được |
| Lỗ hổng trong mã kế thừa từ TrafficMonitor | `advisory-goc.yml` kiểm advisory và bản phát hành của dự án gốc hai lần mỗi tuần | Thư viện chép kèm (tinyxml2, LibreHardwareMonitor) chưa được theo dõi tự động |
| Skin XML độc hại | Giới hạn kích thước, kiểm giá trị, fuzz | Lỗi trong GDI+/tinyxml2 |
| DLL hijacking, plugin lạ | `SetDefaultDllDirectories`, nạp bằng đường dẫn tuyệt đối | Plugin chạy cùng quyền, không kiểm chữ ký |
| Rò dữ liệu người dùng | Không tài khoản, không telemetry; chỉ E1, E2 (`network-egress.json`); chế độ ngoại tuyến hoàn toàn | Plugin bên thứ ba |
| Token cũ sót trên máy sau khi gỡ tài khoản | `LegacyAccountCleanup.h` xoá mỗi lần khởi động | Phiên trên máy chủ tự hết hạn |

## 3. Rủi ro chấp nhận ở mức repo (cảnh báo Code scanning #7-#11, #13)

#7-#11 là điểm chấm cấu trúc của OpenSSF Scorecard, không phải lỗ hổng trong mã:

| Cảnh báo | Lý do không sửa được trong repo |
| --- | --- |
| #7 BranchProtection | `main` đã bắt PR + CI; điểm còn thiếu đòi nhiều người duyệt, dự án một người bảo trì |
| #8 BinaryArtifacts | `LibreHardwareMonitorLib.dll` là thư viện kế thừa của bản đầy đủ (không phát hành), giữ nguyên bản quyền |
| #9 Maintained | Tính theo tuổi repo sau khi chuyển tổ chức |
| #10 CodeReview | Như #7: không có người duyệt thứ hai |
| #11 CIIBestPractices | Giấy phép Anti 996 không phải FLOSS nên không đăng ký được (phiếu 15-01) |
| #13 `js/http-to-file-access` | `ban-quyen-github.mjs` lưu ảnh đại diện từ máy chủ cố định của GitHub: tên tệp là id số nguyên đã kiểm, tối đa 200 kB, chỉ nhận PNG/JPEG theo byte đầu; không chạy lúc build |
