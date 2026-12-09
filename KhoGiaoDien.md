**Tiếng Việt | [English](./SkinGallery_en-us.md)** · [Trang chủ](./README.md) · [Hỏi đáp](./Help.md) · [Tự làm skin](./HuongDanTaoSkin.md)

# Kho giao diện (skin) - TsuTramon

Trang này được mở từ liên kết **Tải thêm mẫu mạng** trong hộp thoại **Kho Giao diện (Skin)**.

## Skin có sẵn trong bản phát hành

Mọi bản phát hành của TsuTramon kèm sẵn các skin dưới đây trong thư mục `skins` cạnh `TsuTramon.exe`. Ảnh dưới đây là ảnh nền chế độ hiện thêm thông số (`background_l`); chữ và số do chương trình vẽ lên khi chạy.

| Tên thư mục | Ảnh nền | Ghi chú |
|---|---|---|
| `01_CuTsuMIND_Sang` | ![](./Screenshots/skins/01_CuTsuMIND_Sang.png) | **Skin mặc định** - chú cú TsuMIND, nền sáng |
| `02_LogoTsuTramon_Toi` | ![](./Screenshots/skins/02_LogoTsuTramon_Toi.png) | Logo TsuTramon, nền đen |
| `03_VongMang_Toi` | ![](./Screenshots/skins/03_VongMang_Toi.png) | Biểu tượng TsuMIND, nền tối |
| `04_DoThi_Sang` | ![](./Screenshots/skins/04_DoThi_Sang.png) | Đồ thị mạng, nền sáng; hiện thêm GPU và ổ cứng (`skin.xml`) |
| `05_DoThi_Toi` | ![](./Screenshots/skins/05_DoThi_Toi.png) | Đồ thị mạng, nền tối; hiện thêm GPU và ổ cứng (`skin.xml`) |
| `06_GonNgang_Sang` | ![](./Screenshots/skins/06_GonNgang_Sang.png) | Dạng biểu tượng, gọn |
| `07_GonDoc_Sang` | ![](./Screenshots/skins/07_GonDoc_Sang.png) | Dạng dọc |
| `08_OMau_Toi` | ![](./Screenshots/skins/08_OMau_Toi.png) | Ô màu CPU/RAM |
| `09_HoDem_Toi` | ![](./Screenshots/skins/09_HoDem_Toi.png) | Nền tối |
| `10_HoaDao_Sang` | ![](./Screenshots/skins/10_HoaDao_Sang.png) | |
| `11_VuTru_Toi` | ![](./Screenshots/skins/11_VuTru_Toi.png) | Nền tối |
| `12_MeoDen_Toi` | ![](./Screenshots/skins/12_MeoDen_Toi.png) | Nền tối |
| `13_DongCo_Sang` | ![](./Screenshots/skins/13_DongCo_Sang.png) | |

Tên thư mục theo mẫu `<số thứ tự>_<tên mô tả>_<Sang|Toi>` (số thứ tự giữ đúng thứ tự trong danh sách, `Sang`/`Toi` là nền sáng/tối). Các skin `01` đến `05` do TsuMIND thiết kế (nguồn ảnh và script sinh ở `tools/skin_assets/`: `make_skins.py`, `make_skins_dothi.py`). Các skin `06` đến `13` kế thừa từ dự án gốc TrafficMonitor (xem [NOTICE.md](./NOTICE.md)). Từ V1.90-vn, bốn skin có hình nhân vật hoạt hình của bên thứ ba (`0_MacDinh`, `MacDinh2`, `GiaoDien01`, `GiaoDien02`) không còn kèm theo.

Từ bản 26.12 (SK1), các skin đi kèm đổi sang tên trên (trước đó là `0_tsumind_Cu`, `tsumind_*`, `GiaoDien03`...`GiaoDien11`). TsuTramon tự chuyển skin đang chọn sang tên mới và giữ nguyên tuỳ chỉnh màu; thư mục tên cũ còn sót do giải nén đè bản cũ được tự dọn khi khởi động (chỉ khi thư mục tên mới đã có và thư mục cũ không chứa tệp nào bạn tự thêm; skin bạn tự cài không bị đụng tới).

## Cài thêm skin

1. Mỗi skin là **một thư mục** gồm `skin.xml` hoặc `skin.ini` và ảnh nền `background.bmp`/`background.png` (cửa sổ thường) và `background_l.bmp`/`background_l.png` (khi hiện thêm thông số).
2. Chép cả thư mục skin vào thư mục `skins` cạnh `TsuTramon.exe`.
3. Mở menu chuột phải → **Chức năng khác** → **Đổi giao diện...**, chọn skin vừa chép rồi bấm **OK**.

> ⚠️ Skin chỉ chứa ảnh và tệp cấu hình văn bản, không chứa mã chạy được. Dù vậy, chỉ tải skin từ nguồn bạn tin cậy và không chạy tệp `.exe`/`.bat` đi kèm gói skin.

## Tự làm skin

Xem [Hướng dẫn tạo skin](./HuongDanTaoSkin.md): bố cục, toạ độ từng mục, màu chữ, ảnh nền PNG trong suốt và cách thử nghiệm.

## Đóng góp skin

Bạn có skin muốn chia sẻ? Mở [Issue](https://github.com/tsumind-org/tsutramon/issues) hoặc Pull Request thêm thư mục skin vào `tsutramon/skins` kèm:

* ảnh nền do bạn tự thiết kế hoặc có quyền phân phối lại (không dùng logo, nhân vật, hình ảnh có bản quyền của bên thứ ba);
* tên tác giả trong `skin_author` của tệp cấu hình;
* đồng ý phát hành theo giấy phép của dự án ([LICENSE](./LICENSE)).
