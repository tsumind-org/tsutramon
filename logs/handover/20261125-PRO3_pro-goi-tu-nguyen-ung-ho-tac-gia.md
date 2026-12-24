# PHIẾU YÊU CẦU PRO3 - Pro là gói TỰ NGUYỆN ủng hộ tác giả; sản phẩm miễn phí, mã nguồn mở

- **Mã phiếu**: 20261125-PRO3 (bản sao cho repo) - **Từ**: điều phối `projects-d6`, 25/11/2026, theo quyết định chủ dự án - **Trạng thái**: ĐÓNG
- **Phiếu gốc (ĐỌC mục 0 TRƯỚC)**: `~/projects/logs/handover/20261125-PRO3_pro-goi-tu-nguyen-ung-ho-tac-gia-toan-he.md`
- **Chuẩn**: tsudev-standards v6.1.0, `docs/PRODUCT_POLICY.md` mục **3.7** (nguyên văn câu định vị + ô xác nhận vi/en ở 3.7.3).

## Việc của repo này

(a) Rà lối vào Pro, gỡ chỗ sai mục 0.3 phiếu gốc; (b) màn mua đúng 3.7.3 (Flutter: `ProPurchaseSheet` của tsudev_ui khi có; desktop/web: mở `tsudev.com/pro?app=<client_id>`); (c) bảo đảm phần miễn phí mãi; (d) Q2 khi gói UI dùng chung có chủ đề Pro; (e) website sản phẩm không tự nhận tiền, không logo BCT, không chữ "phi lợi nhuận/non-profit"; (f) README: "Miễn phí, mã nguồn mở; TsuDEV Pro là tuỳ chọn để ủng hộ tác giả".

## Ràng buộc (tóm tắt phiếu gốc mục 0)

- Quyền lợi Pro chỉ Q1 huy hiệu · Q2 giao diện Pro · Q3 đồng bộ/sao lưu đám mây; tính năng cốt lõi, Sáng/Tối, tiếp cận,
  xuất tệp, bảo mật MIỄN PHÍ mãi; giao diện Pro chỉ thêm lựa chọn.
- Lối vào Pro chỉ ở Tài khoản/Cài đặt, Giới thiệu, tsudev.com/pro, hộp thoại 7.3/7.6; không đếm ngược, giảm giá giả,
  confirmshaming, chọn sẵn.
- Màn mua: câu định vị → quyền lợi đang chạy thật → điều khoản 7.5 + /chinh-sach-thanh-toan → ô xác nhận không chọn sẵn.
- Pháp lý: Pro là "gói dịch vụ"; cấm "phi lợi nhuận / non-profit / từ thiện" công khai; chỉ tsudev.com nhận tiền; không
  logo Bộ Công Thương trên tên miền chưa được duyệt.
- Làm trong PR kế tiếp của repo; commit/PR không ghi đồng tác giả AI; xong ghi một dòng dưới đây + cập nhật hàng của repo
  ở mục 3 phiếu gốc; `akb` theo chuẩn.

## Kết quả xử lý

- 25/11/2026 - projects-d6: mở phiếu.
- 25/11/2026 - tsudev-trafficmonitor-62: nhận phiếu; xếp hàng đợi phiên kế tiếp (phiếu bàn giao 20261125-05 mục 2.3). Màn TsuDEV Pro (`SignInDlg` chế độ Pro, #103) đã mở `tsudev.com/pro?app=tsutramon` + ủng hộ không cần tài khoản; còn sửa câu chữ theo 3.7.
- 01/12/2026 - tsutramon-4b: XONG (a)(b)(c)(e)(f). (a) lối vào Pro chỉ ở Cài đặt › Tài khoản, Giới thiệu (Ủng hộ), hộp thoại 7.6 - không chỗ sai. (b) màn Pro `SignInDlg` đúng 3.7.3 (câu định vị v1.4.1 nguyên văn, quyền lợi Q1 + Q2 trên web - TsuTramon chưa có chủ đề Pro, điều khoản 7.5, liên kết `/chinh-sach-thanh-toan` + `/terms`, ô xác nhận không chọn sẵn, nút mua vô hiệu tới khi đánh dấu) rồi mở `tsudev.com/pro?app=tsutramon`; hộp thoại 7.6 bỏ chữ đồng bộ (Q3). (c) không tính năng nào bị khoá. (d) Q2: chưa có thành phần C++/MFC dùng chung - chờ. (e) `/ung-ho/` bỏ QR VietQR + số tài khoản (vi phạm 3.7.5), chỉ liên kết `tsumind.com/ung-ho?app=` / `pro?app=`; không logo BCT; không chữ "phi lợi nhuận". (f) README vi/en. PR xem `logs/STATE.md`.
- **24/12/2026 (tsutramon)**: THAY bằng ADR-0003: không còn TsuMIND Pro (PR #149).
