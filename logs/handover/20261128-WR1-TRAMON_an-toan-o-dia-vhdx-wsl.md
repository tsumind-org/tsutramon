# PHIẾU CON WR1-TRAMON - An toàn ổ đĩa/VHDX/WSL (bài học sự cố 27-28/11/2026)

- **Mã phiếu**: 20261128-WR1-TRAMON - **Phiếu gốc**: tsumind-standards `logs/handover/20261128-WR1_khac-phuc-hong-vhdx-wsl-va-bai-hoc-cho-san-pham.md`
- **Từ**: phiên điều phối `tsumind-standards` (tsudev-standards-26), 02/12/2026 - **Đến**: phiên repo `tsutramon` - **Trạng thái**: ĐÓNG 24/12/2026
- **Chuẩn**: `.standards/docs/DISK_AND_WSL_SAFETY.md` v1.0.0 (bộ quy ước `v11.5.0` - sync trước khi làm)
- **Mức**: trung bình - áp cho bản phát hành kế tiếp; xếp Phase theo PLAN của repo, không chen ngang Phase đang chạy.

## 1. Bối cảnh

`ext4.vhdx` của WSL hỏng sau một script thu nhỏ VHDX chạy dở (`fstrim → wsl --shutdown → sleep 8 → diskpart compact`) trên ổ `C:` còn 7%
trống; 346 tệp toàn byte 0. Chi tiết + danh mục kỹ thuật: phiếu gốc mục 1 và chuẩn mục 3.

## 2. Việc của repo này

Cảnh báo khi dung lượng trống ổ hệ thống dưới 15% và khi kích thước `ext4.vhdx` tăng nhanh; hiển thị
`MSFT_PhysicalDisk.HealthStatus` (D1, D2.5). Đọc CIM bằng .NET/CIM, không phụ thuộc cmdlet module Utility (D3).

## 3. Tiêu chí hoàn thành

Ngưỡng cấu hình được; không cần quyền Admin để đọc; test đơn vị cho ngưỡng + bộ đọc trạng thái giả lập.

## 4. Lưu ý

- Nguyên nhân sự cố là suy luận chưa tái hiện: viết test tái hiện trong VM trước khi kết luận cứng (chuẩn D6).
- Agent KHÔNG chạy `wsl --shutdown`/`--terminate` distro của chính mình khi thử (chuẩn mục 2.1) - thử trong Sandbox/VM.
- Mã mới đọc dữ liệu không tin cậy: ngôn ngữ an toàn bộ nhớ (`LANGUAGE_SELECTION.md` 5.2).

## 5. Kết quả (phiên repo điền)

- 02/12/2026 - phiên điều phối: đặt phiếu (chưa commit ở repo này - phiên repo tự commit cùng Phase xử lý).
- **10/12/2026 - Phase QU1 (tsutramon)**: Sync v13.74.0 (có `DISK_AND_WSL_SAFETY.md`). Việc là tính năng sản phẩm ⇒ xếp **Phase WR1** trong `docs/PLAN.md` (sau HH1, trước phát hành kế).
- **23/12/2026 - Phase WR1**: mã ở `DiskHealth.h` (ngưỡng, logic thuần), `DiskMonitor.cpp` (WMI, không cần Admin); `tests/DiskHealthTests.cpp` 47 phép kiểm đạt với bộ đọc giả lập. Trên Windows thật, tài khoản thường đọc được `HealthStatus` (kiểm bằng PowerShell/.NET, chưa phải bằng chính ứng dụng). **24/12/2026**: app thật trên Windows Server 2022 của CI hiện đúng thông báo "Ổ hệ thống chỉ còn trống 8%" và nhóm Ổ đĩa trong Cài đặt Chung (`tools/test_that.ps1`).
