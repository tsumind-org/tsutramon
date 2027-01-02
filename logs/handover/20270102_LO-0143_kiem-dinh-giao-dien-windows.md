# PHIẾU LỖI KIỂM ĐỊNH - tsutramon 26.12.2403: bộ cài dùng ảnh mặc định của Inno Setup và bắt đồng ý một giấy phép tiếng Anh

- **Mã phiếu**: LO-0143
- **Từ**: tsumind-org/tsumind-kiem-dinh - **Đến**: tsumind-org/tsutramon
- **Thời điểm**: 13:12 02/01/2027
- **Trạng thái**: ĐANG LÀM
- **Mức**: vừa
- **Tiêu chí**: I1, I2, I3
- **AKB**: không

## 1. Người dùng gặp gì

1. Ảnh ở màn đầu và màn cuối là hộp kèm đĩa CD mặc định của Inno Setup, không phải logo TsuTramon.
2. Màn đầu tiên là nguyên văn giấy phép Anti 996 tiếng Anh, dòng đầu còn khuôn chưa điền `<2019> <copyright zhongyang219>`, và người dùng
   phải chọn "Tôi đồng ý" mới đi tiếp.
3. 5 màn cho một công cụ nhỏ.
4. Mở lần đầu chỉ có một thanh tốc độ mạng nhỏ nằm giữa màn hình, không có gợi ý bấm chuột phải để cài đặt hay kéo về thanh tác vụ.

## 2. Tái hiện

- Tệp thử: `tsutramon_26.12.2403_windows-x64-setup.exe` - SHA-256 `615CAFFD1B8AC30883D23DC3CB89D58C6976523836E9EA66614E545340B67C1E` (khớp `SHA256SUMS.txt`)
- Máy: Windows Server 2025 sạch trên GitHub Actions, 1920x1080, tỉ lệ 100%, tiếng Anh
- Các bước: mở tệp, bấm nút mặc định ở từng màn, chụp màn đầu sau khi phần mềm mở 20 giây

## 3. Bằng chứng

- Ảnh từng bước và `bao-cao.json`: repo `tsumind-org/tsumind-kiem-dinh`, workflow "Giao diện Windows", lượt 53256987566, artifact `giao-dien-tsutramon`.

## 4. Gợi ý hướng sửa

Chủ dự án yêu cầu ngày 02/01/2027: bộ cài và phần mềm sau khi cài phải gọn, sạch, tối giản, ưu tiên bố cục kiểu phần mềm diệt virus
Kaspersky, không mang dáng mẫu do AI sinh. Chỉ học nguyên tắc bố cục, không chép logo, màu nhận diện, hình hay câu chữ của hãng khác.

- `WizardImageFile` và `WizardSmallImageFile` lấy từ bộ logo TsuTramon (đủ cỡ 100-250%).
- Giữ nguyên văn giấy phép như điều 1 yêu cầu, nhưng cài kèm tệp và để ở "Giới thiệu" thay vì `LicenseFile`. Nếu repo đọc giấy phép là bắt
  buộc hiện lúc cài thì giữ, thêm một câu tiếng Việt giải thích. Việc này cần repo tự xem lại điều khoản trước khi bỏ.
- `DisableReadyPage=yes`; ô tạo biểu tượng dồn vào màn cuối.
- Lần chạy đầu: đặt thanh ở góc dưới phải và hiện một gợi ý ngắn, chỉ một lần.

Gợi ý, không bắt buộc. Chuẩn nút và nền hiện hành (`DESIGN_SYSTEM.md` 5.1) chưa đổi; kiểm định đã gửi đề xuất cho `tsumind-standards`,
nên phần đổi kiểu dáng chờ chuẩn mới, phần lỗi chức năng và câu chữ làm được ngay.

## 5. Tiêu chí xong

- [ ] Không còn ảnh mặc định của Inno Setup.
- [ ] Tối đa 3 lần bấm tới khi chạy được.
- [ ] Lần chạy đầu người dùng biết mở cài đặt ở đâu.
- [ ] Kiểm định chụp lại trên bản đã phát hành và xác nhận.

## 6. Bài học rút ra

- Thử bộ cài từ tệp người dùng tải về, tới khi thấy cửa sổ phần mềm, không dừng ở "cài xong".

## 7. Kết quả (phiên nhận điền)

- **Đã làm**: dell gộp PR #219 (thanh tốc độ nằm góc dưới phải) và #220 (bộ cài ít màn), theo phiếu kênh #95 của dell. Chưa nhìn trên Windows thật.
- **Ngày**: 02/01/2027
- **Kiểm định đo lại**: chưa, chờ chụp lại trên bản phát hành kế.
