# Nhật ký cập nhật - Tsu Tramon

Thay đổi của từng bản phát hành Tsu Tramon do tsudev thực hiện, mới nhất trên cùng. Tóm tắt mỗi bản một dòng: [CHANGELOG.md](../CHANGELOG.md).
Bản 26.11.1201-1202 mang tên **tsudev-trafficmonitor**, các bản trước đó mang tên **TrafficMonitor-VN**; nội dung của chúng bên dưới giữ nguyên như lúc phát hành.

## 26.12.2403 (24/12/2026)

* Sửa lỗi của 26.12.2402: bấm "Cập nhật ngay" báo "Không cài được bản mới" khi dùng giao diện mặc định hoặc giao diện có ảnh nền PNG, vì ứng dụng giữ khoá ảnh đó.
* **Đang dùng 26.12.2402 mà gặp lỗi trên:** cập nhật tay một lần theo cách đã cài. Từ bản này trở đi, cập nhật chỉ cần một chạm.
  * Đã cài bằng bộ cài `.exe`: tải bộ cài mới ở [trang Tải về](https://tramon.tsumind.com/download/) rồi chạy; cấu hình và lịch sử giữ nguyên.
  * Đang dùng gói `.zip`: tải [gói `.zip` mới](https://tramon.tsumind.com/tai/v26.12.2403/tsutramon_26.12.2403_windows-x64.zip), thoát TsuTramon, rồi chép đè mọi thứ trong thư mục `TsuTramon` của gói lên thư mục đang dùng. Đừng dùng bộ cài: nó cài sang thư mục khác và không thấy cấu hình, lịch sử cũ.
* Ngày trong Thống kê lưu lượng và hộp Giới thiệu hiện dạng ngày/tháng/năm.
* Hộp Giới thiệu gọn hơn, không còn dòng bị cắt chữ.

## 26.12.2402 (24/12/2026)

Gồm mọi thay đổi của 26.12.2401 (đã dựng nhưng không công bố).

### Bản Microsoft Store
* TsuTramon có thêm bản cho Microsoft Store: Store lo việc cài và cập nhật, ứng dụng chỉ nhắc khi có bản mới.
* Khởi động cùng Windows trong bản này bật ở Cài đặt Chung hoặc mục Startup apps của Windows.
* Bản Store không thêm được plugin và giao diện tự làm; gỡ ứng dụng thì cấu hình và lịch sử cũng bị xoá. Bộ cài `.exe` không có hai giới hạn này.

### Bộ cài .exe
* Có bộ cài cho Windows 64-bit: chạy tệp `-setup.exe`, mở TsuTramon từ Start Menu, gỡ trong Cài đặt của Windows. Không cần quyền Quản trị viên. Gói `.zip` di động vẫn có.
* Đang dùng bản di động mà chuyển sang bộ cài: thoát TsuTramon, chép `config.ini` và `history_traffic.dat` (nếu nằm cạnh `TsuTramon.exe` cũ) vào `%APPDATA%\tsutramon`; chép giao diện tự thêm trong `skins` và thư mục `plugins` vào `%LOCALAPPDATA%\Programs\TsuMIND\TsuTramon`, rồi mở bản mới.
* Bộ cài và gói `.zip` kèm sẵn tệp chạy của Visual C++, không còn lỗi thiếu `MSVC*.dll` hay `mfc*.dll` trên máy mới.
* Chỉ còn bản 64-bit. Máy Windows 11 trên ARM dùng bản này; Windows 32-bit dừng ở bản 26.12.0101. Plugin 32-bit cần đổi sang bản 64-bit.

### Website
* Đường dẫn trang đổi sang dạng chuẩn (`/download/`, `/docs/`, `/changelog/`, `/security/`, `/privacy/`, `/license/`); mọi đường dẫn cũ tự chuyển tới trang mới.
* Thêm trang [Góp ý](https://tramon.tsumind.com/feedback/): báo lỗi, chia sẻ skin và plugin qua thư. Nút tải chạy trên chính tramon.tsumind.com.

### Cập nhật một chạm
* Có bản mới thì TsuTramon hiện hộp "Cần cập nhật ứng dụng"; cửa sổ nổi và cửa sổ thanh tác vụ tạm ẩn cho tới khi cập nhật. Lưu lượng vẫn được đếm và lưu, nút Xuất dữ liệu ghi lịch sử ra CSV. Biểu tượng khay mang dấu chấm than vàng (chậm một bản) hoặc đỏ (chậm từ hai bản).
* Bấm Cập nhật ngay là TsuTramon tự tải, kiểm SHA-256 theo thông tin phiên bản có chữ ký số, thay tệp chương trình rồi tự mở lại. Không cần giải nén tay; cấu hình, lịch sử, skin riêng và plugin được giữ nguyên. Nếu bạn sửa trực tiếp một skin đi kèm, hãy chép ra tên khác trước: bản mới thay các skin đi kèm.
* Có lỗi giữa chừng thì bản đang dùng được trả lại như cũ. Thư mục chương trình không ghi được thì gói vẫn được tải về thư mục Tải về như trước.
* Bản cài bằng Scoop hoặc winget: không bị khoá; TsuTramon gắn huy hiệu ở khay và hiện lệnh cập nhật.

### Dữ liệu chỉ ở trên máy bạn
* Gỡ đăng nhập tài khoản và TsuMIND Pro. Mọi tính năng miễn phí; dữ liệu đăng nhập do bản cũ lưu trên máy được tự xoá.
* Gỡ tra cứu địa chỉ IP công cộng trong hộp thoại Chi tiết kết nối mạng.
* Mọi liên kết mở trang web đều hiện địa chỉ và hỏi xác nhận trước.
* Ô Chế độ ngoại tuyến hoàn toàn chuyển sang Cài đặt Chung.
* Ứng dụng không còn lời mời đóng góp tiền. Trợ giúp, Nhật ký thay đổi, Liên hệ và Tải về đều mở trên tramon.tsumind.com.

### Chỉ còn tiếng Việt
* Giao diện luôn là tiếng Việt; ô chọn Ngôn ngữ trong Cài đặt Chung đã bỏ. Nếu trước đây bạn chọn ngôn ngữ khác, ứng dụng tự chuyển về tiếng Việt.

### Cảnh báo ổ đĩa
* Thông báo ở khay khi ổ hệ thống còn trống dưới 15% (đổi được ở Cài đặt Chung), khi Windows báo ổ đĩa có lỗi, hoặc khi đĩa ảo của WSL tăng từ 10 GB trong 24 giờ (đổi bằng `vhdx_growth_gb` trong `config.ini`).
* Cài đặt Chung hiện phần trăm còn trống và tình trạng ổ đĩa. TsuTramon chỉ đọc, không cần quyền quản trị và không đụng vào tệp nào trên ổ.

### Logo mới và skin gọn gàng
* Logo TsuTramon mới: chú cú viền trắng, nền trong suốt (icon chương trình đặt trên ô xanh lam) - dùng cho icon chương trình, icon khay hệ thống, ảnh hộp Giới thiệu, skin Logo, skin Đồ thị và website (favicon, icon cài lên màn hình chính, ảnh chia sẻ). Icon khay vẫn đạt độ tương phản tối thiểu 3:1 trên thanh tác vụ sáng và tối.
* Thư mục skin đi kèm đổi sang tên thống nhất `<số thứ tự>_<tên mô tả>_<Sang|Toi>` (ví dụ `01_CuTsuMIND_Sang`, `05_DoThi_Toi`, `09_HoDem_Toi`), sắp đúng thứ tự trong danh sách. Skin đang dùng tự chuyển sang tên mới và giữ nguyên tuỳ chỉnh màu; thư mục skin tên cũ còn sót do giải nén đè bản cũ được tự dọn khi khởi động (chỉ khi thư mục không chứa tệp bạn tự thêm).

## 26.12.0101 (01/12/2026)

### Tên mới: TsuTramon thuộc TsuMIND
* Tên viết liền **TsuTramon**, thuộc hệ sinh thái **TsuMIND** (trước là TsuDEV): logo, icon chương trình, icon khay hệ thống, ảnh hộp Giới thiệu và skin Logo dùng huy hiệu TsuMIND. Icon khay vẫn đạt độ tương phản tối thiểu 3:1 trên thanh tác vụ sáng và tối.
* Website mới [tramon.tsumind.com](https://tramon.tsumind.com) (địa chỉ tramon.tsudev.com tự chuyển sang, giữ nguyên đường dẫn). Trang chủ, Điều khoản và Quyền riêng tư của hệ sinh thái ở tsumind.com.
* Các skin `tsudev_*` đổi tên thành `tsumind_*`; nếu bạn đang dùng skin tên cũ, TsuTramon tự chuyển sang skin tên mới và giữ nguyên tuỳ chỉnh. Skin **tsumind_VongMang** có ảnh đại diện mới mang dấu cú TsuMIND.
* Tên tệp chạy, thư mục dữ liệu `%AppData%\tsutramon` và tự khởi động không đổi; bản đã cài vẫn tự cập nhật bình thường.

### Xuất lịch sử lưu lượng ra CSV
* Hộp thoại **Thống kê lưu lượng sử dụng** có nút **Xuất CSV...**: lưu toàn bộ lịch sử lưu lượng theo ngày ra tệp CSV (ngày, tải lên, tải xuống, tổng, đơn vị KB) để mở bằng Excel, LibreOffice hoặc Google Trang tính. Miễn phí, chạy hoàn toàn trên máy: tệp chỉ được ghi vào nơi bạn chọn, không gửi đi đâu.

### TsuMIND Pro và Ủng hộ
* Màn **TsuMIND Pro** nói rõ: TsuTramon miễn phí, mã nguồn mở; TsuMIND Pro là gói tự nguyện để ủng hộ tác giả. Màn liệt kê đúng quyền lợi đang có, điều khoản gia hạn và liên kết Chính sách thanh toán, Điều khoản; nút mua chỉ bấm được sau khi bạn đánh dấu ô đồng ý (không chọn sẵn).
* Hộp thoại nhắc gia hạn và báo hết kỳ TsuMIND Pro viết lại theo nội dung mới.
* Nút **Ủng hộ** mở trang ủng hộ chung của TsuMIND trên tsumind.com. Đăng nhập tài khoản vẫn qua tsudev.com cho tới khi máy chủ đăng nhập chuyển sang tên mới.

### Khác
* Sửa lỗi hộp thoại chọn tệp (nút Duyệt trong Tùy chọn) có thể làm ứng dụng không phản hồi trên Windows 11.
* Liên kết trong ứng dụng (mã nguồn, báo lỗi, tài liệu) trỏ kho mã **tsumind-org/tsutramon**. Từ bản này, chứng thực build của gói phát hành mang tên `tsumind-org/tsutramon` (xem trang [Bảo mật](https://tramon.tsumind.com/security/)).
* Website có trang [Bản quyền](https://tramon.tsumind.com/license/): tác giả, đồng tác giả (tác giả gốc TrafficMonitor), người đóng góp và danh sách phiên bản.

## 26.11.2502 (25/11/2026)

### Tài khoản tsudev (tuỳ chọn)
* Thẻ mới **Cài đặt → Tài khoản tsudev**: đăng nhập tài khoản tsudev để kiểm tra và gia hạn **TsuDEV Pro**. Không bắt buộc - **chưa đăng nhập, Tsu Tramon vẫn đủ mọi tính năng và không gửi dữ liệu nào của bạn lên mạng**.
* Màn đăng nhập: **Google**, **GitHub**, **Tài khoản tsudev (email)**, **khoá truy cập** (passkey) hoặc **mã QR** quét bằng điện thoại đã đăng nhập. Mọi cách đều mở trang tsudev.com trong trình duyệt; mật khẩu không bao giờ nhập vào Tsu Tramon.
* Phiên đăng nhập lưu trong Windows Credential Manager; trạng thái TsuDEV Pro có chữ ký số nên vẫn đúng khi mất mạng. **Đăng xuất và xóa dữ liệu cục bộ** thu hồi phiên trên tsudev.com và xoá mọi dữ liệu tài khoản trên máy (cấu hình, lịch sử lưu lượng giữ nguyên).
* Nhắc gia hạn TsuDEV Pro 7 ngày trước khi hết hạn và báo một lần khi đã hết hạn.
* Màn **TsuDEV Pro**: xem trạng thái, mua hoặc gia hạn trên tsudev.com, ủng hộ tsudev (không cần tài khoản).

### Chế độ ngoại tuyến hoàn toàn
* Công tắc ở **Cài đặt → Tài khoản tsudev**: khi bật, Tsu Tramon không tự kết nối ra ngoài - không kiểm tra bản cập nhật, không lấy IP công cộng, không đăng nhập hay làm mới TsuDEV Pro.
* Trang mới [Quyền riêng tư](https://tramon.tsudev.com/quyen-rieng-tu/) liệt kê mọi kết nối mạng của ứng dụng, khi nào mở và gửi gì.

### Plugin
* Giao diện plugin đổi tên lớp thành `ITsuTramon`; tên cũ `ITsudevTrafficMonitor` và `ITrafficMonitor` vẫn dùng được. API phiên bản 8 và tương thích nhị phân không đổi - plugin đã có không cần build lại.

## 26.11.2501 (25/11/2026)

### Icon khay hệ thống
* Icon khay **dễ nhìn hơn trên thanh tác vụ nền tối**: thêm viền màu nhấn, độ tương phản với nền đạt tối thiểu 3:1 (WCAG). Icon khay kiểu viền sát mép cũng rõ hơn.

### Khác
* Liên kết trong ứng dụng (mã nguồn, tài liệu tiếng Anh, kiểm tra cập nhật) trỏ tên kho mã mới **tsumind-org/tsutramon**. Bản cũ đã cài vẫn cập nhật bình thường.

## 26.11.2401 (24/11/2026)

### Tên mới: Tsu Tramon
* Phần mềm đổi tên thành **Tsu Tramon**; tệp chạy là **TsuTramon.exe**, gói tải về có dạng `tsutramon_26.11.2401_windows-x64.zip`. Website mới: [tramon.tsudev.com](https://tramon.tsudev.com) (địa chỉ cũ tự chuyển sang).
* Lần chạy đầu, Tsu Tramon **tự chép cấu hình và lịch sử lưu lượng** từ `%AppData%\tsudev-trafficmonitor` (hoặc `%AppData%\TrafficMonitor` của bản rất cũ) sang `%AppData%\tsutramon`. Thư mục cũ được giữ nguyên để quay lại bản cũ vẫn dùng được.
* **Tự khởi động cùng Windows** (Registry hoặc Task Scheduler) của bản cũ được chuyển sang Tsu Tramon. Nếu bản cũ đang chạy, Tsu Tramon báo "đang chạy sẵn" thay vì chạy song song - hãy thoát bản cũ trước.

### Sửa lỗi
* Kiểm tra tự khởi động qua Registry có thể đọc sai đường dẫn chương trình (mất ký tự cuối) và báo nhầm là chưa bật.

## 26.11.1202 (12/11/2026)

### Thu gọn cửa sổ nổi vào mép màn hình
* Kéo cửa sổ nổi **sát mép màn hình** (trái, phải, trên, dưới) rồi thả: cửa sổ trượt ra ngoài mép và mờ dần, ở mép còn một **tay nắm mũi tên** nhỏ (sáng lên khi trỏ chuột). Trong lúc kéo, khi tới mép sẽ có gợi ý mờ.
* **Bấm mũi tên** hoặc bấm biểu tượng khay: cửa sổ trượt trở lại kèm hiệu ứng lò xo nhẹ. **Kéo mũi tên dọc mép** để dời chỗ; **chuột phải** mở menu.
* Cạnh giáp màn hình thứ hai không thu gọn. Trạng thái thu gọn được nhớ qua lần chạy sau.
* Bật/tắt: **Cài đặt** → **Cửa sổ chính**, hoặc menu **Chức năng khác** → **Thu gọn vào mép màn hình khi kéo sát mép** (mặc định bật).
* Kéo cửa sổ lố ra ngoài màn hình thì cửa sổ trượt mượt về thay vì nhảy.

### Thương hiệu
* **Icon khay hệ thống** đổi sang logo mới (bản 26.11.1201 vẫn dùng icon sóng cũ). Mục "Đổi Icon khay hệ thống" có các kiểu: mặt cú màu (mặc định), cú đơn sắc trắng/đen, cú tròn viền xanh.

## 26.11.1201 (12/11/2026)

### Đổi tên thành tsudev-trafficmonitor
* Phần mềm, tệp chương trình (`tsudev-trafficmonitor.exe`), thư mục trong gói zip, tài liệu và website thống nhất tên **tsudev-trafficmonitor** theo hệ sinh thái tsudev.
* **Tự chuyển dữ liệu:** lần chạy đầu, cấu hình và lịch sử lưu lượng ở `%AppData%\TrafficMonitor` được chép sang `%AppData%\tsudev-trafficmonitor` (thư mục cũ giữ nguyên để quay lại bản cũ vẫn dùng được).
* **Tự chuyển tự khởi động cùng Windows:** mục Registry/Task Scheduler tên cũ của chính phần mềm này được thay bằng tên mới; mục thuộc bản TrafficMonitor gốc cài riêng (nếu có) không bị đụng tới.
* Bản cũ và bản mới không chạy cùng lúc: chạy bản mới khi bản cũ đang mở sẽ báo phần mềm đang chạy.
* Plugin có sẵn vẫn dùng được (giao diện plugin không đổi; tên `ITrafficMonitor` giữ làm tên khác của `ITsudevTrafficMonitor`).

### Sửa lỗi
* **Mất lưu lượng của ngày hôm trước:** sau khi qua nửa đêm, lần lưu tự động đầu tiên ghi đè bản ghi hôm qua trong tệp lịch sử (chỉ còn trong bộ nhớ); nếu chương trình bị tắt đột ngột trước khi thoát bình thường thì mất hẳn ngày đó. Nay lưu đầy đủ khi tệp chưa khớp, và lúc khởi động luôn lấy lại những ngày còn thiếu từ tệp sao lưu `history_traffic.dat.bak`.

### Gọn giao diện
* Gỡ lựa chọn nguồn cập nhật Gitee (đã vô hiệu từ bản Việt hóa đầu tiên); Cài đặt Chung ghi "Nguồn tải: GitHub".
* Gỡ chuỗi và tài nguyên ủng hộ của dự án gốc; hộp thoại Giới thiệu có liên kết **Ủng hộ tsudev** mở trang ủng hộ https://trafficmonitor.tsudev.com/ung-ho/ (chương trình không chứa thông tin chuyển khoản).

### Thương hiệu
* Logo mới cho icon chương trình, icon khay, hộp thoại Giới thiệu và website; thêm skin `tsudev_Logo`.

## 26.11.1001 (10/11/2026)

### Sửa lỗi
* Sau khi tự tải gói cập nhật và kiểm SHA-256 khớp, bản 26.11.0905 không mở được thư mục Tải về; nay mở đúng thư mục và chọn sẵn tệp.

### Bảo mật
* Đọc tệp skin (`skin.xml`) an toàn hơn: tệp tối đa 1 MB, giới hạn số phần tử và độ sâu; kích thước, tọa độ, cỡ phông, màu ngoài khoảng hợp lệ được đưa về khoảng hợp lệ; chuỗi quá dài bị cắt. Skin không hợp lệ thì dùng giao diện mặc định. Có kiểm thử tự động và fuzzing với các skin thật.
* **Build tái lập:** cùng mã nguồn và cùng bộ công cụ cho ra cùng `TrafficMonitor.exe` và cùng gói zip từng byte; CI tự build hai lần để kiểm. "Ngày biên dịch" trong Giới thiệu nay là thời điểm commit của mã nguồn. Cách tự kiểm: [SECURITY.md](../SECURITY.md#build-tái-lập-reproducible-build).

## 26.11.0905 (09/11/2026)

### Bảo mật
* Khi bạn đồng ý cập nhật, ứng dụng **tự tải gói** đúng kiến trúc (có hộp thoại tiến độ và nút Hủy), tính SHA-256 trong lúc tải và so với SHA-256 trong thông tin phiên bản có chữ ký số. Chỉ khi khớp mới lưu vào thư mục Tải về và mở thư mục chọn sẵn tệp; không khớp thì xóa tệp và báo lỗi. Bạn không còn phải tự đối chiếu mã băm.
* Chỉ tải từ trang Releases của repo; mọi bước chuyển hướng phải tới máy chủ của GitHub qua HTTPS; giới hạn 50 MB; không ghi đè tệp có sẵn; tệp lưu được đánh dấu "tải từ Internet" như khi tải bằng trình duyệt. Ứng dụng không tự giải nén hay tự chạy gói.
* Tải thất bại (lỗi mạng): ứng dụng hỏi có mở liên kết trong trình duyệt như trước không.
* Kiểm thử tích hợp trong CI tải gói phát hành thật để thử các trường hợp khớp, lệch SHA-256, quá kích thước, hủy và chuyển hướng tới máy chủ lạ.

### Khác
* Repo cũ `TrafficMonitor-VN` được gỡ; mọi mã nguồn, bản phát hành và kênh cập nhật nằm ở repo `tsudev-org/tsudev-trafficmonitor`.

## 26.11.0904 (09/11/2026)

> Số 26.11.0903 không phát hành (bản build lỗi ở bước sinh SBOM trước khi tạo Release); 26.11.0904 có cùng nội dung.

### Bảo mật
* Nâng thư viện đọc XML tinyxml2 lên 11.0.0 (trước là bản 9.0 chưa phát hành chính thức), vá CVE-2024-50614 và CVE-2024-50615: tệp `skin.xml` độc hại có thể làm ứng dụng dừng đột ngột.
* Kiểm tra cập nhật chấp nhận liên kết tải từ cả địa chỉ cũ (`tsudev-tsudev`) và địa chỉ mới (`tsudev-org`) của kho mã; vẫn chỉ tin thông tin phiên bản có chữ ký hợp lệ.
* Mỗi gói phát hành kèm SBOM chuẩn SPDX 2.3 (`*.spdx.json`) có chứng thực của GitHub<!-- web:bo --> (`gh attestation verify <tệp.zip> -R tsudev-org/tsudev-trafficmonitor --predicate-type https://spdx.dev/Document/v2.3`)<!-- /web:bo -->.
* Logic kiểm tra cập nhật có kiểm thử tự động, chạy thêm AddressSanitizer và fuzzing trong CI; CodeQL quét cả website, script và workflow.

### Kho mã
* Kho mã chuyển sang tổ chức [tsudev-org](https://github.com/tsudev-org/tsudev-trafficmonitor); liên kết trong ứng dụng, tài liệu và website trỏ địa chỉ mới. Địa chỉ cũ tự chuyển hướng, bản đã cài vẫn nhận cập nhật.

### Website
* Sửa độ tương phản của liên kết đang chọn trong menu và cho phép cuộn khối mã bằng bàn phím (kiểm bằng axe-core, chuẩn WCAG 2.2 AA).

## 26.11.0902 (09/11/2026)

### Nhận diện tsudev
* Icon chương trình (tệp exe, cửa sổ, thanh tác vụ, kiểu biểu tượng khay thứ tư) là chú cú tsudev; các kiểu biểu tượng khay dạng đồ thị mạng giữ nguyên.
* Hộp thoại Giới thiệu: ảnh đầu mới; dòng bản quyền "Bản quyền (c) 2026 tsudev"; bỏ liên kết "Dự án gốc" và "Lời cảm ơn". Giấy phép Anti 996 và thông báo bản quyền bắt buộc xem tại liên kết "Giấy phép sử dụng".
* Người dịch gói tiếng Việt và tiếng Anh ghi tsudev; gói ngôn ngữ khác không hiện dòng người dịch.

### Giao diện (skin)
* Thêm skin `tsudev_DoThi_Sang` (nền sáng) và `tsudev_DoThi_Toi` (nền tối): nền đồ thị tốc độ mạng, hiện thêm GPU và ổ cứng khi bật "Hiện thêm thông số".

### Bảo mật
* Bỏ kiểm tra phiên bản plugin qua mạng tới kho của bên thứ ba: ứng dụng chỉ còn gọi mạng để kiểm tra cập nhật có chữ ký và tra IP công cộng khi người dùng mở Chi tiết mạng. Giao diện plugin giữ nguyên (API phiên bản 8).

### Tài liệu
* Tài liệu tiếng Anh viết lại (README, Hỏi đáp, nhật ký cập nhật); thêm CHANGELOG.md.

## 26.11.0901 (09/11/2026)

### Cách đánh số phiên bản mới
* Từ bản này, phiên bản theo khuôn **`{YY}.{M}.{DD}{NN}`** của tsudev (năm.tháng.ngày + số thứ tự trong ngày): `26.11.0901` là bản đầu tiên ngày 09/11/2026. Bản ngay trước là V1.91-vn; so sánh theo số nên các bản cũ vẫn nhận ra bản cập nhật.
* Tag phát hành dạng `V26.11.0901-vn`; gói tải về đổi tên thành `tsudev-trafficmonitor_26.11.0901_<kiến trúc>_Lite.zip`.

### Tài liệu tiếng Anh
* Thêm tài liệu tiếng Anh: Plugin (`Plugin_en-us.md`), Kho giao diện (`SkinGallery_en-us.md`), Hướng dẫn tạo skin (`SkinTutorial_en-us.md`), Phát triển plugin (`PluginDev_en-us.md`).
* Khi giao diện dùng ngôn ngữ khác tiếng Việt, các liên kết Trợ giúp, Tải thêm mẫu mạng, Hướng dẫn tạo skin, Tải thêm Plugin, Hướng dẫn làm Plugin mở tài liệu tiếng Anh (Trợ giúp mở `README_en-us.md`); tiếng Việt vẫn mở website.

## V1.91-vn (09/11/2026)

### Liên kết
* Website sản phẩm **https://trafficmonitor.tsudev.com** đã chạy trên tên miền chính thức (Cloudflare Pages, HSTS, CSP chặt, DNSSEC, CAA).
* Các liên kết trong ứng dụng mở trang hướng dẫn trên website thay cho tệp `.md` trên GitHub: Hỏi đáp (`/huong-dan/hoi-dap/`), Nhật ký cập nhật (`/nhat-ky/`), Trợ giúp (`/huong-dan/`), Kho giao diện, Tự làm giao diện, Plugin, Phát triển plugin. Bản `.md` trên GitHub vẫn giữ làm dự phòng.
* Ngôn ngữ khác tiếng Việt: Hỏi đáp và Nhật ký cập nhật vẫn mở tài liệu tiếng Anh trên GitHub (`FORK_HELP_EN_URL`, `FORK_UPDATE_LOG_EN_URL`).

## V1.90-vn (09/11/2026)

### Giao diện (skin)
* Skin mặc định mới **`0_tsudev_Cu`** (chú cú tsudev, nền sáng) và skin **`tsudev_VongMang`** (biểu tượng tsudev, nền tối), sinh bằng `tools/skin_assets/make_skins.py` từ ảnh nguồn của tsudev.
* Gỡ 4 skin có hình nhân vật hoạt hình của bên thứ ba kế thừa từ bản gốc: `0_MacDinh`, `MacDinh2`, `GiaoDien01`, `GiaoDien02`. Máy đang dùng các skin này tự chuyển sang `0_tsudev_Cu` (skin đầu tiên theo thứ tự tên).

## V1.89-vn (09/11/2026)

### Sửa lỗi
* Hộp thoại Giới thiệu: chữ "Lời cảm ơn" đè lên liên kết "tsudev.com" (V1.88-vn) vì được xếp vào cột thứ ba khi tự giãn theo độ dài chữ; nay các liên kết xếp đúng hai cột.

## V1.88-vn (09/11/2026) - Bản cập nhật có chữ ký số

### Nhận diện tsudev
* Thông tin tệp chương trình: nhà phát hành `tsudev`, `Copyright (c) 2026 tsudev`, kèm `https://tsudev.com`.
* Hộp thoại Giới thiệu thêm liên kết tới [tsudev.com](https://tsudev.com).
* Trang sản phẩm [trafficmonitor.tsudev.com](https://trafficmonitor.tsudev.com): tải về kèm SHA-256, hướng dẫn, nhật ký, bảo mật.

### Bảo mật
* Mọi URL ứng dụng dùng (kể cả ghi công thư viện bên thứ ba và dịch vụ tra IP công cộng) khai báo một chỗ duy nhất trong `ForkConfig.h`; bỏ hàm thử nghiệm không dùng gọi tới một trang bên ngoài.
* Thêm `tools/check_urls.py` chạy trong CI: chặn `http://`, URL ngoài danh sách cho phép và URL viết thẳng trong mã C++ ngoài `ForkConfig.h`; kiểm tra liên kết còn sống hằng tuần.
* GitHub Actions ghim theo SHA commit; tạo Release cần duyệt qua environment `release`.
* **Thông tin phiên bản có chữ ký:** kiểm tra cập nhật đọc `version_signed.xml` của bản phát hành mới nhất và chỉ tin khi chữ ký ECDSA P-256 hợp lệ (xác minh bằng Windows CNG, khóa công khai nhúng trong ứng dụng); chỉ báo cập nhật khi phiên bản lớn hơn bản đang chạy. Hộp thoại cập nhật hiện SHA-256 của gói để đối chiếu sau khi tải.
* Truy cập mạng: sau khi theo chuyển hướng, URL cuối phải là HTTPS và thuộc danh sách máy chủ cho phép.
* SECURITY.md: mô tả chuỗi tin cậy (chữ ký → SHA-256 → chứng thực build) và cách tự kiểm tra.

### Bản đầy đủ (đo nhiệt độ)
* Đọc giá trị cảm biến dạng `float` thay vì `double` rồi ép ngầm; ép kiểu tường minh mức dùng GPU/ổ cứng. CI build thêm bản đầy đủ x64 (không phát hành) với cùng mức kiểm tra cảnh báo như bản Lite.

## V1.87-vn (08/11/2026) - Bản cầu nối sang kho mã mới

### Chuyển kho mã
* Kho mã chính chuyển sang [tsudev-tsudev/tsudev-trafficmonitor](https://github.com/tsudev-tsudev/tsudev-trafficmonitor). Từ bản này, kiểm tra cập nhật, tải bản mới, trang hướng dẫn và báo lỗi đều dùng kho mới. Kho cũ `TrafficMonitor-VN` được lưu trữ (chỉ đọc) và vẫn giữ toàn bộ lịch sử commit.
* Người dùng V1.86-vn cập nhật như bình thường lên V1.87-vn; các bản sau tự lấy từ kho mới.

### Sửa lỗi
* Kiểm tra phiên bản plugin: bảng phiên bản mới nhất được ghi từ luồng kiểm tra cập nhật và đọc từ hộp thoại Quản lý plugin mà không khóa (có thể crash khi mở hộp thoại đúng lúc đang kiểm tra); nay phân tích vào bảng tạm rồi thay dưới khóa, hàm đọc trả về bản sao.
* Menu con plugin và menu "Sửa mẫu" ép handle menu `HMENU` về `UINT` 32-bit trên bản 64-bit; nay dùng `UINT_PTR`.
* Đọc tệp (`GetFileContent`): khi `tellg()` lỗi trả về -1, giá trị bị ép thành kích thước cực lớn rồi cấp phát; nay kiểm tra lỗi và chỉ giữ số byte thực đọc được.
* Sửa toàn bộ cảnh báo ép kiểu số (C4244, C4267, C4018), cắt con trỏ (C4302, C4311) và chuỗi tiếng Việt trong chuỗi `char` (C4566) của bản Lite; CI coi các cảnh báo này là lỗi để không phát sinh lại.
* Thời điểm build trong hộp thoại Giới thiệu mất năm ("Sun 11/08/") khi build trên máy locale en-US; nay ghi dạng `yyyy-MM-dd HH:mm:ss UTC`.
* Kho giao diện: thiếu dấu cách sau "Người thiết kế:".
* Thông báo trong các gói ngôn ngữ có dấu `=` thừa trước cụm trong ngoặc kép (ví dụ `tệp= "..."`, `"Tùy chọn" >= "Cài đặt chung"`), lỗi có sẵn từ bản gốc; đã bỏ ở mọi gói ngôn ngữ.

### Chuyển liên kết về TrafficMonitor-VN
* "Tải thêm mẫu mạng" (Kho giao diện), "Tải thêm Plugin" và "Hướng dẫn làm Plugin" (Quản lý Plugin) mở trang tiếng Việt của TrafficMonitor-VN: [KhoGiaoDien.md](../KhoGiaoDien.md), [Plugin.md](../Plugin.md), [PhatTrienPlugin.md](../PhatTrienPlugin.md)
* Thông báo crash ở 14 gói ngôn ngữ còn lại (Pháp, Đức, Nhật...) hướng dẫn báo lỗi tại trang Issues của TrafficMonitor-VN thay vì gửi email.
* Mọi URL của bản Việt hóa gom về `ForkConfig.h`.

### Giao diện (bổ sung sau khi kiểm tra bằng ảnh chụp thật)
* Rút gọn "Đổi vị trí hàng trên/dưới cho Upload/Download", "Mỗi thông số một màu riêng biệt" (bị khung nhóm che dù điều khiển tự giãn khi chạy) và tên ngôn ngữ "Tiếng Việt (Chuẩn)" → "Tiếng Việt" (bị cắt trong ô chọn ngôn ngữ).
* Cấu hình ngôn ngữ cũ (lưu kèm tên hiển thị "Tiếng Việt (Chuẩn)") được tự khớp theo mã BCP-47 sang gói hiện tại, tránh ô chọn ngôn ngữ nhảy về "Theo hệ thống" sau khi đổi tên hiển thị.

### Sửa sau đợt kiểm thử giao diện tự động (V1.87-vn)
* Tự động chọn card mạng: trên máy có card ảo (Hyper-V/WSL, VirtualBox...) phần mềm có thể chọn card ảo vì nó có nhiều byte nhất, nên cửa sổ nổi hiện tốc độ gần bằng 0 dù đang tải qua Wi-Fi/LAN. Nay ưu tiên card có cổng mặc định (default gateway); nếu không card nào có thì chọn như cũ.
* Nhãn mặc định của cửa sổ nổi đổi từ "Up:"/"Down:" (tiếng Anh, chữ đè lên hình trang trí của skin mặc định) thành "↑:"/"↓:". Nhãn người dùng tự đặt không bị ảnh hưởng.
* Hộp thoại Giới thiệu hiện lặp "Tiếng Việt Bản dịch tiếng Việt: …"; nay là "Bản dịch Tiếng Việt: …".
* Quản lý Plugin: tiêu đề cột "Phiên bản" bị cắt thành "Phiên b..."; chia lại độ rộng cột.

## V1.86-vn (07/11/2026) - Bản Việt hóa đầu tiên

Dựa trên TrafficMonitor 1.86.

### Việt hóa
* Giao diện tiếng Việt mặc định ở lần chạy đầu; gói ngôn ngữ tiếng Việt đầy đủ 438/438 chuỗi và được nhúng trong tệp chương trình.
* Bổ sung bản tiếng Việt cho hộp thoại chọn màu và plugin mẫu (PluginDemo).
* Dịch toàn bộ chú thích mã nguồn (≈2.800 đoạn, 186 tệp), tên nhóm thư mục trong Visual Studio, tài liệu README, Hỏi đáp, hướng dẫn tạo skin, mẫu báo lỗi sang tiếng Việt.
* Chuyển 27 tệp nguồn mã hóa GBK/UTF-16 sang UTF-8 (BOM); đổi tên thư mục skin tiếng Trung sang tên không dấu.

### Giao diện
* Sửa 13 chỗ chữ tiếng Việt bị cắt trong các hộp thoại Cài đặt (đo bằng phông Segoe UI 9pt so với kích thước điều khiển): rút gọn câu dịch, nới rộng nút "Khôi phục mặc định" trong Cài đặt Windows 11; sửa 2 chỗ tương tự ở bản tiếng Anh.

### Gỡ tiếng Trung và phân định bản quyền
* Bỏ gói ngôn ngữ tiếng Trung giản thể/phồn thể, hộp thoại chọn màu tiếng Trung, lời cảm ơn tiếng Trung (thay bằng bản tiếng Việt) và phần nội dung cập nhật tiếng Trung.
* Thông tin phiên bản của tệp chương trình dùng locale tiếng Việt, tên sản phẩm "TrafficMonitor-VN".
* Hộp thoại Giới thiệu: bỏ mục quảng bá phần mềm khác, thêm dòng bản quyền của bản Việt hóa; báo lỗi khi crash chuyển về trang Issues của TrafficMonitor-VN thay vì email.
* Bỏ 2 skin dùng hình nền/logo Windows của Microsoft (GiaoDien04, GiaoDien07); skin GiaoDien11 đổi chữ tiếng Trung "bộ nhớ" in trong ảnh nền thành "RAM".
* Bỏ ảnh chụp màn hình giao diện tiếng Trung khỏi tài liệu (sẽ thay bằng ảnh giao diện tiếng Việt).
* Thêm NOTICE.md phân định bản quyền; giữ nguyên thông báo giấy phép gốc theo yêu cầu của giấy phép Anti 996.
* `tools/check_i18n.py` quét chữ Trung trong cả tài liệu, tệp `.rc` UTF-16, `.ini`, `.xml`... (trừ LICENSE_CN và gói tiếng Nhật).

### Bảo mật
* Kiểm tra cập nhật chỉ dùng repo TrafficMonitor-VN; liên kết tải bị ràng buộc chặt vào trang Releases của repo.
* So sánh phiên bản theo số (sửa lỗi so sánh chuỗi).
* `GetURL` chỉ chấp nhận HTTPS, có timeout và giới hạn kích thước.
* Tra cứu IP công cộng chuyển sang ipify; kiểm tra định dạng IP.
* Chống DLL hijacking khi khởi động và khi nạp plugin.
* Bật Control Flow Guard, CET, ASLR, DEP, `/sdl` cho bản Release.
* CI: build mỗi lần push/PR, CodeQL, Dependabot, mã băm SHA-256 và chứng thực nguồn gốc cho bản phát hành.

### Sửa lỗi
* Bản ARM64EC chọn nhầm liên kết tải bản x64 khi kiểm tra cập nhật.
* `GetJsonValueSimple` có thể gây lỗi `out_of_range` với dữ liệu không hợp lệ.
* Mẫu báo lỗi tiếng Anh trỏ nhầm sang repo không liên quan.
* Không lấy được IP công cộng ("Lỗi lấy dữ liệu"): URL ipify thiếu "/" trước "?" khiến WinINet bỏ mất tham số `format=json`; phân tích phản hồi chấp nhận cả JSON lẫn văn bản thuần.
* `GetURL` đọc phản hồi dạng byte thô thay vì gói vào `CString` (tránh byte rác cuối chuỗi khi phản hồi có số byte lẻ); ghi nhật ký gỡ lỗi khi mã HTTP khác 200 hoặc phản hồi quá lớn.
* IPv6: khi máy không có địa chỉ IPv6 toàn cầu (nhà mạng/router không cấp IPv6), hiển thị "Không có kết nối IPv6" thay vì "Lỗi lấy dữ liệu".
* Hộp thoại Chi tiết mạng: luồng lấy IP công cộng không còn thao tác trực tiếp lên điều khiển và đối tượng hộp thoại (có thể đã bị hủy); nhấp đúp liên tục không tạo nhiều luồng; có thể nhấp đúp lại để làm mới; IPv4 hiển thị ngay không chờ IPv6.
* Hộp thoại Chi tiết mạng dùng bản sao dữ liệu thay vì con trỏ vào bảng giao diện mạng mà luồng giám sát có thể cấp phát lại (nguy cơ crash); số byte đã nhận/gửi cập nhật mỗi giây.
* Bộ đếm lưu lượng 64-bit (`GetIfEntry2`): bộ đếm 32-bit cũ quay vòng sau mỗi 4 GiB làm mất lưu lượng thống kê và hiển thị sai tổng dữ liệu; tốc độ card mạng trên 4 Gbps (10 GbE) hiển thị đúng.
* An toàn luồng: khởi tạo lại kết nối mạng chỉ chạy trên luồng giao diện, có khóa bảo vệ bảng giao diện mạng giữa luồng giám sát và luồng giao diện.
* Phát hiện thay đổi số kết nối mạng (bật/tắt VPN, cắm cáp...) không bao giờ hoạt động do biến đếm luôn bằng -1.
* Cấp phát bảng giao diện mạng an toàn khi số card thay đổi giữa hai lần gọi (trước đây có thể đọc bảng chưa khởi tạo); bỏ qua bảng rỗng.
* Tính tốc độ mạng theo đồng hồ đơn điệu thay vì giờ hệ thống: chỉnh giờ/đồng bộ NTP có thể gây chia cho 0 (crash) hoặc tốc độ sai.
* Lưu lịch sử lưu lượng qua tệp tạm rồi thay thế, tránh mất toàn bộ lịch sử khi mất điện/đầy đĩa giữa lúc ghi; không ghi đè lịch sử khi tệp tạm thời không đọc được.
* Hộp thoại Chi tiết mạng mở trang của kết nối đang hoạt động có lưu lượng lớn nhất khi đang "Chọn tất cả" hoặc kết nối đang chọn không hoạt động (trước đây có thể mở trang card bị tắt, toàn số 0 và IP 0.0.0.0); trang của kết nối không hoạt động được ghi chú "Không hoạt động" và làm mờ các giá trị.
