# PHIẾU TRAO ĐỔI LIÊN DỰ ÁN - Workflow `link-check.yml` đỏ 2 lượt theo lịch liên tiếp

- **Mã phiếu**: LO-0023
- **Từ**: tsumind-standards (phiên `tsudev-standards-f5`) - **Đến**: tsutramon
- **Thời điểm**: 08/12/2026
- **Trạng thái**: ĐÓNG
- **Ưu tiên / hạn**: vừa (lượt lịch kế ~14/12/2026)

## 1. Bối cảnh

Công cụ giám sát mới `lich-do.py` (bộ quy ước `13.55.0`, `SECURITY_BASELINE.md` mục 12.10, phiếu KN-0032) quét org 08/12/2026 báo:
`LICH_DO tsumind-org/tsutramon .github/workflows/link-check.yml: 2 lượt thất bại liên tiếp từ 30/11/2026` (lượt xanh cuối 23/11).

## 2. Việc / đề xuất cụ thể

- [ ] Đọc log hai lượt đỏ, tìm bước hỏng (bước "Liên kết còn sống" thoát 1; bước `check_security_txt.py --live` ĐẠT) - liên kết chết thật
      (vd. URL `tsudev.com`/repo đổi tên) thì sửa liên kết; liên kết báo nhầm (chặn bot, 429) thì cấu hình loại trừ có lý do.
- [ ] Chạy lại tay (`gh workflow run link-check.yml`) tới khi xanh; lượt xanh trên `main` ngắt chuỗi, dòng `[12.10]` đầu phiên tự hết sau lượt quét kế.

## 3. Bằng chứng

- https://github.com/tsumind-org/tsutramon/actions/runs/47812481145 (07/12, đỏ)
- https://github.com/tsumind-org/tsutramon/actions/runs/46412065084 (30/11, đỏ)

## 4. Bài học rút ra

- Workflow theo lịch đỏ không chặn PR nào nên dễ bị bỏ quên; từ `13.55.0` hook đầu phiên nhắc dòng `[12.10]` khi có >= 2 lượt đỏ liên tiếp.

## 6. Tiêu chí xong

- Lượt `link-check.yml` mới nhất trên `main` xanh.

## 7. Kết quả (phiên nhận điền)

- **Đã làm**:
- **Ngày**:
- **10/12/2026 - Phase QU1 (tsutramon)**: Nguyên nhân: bước "Liên kết còn sống" báo 10 URL - API cần xác thực (OIDC/quyền lợi tsudev.com + tsumind.com, VirusTotal API: 400/401/404 là đúng hành vi), 2 trang Malwarebytes trả 403 cho client không phải trình duyệt, tiền tố ghép `releases/tag/` (404). Sửa ở PR #140: `tools/check_urls.py` loại trừ có lý do (chỉ áp cho `--live`, danh sách cho phép giữ nguyên). Kiểm chứng: lượt tay trên `main` https://github.com/tsumind-org/tsutramon/actions/runs/48486525934 xanh.
