# ADR-0004: Cổng phiên bản dùng bản kê đã ký của chính repo

- **Trạng thái**: ĐANG DÙNG - phiên điều phối bộ quy ước chấp nhận điểm lệch ở mục 2, chỉ cho repo này (XD-0090, 23/12/2026)
- **Ngày**: 23/12/2026
- **Liên quan**: `.standards/docs/APP_INTEGRITY.md` 2.1, 2.2, 2.6; phiếu HD9R, HD-0083; phiếu HD-0071

## 1. Quyết định

1. Ứng dụng khoá khi có bản mới (modal nguyên văn mục 2.2) và gắn huy hiệu vàng/đỏ (mục 2.6), dựa trên `version_signed.xml` ký ECDSA
   P-256, tức bản kê mà mọi bản đã cài đang dùng.
2. Bản kê thêm trường `<recent>` (tối đa 10 bản, mới nhất trước). `release.yml` sinh từ danh sách Release; `UpdateGate.h` kiểm và đếm.
3. Khi khoá: ẩn cửa sổ nổi và cửa sổ thanh tác vụ, đóng hộp thoại đang mở, khay chỉ còn "Cập nhật ngay" và "Thoát". Việc đếm và lưu lưu
   lượng tiếp tục, vì đó là dữ liệu của người dùng.
4. Kiểm khi mở và mỗi 6 giờ. Lần kiểm định kỳ chỉ gửi một thông báo, không tự bật modal. Người dùng tắt "Tự động kiểm tra bản cập nhật
   mới" hoặc bật chế độ ngoại tuyến thì không kiểm, nên không khoá.
   Sửa 25/12/2026 (Phase CN2): đã gỡ cả hai công tắc đó, app luôn kiểm; không có mạng thì bỏ qua và không khoá.

5. Bản cài qua Scoop, winget hoặc Microsoft Store (ADR-0006) không bị khoá, chỉ mang huy hiệu và hiện lệnh cập nhật. Bản kê này chỉ biết bản trên GitHub, còn kho gói lên bản
   sau vài giờ; khoá lúc đó thì người dùng không có gì để cài.

## 2. Điểm lệch chuẩn

- Chuẩn yêu cầu đọc bản kê chung `versions.json` ở tsumind.com. Chưa làm vì lúc quyết định (23/12/2026) `tsutramon` chưa có mục nào trong bản kê đó, và
  chữ ký của nó là Ed25519, thứ CNG của Windows không kiểm được nếu không thêm thư viện mật mã.
- Điều kiện của XD-0090, ứng dụng đều đã có: kiểm chữ ký trước khi đọc nội dung (`UpdateSecurity.h`), kiểm SHA-256 của gói, từ chối bản không
  mới hơn bản đang chạy (`UpdateInstall.h`). Bản kê chung vẫn được nâng `latest` sau mỗi lần phát hành (HD-0083).
- Không đệm bản kê khi mất mạng: `version_signed.xml` không có hạn dùng nên không biết bản đệm còn đáng tin hay không. Mất mạng thì không khoá.

## 3. Hệ quả

- Bản 26.12.0101 trở về trước không có cổng này; chúng vẫn báo bản mới bằng hộp thoại cũ.
- Khi chuyển sang bản kê chung, chỉ thay nguồn dữ liệu; `UpdateGate.h`, modal và huy hiệu giữ nguyên.
