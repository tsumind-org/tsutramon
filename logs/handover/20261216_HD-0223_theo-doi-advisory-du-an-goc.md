# PHIẾU TRAO ĐỔI LIÊN DỰ ÁN - Áp workflow theo dõi bảo mật TrafficMonitor (SECURITY_BASELINE mục 5, v13.100.0)

- **Mã phiếu**: HD-0223
- **Từ**: tsumind-org/tsumind-standards (phiếu cha KN-0064 của tsufiles) - **Đến**: tsumind-org/tsutramon
- **Thời điểm**: 16/12/2026
- **Trạng thái**: ĐÓNG
- **Ưu tiên / hạn**: trung bình - gốc chưa công bố advisory nào; khung theo dõi vẫn bắt buộc

## 1. Bối cảnh

Bộ quy ước `v13.100.0` (`SECURITY_BASELINE.md` v3.30.0 mục 5): repo fork/hard fork `MUST` có workflow theo lịch đọc advisory + bản phát hành
của dự án gốc và mở issue khi có mục mới. TsuTramon là bản phái sinh của `zhongyang219/TrafficMonitor` (NOTICE.md).

Đo 16/12/2026: gốc có 0 advisory đã công bố; bản mới nhất `V1.86`. Vì gốc ít dùng advisory, phần theo dõi bản phát hành (đọc CHANGELOG +
commit fix/security) là phần chính.

## 2. Việc / đề xuất cụ thể

- [ ] Chép mẫu `.standards/templates/advisory-goc/` (sau khi đồng bộ >= `13.100.0`): workflow, `tools/kiem-advisory-goc.py`,
      `docs/upstream-advisories.json` với `"goc": "zhongyang219/TrafficMonitor"`, `advisories: []`, `ban_goc_da_ra` = bản gốc đã rà.
- [ ] Rà CHANGELOG/commit của gốc từ bản nền của TsuTramon tới `V1.86` tìm bản vá có tính bảo mật chạm mã còn giữ.
- [ ] Gộp xong chạy `workflow_dispatch`, thêm vào danh sách giám sát bot theo lịch (`SECURITY_BASELINE.md` mục 12.10).
- [ ] Phụ thuộc vendored (LibreHardwareMonitor, tinyxml2) không có Dependabot: cân nhắc thêm mục theo dõi tương tự hoặc ghi lý do trong STATE.

## 3. Bằng chứng

- `GET /repos/zhongyang219/TrafficMonitor/security-advisories?state=published` = 0 mục; `releases/latest` = `V1.86`.
- Mẫu gốc: tsufiles PR #352; phiếu cha `tsumind-standards/logs/handover/20261216_KN-0064_*.md`.

## 4. Bài học rút ra

- Gốc không dùng advisory vẫn vá lỗi bảo mật trong bản phát hành thường - theo dõi cả bản phát hành.

## 5. Phương án và lý do (bắt buộc với phiếu XD)

Không áp dụng.

## 6. Tiêu chí xong

- Workflow chạy xanh trên `main`; `ban_goc_da_ra` phản ánh bản gốc đã rà.

## 7. Kết quả (phiên nhận điền)

- **24/12/2026 (tsutramon)**: `advisory-goc.yml` chạy hai lần mỗi tuần; đã rà dự án gốc tới V1.86, chưa có advisory nào. Commit ba9d5ac0 của gốc không áp dụng (kênh cập nhật ở đây dùng bản kê có chữ ký). PR #175.
- **Đã làm**:
- **Ngày**:
- **Ghi chú cho phiên gửi**:
