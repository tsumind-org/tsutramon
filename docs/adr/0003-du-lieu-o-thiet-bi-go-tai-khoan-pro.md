# ADR-0003: Gỡ tài khoản, TsuMIND Pro và tra IP công cộng; mọi lối ra ngoài app phải xác nhận

- **Trạng thái**: ĐÃ CHẤP NHẬN (chủ dự án duyệt phương án 10/12/2026)
- **Ngày**: 10/12/2026
- **Thay thế**: ADR-0002
- **Liên quan**: bộ quy ước ADR-0008, ADR-0030; `PRODUCT_POLICY.md` 3.7-3.9; mẫu `UNG_HO_VA_MO_NGOAI_APP.md`;
  phiếu NB1R, HD-0098

## 1. Quyết định

1. Gỡ đăng nhập OIDC, quyền lợi Pro (JWS), nhắc gia hạn, thẻ "Tài khoản", màn đăng nhập. Mọi tính năng miễn phí cho
   mọi người. Bản mới xoá dữ liệu bản cũ để lại trên máy (`LegacyAccountCleanup.h`), không gọi mạng; không thu hồi
   phiên trên máy chủ (token trên máy bị xoá).
2. Gỡ hẳn tra cứu IP công cộng (ipify).
3. Ứng dụng chỉ gọi mạng để kiểm tra bản cập nhật có chữ ký (E1) và tải gói đã kiểm SHA-256 (E2).
4. Mọi lối mở trang web đi qua `CCommon::OpenExternal`: danh sách trắng ghim trong mã (`ExternalLink.h`) rồi hộp thoại
   xác nhận, mặc định "Huỷ". Danh sách: `tsumind.com`, `*.tsumind.com`, `github.com/tsumind-org/*`, và đúng hai repo
   thư viện được ghi công (`LibreHardwareMonitor/LibreHardwareMonitor`, `leethomason/tinyxml2`).
5. Trang tải bản mới là `releases/latest` ghim trong mã, không lấy liên kết từ bản kê. Liên kết người dịch thành chữ
   thường.
6. Nút "Ủng hộ" chỉ ở Cài đặt chung và Giới thiệu; ủng hộ không mở khoá gì.

## 2. Điểm lệch mẫu

- Hộp thoại xác nhận dùng TaskDialog của Windows: không đặt được phông mono hay in đậm tên miền; địa chỉ nằm trong
  thân hộp thoại, sao chép bằng Ctrl+C (chép toàn bộ hộp thoại). Tên miền đã nằm ở tiêu đề.

## 3. Hệ quả

- Người từng đăng nhập mất trạng thái Pro hiển thị trong ứng dụng (không tính năng nào phụ thuộc vào nó).
- Plugin bên thứ ba tự quản lý kết nối của chúng, ngoài phạm vi danh sách trắng.

## 4. Sửa đổi 23/12/2026 (HD-0248, HD-0251)

- Mục 1 điểm 4: bỏ `github.com/tsumind-org/*` khỏi danh sách trắng; chỉ còn `tsumind.com`, `*.tsumind.com` và hai repo thư viện.
- Mục 1 điểm 5: "Tải thủ công" mở `tramon.tsumind.com/download/`, không mở trang Releases.
- Mục 1 điểm 6 hết hiệu lực: gỡ nút "Ủng hộ" và hộp thoại đi kèm (ADR-0047 của bộ quy ước).
- Tài liệu dùng chung một địa chỉ trên website cho mọi ngôn ngữ giao diện.
