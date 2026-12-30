# PHIẾU TRAO ĐỔI LIÊN DỰ ÁN - LibreHardwareMonitorLib 0.9.4 nhúng driver WinRing0 có lỗ hổng

- **Mã phiếu**: LO-0086
- **Từ**: tsumind-org/tsumind-standards (máy `dell`) - **Đến**: tsumind-org/tsutramon
- **Thời điểm**: 29/12/2026
- **Trạng thái**: MỞ
- **Ưu tiên / hạn**: thấp (bản đầy đủ không phát hành); **chặn** nếu có ý định phát hành bản đầy đủ
- **AKB**: không

## 1. Bối cảnh

Rà cảnh báo code scanning #8 (BinaryArtifacts). `OpenHardwareMonitorApi/LibreHardwareMonitorLib.dll` là bản gốc: SHA-256 trùng gói NuGet 0.9.4 (net472).
Nhưng bản 0.9.4 nhúng driver nhân WinRing0. Driver này có lỗ hổng leo thang quyền đã công bố (CVE-2020-14979, theo hiểu biết của phiên gửi, chưa tra lại).
Dự án gốc đã thay WinRing0 bằng PawnIO từ bản 0.9.5; bản mới nhất là 0.9.6 (14/02/2026).

Các bản đang phát hành là bản Lite, tài liệu của repo ghi không kèm thư viện này. Phiên gửi chưa mở bộ cài để kiểm.

## 2. Việc / đề xuất cụ thể

- [ ] Chọn một: bỏ hẳn thư viện và mã đo nhiệt độ khỏi repo (đề xuất, vì bản đầy đủ không phát hành), hoặc nâng lên 0.9.6 trở lên và đánh giá driver PawnIO.
- [ ] Trong lúc chờ: ghi vào `docs/THREAT_MODEL.md` rằng không được phát hành bản đầy đủ khi còn 0.9.4.
- [ ] Sửa `SECURITY.md` dòng 146 và dòng 35 của `docs/THREAT_MODEL.md` theo kết quả.
- [ ] Kiểm bộ cài đang phát hành không chứa `LibreHardwareMonitorLib.dll`.

## 3. Bằng chứng

- `strings` trên tệp: `LibreHardwareMonitor.Resources.WinRing0.gz`, `LibreHardwareMonitor.Resources.WinRing0x64.gz`.
- SHA-256 `a0f2728f1734c236a9d02d9e25a88bc4f8cb7bd1faff1770726beb7af06bf8dc` ở repo, NuGet 0.9.4 và TrafficMonitor gốc.
- Ghi chú phát hành v0.9.5 của LibreHardwareMonitor: "Swap WinRing0 to PawnIO".

## 4. Bài học rút ra

Tệp nhị phân trùng mã băm bản gốc chỉ chứng minh nguồn gốc, không chứng minh an toàn: phải xem cả phiên bản và thứ nó nhúng bên trong.

## 5. Kết quả (phiên nhận điền)

- **Đã làm**:
- **Ngày**:
