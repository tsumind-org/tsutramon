# Chính sách bảo mật - TsuTramon

## Phiên bản được hỗ trợ

Chỉ **bản phát hành mới nhất** trên trang [Tải về](https://tramon.tsumind.com/download/) nhận bản vá bảo mật.

<!-- web:bo -->
## Báo cáo lỗ hổng

**Không** báo lỗ hổng bảo mật qua Issues công khai.

Gửi thư tới **security@tsumind.com**, hoặc dùng tính năng **[Private vulnerability reporting](https://github.com/tsumind-org/tsutramon/security/advisories/new)** của GitHub (tab *Security* → *Report a vulnerability*). Vui lòng cung cấp:

* Phiên bản, cách cài (bộ cài, bản di động, Scoop), phiên bản Windows.
* Mô tả lỗ hổng, mức ảnh hưởng và các bước tái hiện (PoC tối thiểu nếu có).

Cam kết phản hồi: xác nhận đã nhận trong **5 ngày làm việc**; đánh giá và kế hoạch khắc phục trong **30 ngày**. Người báo cáo sẽ được ghi công (nếu đồng ý) khi công bố bản vá.

## Kiểm tra tính toàn vẹn tệp tải về

Mỗi bản phát hành kèm tệp `SHA256SUMS.txt` do quy trình CI tự tạo. Trước khi chạy, hãy kiểm tra mã băm trong PowerShell:

```powershell
Get-FileHash .\tsutramon_<phiên bản>_windows-x64-setup.exe -Algorithm SHA256
```

So sánh kết quả với dòng tương ứng trong `SHA256SUMS.txt`. Nếu không khớp, **không chạy** tệp và báo cho chúng tôi.

Bản phát hành còn kèm **chứng thực nguồn gốc build** (build provenance attestation) của GitHub. Có thể xác minh bằng GitHub CLI:

```bash
gh attestation verify tsutramon_<phiên bản>_windows-x64-setup.exe --repo tsumind-org/tsutramon
```

Chứng thực ghi tên repo tại thời điểm build (TMNC-EXCEPTION: danh tính ký lịch sử). Repo đổi tên `tsudev-trafficmonitor` →
`tsutramon` ngày 24/11/2026 và org đổi tên `tsudev-org` → `tsumind-org` ngày 30/11/2026, nên: bản **đến hết 26.11.2401** <!-- TMNC-EXCEPTION: tên org cũ trong danh tính ký -->
kiểm bằng `--repo tsudev-org/tsudev-trafficmonitor`; bản **26.11.2402-26.11.2502** bằng `--repo tsudev-org/tsutramon`; các bản
sau bằng `--repo tsumind-org/tsutramon`.
<!-- /web:bo -->

## Chuỗi tin cậy của bản cập nhật

1. **Chữ ký thông tin phiên bản** - ứng dụng chỉ tin `version_signed.xml` có chữ ký hợp lệ (xem mục 1 bên dưới).
2. **SHA-256** - từ 26.11.0905, khi bạn đồng ý cập nhật, ứng dụng **tự tải gói** đúng kiến trúc, tính SHA-256 trong lúc tải và so với SHA-256 trong thông tin phiên bản có chữ ký; chỉ khi khớp mới dùng gói. Lệch thì xóa tệp và báo lỗi. Bản sau 26.12.0101 cài tại chỗ rồi tự mở lại: gói được băm lại ngay trước khi giải nén (tệp bị khoá ghi từ lúc băm), phiên bản và kiến trúc trong gói phải đúng với thông tin đã ký, tệp cũ được giữ tới khi bản mới khởi động và được trả lại nếu thay tệp dở dang hoặc không mở được bản mới (`tsutramon/UpdateInstall.h`). Không cài tại chỗ được, hoặc bản 26.11.0905 đến 26.12.0101: gói được lưu vào thư mục Tải về (Downloads). Mã băm này cũng có trong `SHA256SUMS.txt` của bản phát hành; nếu tải bằng trình duyệt (bản cũ hơn, hoặc khi tự tải thất bại), đối chiếu bằng `Get-FileHash <tệp.zip> -Algorithm SHA256` (PowerShell).<!-- web:bo -->
3. **Chứng thực nguồn gốc build** - mỗi gói được GitHub Actions chứng thực (`gh attestation verify <tệp> -R tsumind-org/tsutramon`; bản 26.11.2402-26.11.2502: `-R tsudev-org/tsutramon`; bản đến 26.11.2401: `-R tsudev-org/tsudev-trafficmonitor`), chứng minh gói được build từ mã nguồn của repo này tại đúng tag phát hành.<!-- /web:bo -->

Tự kiểm tra chữ ký thông tin phiên bản (cần OpenSSL và Python):

```bash
python3 -c "import base64,sys;r=base64.b64decode(open('version_signed.xml.sig').read());i=lambda b:(b'\0'+b.lstrip(b'\0') if b.lstrip(b'\0')[0]&0x80 else b.lstrip(b'\0'));x,y=i(r[:32]),i(r[32:]);s=b'\2'+bytes([len(x)])+x+b'\2'+bytes([len(y)])+y;sys.stdout.buffer.write(b'\x30'+bytes([len(s)])+s)" > sig.der
openssl dgst -sha256 -verify update_signing_pub.pem -signature sig.der version_signed.xml
```

## Build tái lập (reproducible build)

Từ 26.11.1001, cùng mã nguồn (cùng commit) build bằng cùng bộ công cụ cho ra `TsuTramon.exe` và gói zip **giống nhau từng byte**:

* `/Brepro` cho trình biên dịch và trình liên kết: PE timestamp và GUID PDB lấy từ băm nội dung thay vì thời điểm build; `/PDBALTPATH:%_PDB%` không ghi đường dẫn thư mục build vào exe ([`Directory.Build.props`](./Directory.Build.props)).
* "Ngày biên dịch" trong hộp thoại Giới thiệu là **thời điểm commit** (`SOURCE_DATE_EPOCH` hoặc `git log -1 --format=%ct`), không phải giờ build ([`tsutramon/print_compile_time.bat`](./tsutramon/print_compile_time.bat)).
* Gói zip tạo bằng [`tools/make_zip.py`](./tools/make_zip.py): thứ tự mục, thời gian (thời điểm commit), thuộc tính cố định ([`tools/make_package.ps1`](./tools/make_package.ps1), dùng chung cho phát hành và CI).
* Mỗi lần CI (`build.yml`), mỗi kiến trúc được build hai lần (lần hai là *Rebuild*) và đóng gói ở hai thư mục khác nhau; PE timestamp, SHA-256 của exe và zip phải trùng, nếu không CI báo lỗi.

<!-- web:bo -->
Tự kiểm một bản phát hành (Windows, Visual Studio 2022 có MFC v143):

```powershell
git clone https://github.com/tsumind-org/tsutramon; cd tsutramon
git checkout v26.11.2401
msbuild tsutramon_Lite.sln -m -p:Configuration="Release (lite)" -p:Platform=x64 -p:PlatformToolset=v143
Get-FileHash "Bin\x64\Release (lite)\TsuTramon.exe"   # so với TsuTramon.exe trong gói zip của bản phát hành
```

**Giới hạn:** exe chỉ trùng byte khi dùng **cùng phiên bản** MSVC, MFC và Windows SDK như máy build của GitHub Actions (ảnh `windows-2022` tại thời điểm phát hành; phiên bản ghi trong nhật ký job "Build" của lần phát hành). Khác phiên bản bộ công cụ thì mã máy khác, không phải dấu hiệu bị sửa đổi. Gói zip còn phụ thuộc phiên bản zlib của Python; để đối chiếu, giải nén rồi so từng tệp. Chứng thực nguồn gốc build (`gh attestation verify`) vẫn là cách kiểm chính.
<!-- /web:bo -->

## Chữ ký số Authenticode

`TsuTramon.exe` **không** được ký Authenticode, và dự án **không có kế hoạch** ký: TsuTramon được xây dựng và phát triển với **chi phí 0 đồng**, trong khi mọi chứng thư ký mã được Windows tin cậy đều tốn phí; chương trình ký miễn phí cho mã nguồn mở (SignPath Foundation) chỉ nhận giấy phép được OSI phê duyệt, còn TsuTramon phải giữ giấy phép Anti 996 của dự án gốc.

Vì vậy Windows SmartScreen có thể cảnh báo "Windows protected your PC" khi chạy lần đầu (bấm **More info** → **Run anyway** sau khi đã kiểm tra tệp). Tính toàn vẹn được bảo đảm bằng các cách miễn phí, kiểm được độc lập:

* SHA-256 trong `SHA256SUMS.txt` và trên trang Tải về;<!-- web:bo -->
* chứng thực nguồn gốc build và SBOM của GitHub (`gh attestation verify`);<!-- /web:bo -->
* thông tin phiên bản có chữ ký ECDSA, ứng dụng tự kiểm SHA-256 khi cập nhật;
* build tái lập: tự build lại từ mã nguồn tại tag và so SHA-256 (mục trên).

## Mô hình mối đe dọa và biện pháp đã áp dụng

TsuTramon là ứng dụng desktop chạy với quyền người dùng (bản Lite) hoặc quyền Quản trị viên (bản đầy đủ có đo nhiệt độ). Các bề mặt tấn công chính và biện pháp tương ứng:

### 1. Cơ chế kiểm tra cập nhật
*Rủi ro:* tệp thông tin phiên bản bị giả mạo (tấn công chuỗi cung ứng, MITM) dẫn người dùng tới tệp độc hại.

* **Thông tin phiên bản có chữ ký (từ V1.88-vn).** Mỗi bản phát hành kèm `version_signed.xml` (phiên bản, liên kết tải, **SHA-256 của từng gói**) và chữ ký `version_signed.xml.sig` (ECDSA P-256/SHA-256). Khóa bí mật chỉ nằm trong secret của environment `release` trên GitHub (job phát hành cần chủ repo duyệt); khóa công khai nhúng trong `ForkConfig.h` và có bản PEM tại [`tools/keys/update_signing_pub.pem`](./tools/keys/update_signing_pub.pem). Ứng dụng xác minh chữ ký bằng Windows CNG; chữ ký sai thì bỏ toàn bộ thông tin cập nhật. Vì vậy kể cả khi GitHub, DNS hay kết nối mạng bị giả mạo, kẻ tấn công không thể đưa phiên bản/liên kết/mã băm giả vào ứng dụng.
* **Chống hạ cấp:** chỉ báo cập nhật khi phiên bản trong thông tin có chữ ký **lớn hơn** phiên bản đang chạy (so sánh theo số).
* Bản V1.87-vn (trước khi có chữ ký) đọc `version_utf8.info` không chữ ký qua **HTTPS**; tệp này vẫn được duy trì cho bản đó. Bản V1.86-vn đọc thông tin cập nhật từ repo cũ `TsuTramon` đã gỡ (11/2026) nên không còn nhận thông báo; hãy tải bản mới tại trang Tải về.<!-- web:bo -->
* Liên kết tải phải bắt đầu **chính xác** bằng `https://github.com/tsudev-org/tsudev-trafficmonitor/releases/download/`, tên repo mới (bản 26.11.2401-26.11.2502: `https://github.com/tsudev-org/tsutramon/releases/download/`; bản sau: `https://github.com/tsumind-org/tsutramon/releases/download/`) hoặc địa chỉ cũ trước khi chuyển repo `https://github.com/tsudev-tsudev/tsudev-trafficmonitor/releases/download/` (GitHub chuyển hướng; bản phát hành ghi liên kết theo địa chỉ cũ để bản đã cài vẫn cập nhật được), không chứa `..`, `@`, `?`, `#`, `%`, `\`, khoảng trắng hay ký tự điều khiển, và chỉ trỏ tới `.zip`/`.exe`. Liên kết được kiểm tra **hai lần** (khi phân tích và ngay trước khi mở).<!-- /web:bo -->
* Liên kết tải chỉ được nhận khi trỏ đúng nơi phát hành của TsuTramon, không chứa ký tự lạ và chỉ tới `.zip`/`.exe`; kiểm tra **hai lần** (khi phân tích và ngay trước khi tải).
* **Tự tải và kiểm SHA-256 (từ 26.11.0905).** Chỉ sau khi người dùng đồng ý, ứng dụng tải gói ở luồng nền (hộp thoại tiến độ có nút Hủy):
  * chỉ tải liên kết đã qua bộ lọc trên và trỏ tới gói `.zip`; tên tệp lưu lấy từ liên kết, chỉ gồm `A-Z a-z 0-9 . _ -`, không phải tên thiết bị DOS;
  * tự theo chuyển hướng (tối đa 5 bước) nhưng **mọi bước** phải là HTTPS tới `github.com`, `objects.githubusercontent.com` hoặc `release-assets.githubusercontent.com` (`FORK_UPDATE_DOWNLOAD_HOSTS`); luôn kiểm chứng chỉ TLS, không cookie, không bộ nhớ đệm;
  * giới hạn 50 MB và 10 phút; ghi ra tệp tạm `<tên>.part` rồi mới đổi tên khi SHA-256 khớp; **không ghi đè** tệp đang có (lưu thành `<tên> (2).zip`...); lệch, lỗi hay hủy thì xóa tệp tạm;
  * tệp lưu được gắn *Mark of the Web* (`Zone.Identifier`) như khi tải bằng trình duyệt, để Windows SmartScreen vẫn kiểm chương trình giải nén từ gói;
  * bản sau 26.12.0101 **cài tại chỗ rồi tự mở lại**, chỉ khi người dùng đã bấm Có: băm lại gói khi đang giữ khoá ghi, giải nén bằng `tar.exe` của Windows (đường dẫn tuyệt đối), kiểm phiên bản và kiến trúc của exe, từ chối gói có tệp thuộc dữ liệu người dùng, thay từng tệp có bản lùi; lỗi ở bước nào cũng trả lại bản cũ, mất điện giữa chừng thì lần mở sau tự khôi phục. Bản cài qua Scoop/winget: không tự thay tệp;
  * không cài tại chỗ được (thư mục không ghi được, thiếu `tar.exe`), và ở bản 26.12.0101 trở về trước: gói đã kiểm được lưu vào thư mục Tải về, chương trình không tự chạy gói. Thông tin phiên bản không có SHA-256 hợp lệ, hoặc tải thất bại (lỗi mạng, không ghi được tệp): người dùng được hỏi có mở liên kết trong trình duyệt không (đường cũ). SHA-256 lệch thì **không** mở gì.
  * Kiểm thử: `tests/UpdateSecurityTests.cpp` (logic thuần), `tests/UpdateDownloadTests.cpp` (tải gói phát hành thật trên GitHub: SHA khớp, SHA lệch, không ghi đè, quá kích thước, hủy, chuyển hướng tới máy chủ không được phép) và `tests/UpdateInstallTests.cpp` (cài đè bản thật, gói bị sửa, sai phiên bản, tệp bị khoá, mất điện, hoàn tác, tự mở lại) chạy trong CI; harness fuzz `tests/fuzz/UpdateSecurityFuzz.cpp` kiểm bất biến của bộ lọc tên tệp và so khớp SHA-256.
* Chuỗi phiên bản được kiểm tra định dạng và so sánh theo số.

### 2. Truy cập mạng
* `CCommon::GetURL` chỉ chấp nhận URL `https://`, đặt timeout 15 giây, giới hạn phản hồi 1 MB, không dùng cache và cookie.
* Sau khi theo chuyển hướng (redirect), URL cuối cùng phải là HTTPS và thuộc danh sách máy chủ cho phép (`FORK_TRUSTED_HOSTS` trong `ForkConfig.h`: GitHub, máy chủ tệp của GitHub, `tramon.tsumind.com`); nếu không, dữ liệu bị bỏ.
* Mọi URL ứng dụng dùng chỉ khai báo trong `ForkConfig.h`; `tools/check_urls.py` chạy trong CI chặn `http://`, URL ngoài danh sách cho phép và URL viết thẳng trong mã C++.
* Mọi liên kết mở trang web đi qua danh sách trắng ghim trong mã (`ExternalLink.h`) và hộp thoại xác nhận ([ADR-0003](./docs/adr/0003-du-lieu-o-thiet-bi-go-tai-khoan-pro.md)). Ứng dụng không tra cứu IP công cộng.
* Chương trình **không gửi dữ liệu thống kê/telemetry** nào.

### 3. Nạp DLL và plugin
* Khi khởi động: `SetDllDirectory("")` và `SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_DEFAULT_DIRS)` - loại thư mục hiện hành và biến `PATH` khỏi thứ tự tìm DLL (chống DLL hijacking/preloading).
* Plugin được nạp bằng đường dẫn tuyệt đối với `LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS`.
* **Giới hạn đã biết:** plugin là mã gốc chạy cùng tiến trình và cùng quyền với TsuTramon; chương trình **không** xác minh chữ ký số của plugin. Chỉ cài plugin từ nguồn tin cậy. Nên đặt TrafficMonitor ở thư mục mà người dùng thường không ghi được (ví dụ `C:\Program Files\TsuTramon`) khi chạy bản đầy đủ với quyền Quản trị viên, để tránh phần mềm khác cài plugin trái phép.

### 3b. Đọc tệp skin (`skin.xml`)
*Rủi ro:* skin tải từ nguồn khác chứa XML độc hại (làm ứng dụng dừng, tốn bộ nhớ, giá trị kích thước bất thường).

* Phần phân tích thuần nằm ở [`tsutramon/XmlParsing.h`](./tsutramon/XmlParsing.h) (không phụ thuộc MFC), dùng tinyxml2 11.0.0 (không hỗ trợ DTD/thực thể ngoài, nên không có XXE).
* Giới hạn: tệp tối đa **1 MB** (kiểm kích thước trước khi đọc), tối đa 4096 phần tử, sâu tối đa 16 cấp; tối đa 256 màu/văn bản hiển thị/mục bố cục/ánh xạ plugin, chuỗi tối đa 256 byte (cắt đúng ranh giới UTF-8), tên phông quá 128 byte thì dùng phông mặc định. Vượt giới hạn hoặc sai cú pháp: skin bị bỏ, ứng dụng dùng giao diện mặc định.
* Số đọc từ thuộc tính không tràn (thay `atoi`) và bị kẹp: kích thước 0-4096, tọa độ -4096-4096, chiều cao chữ 0-512, cỡ phông 0-72, màu 0-0xFFFFFF, kiểu căn lề lạ coi là căn trái.
* Thông tin phiên bản (`version_signed.xml`) chỉ được phân tích **sau** khi xác minh chữ ký; hàm tìm nút đơn giản cũng nằm trong `XmlParsing.h` (đã sửa trường hợp thẻ đóng đứng trước thẻ mở).
* Kiểm thử: `tests/XmlParsingTests.cpp` (kể cả mọi `skin.xml` thật trong `tsutramon/skins`, chạy thường và dưới ASan) và harness fuzz `tests/fuzz/SkinXmlFuzz.cpp` (libFuzzer + ASan 120 giây mỗi lần CI, hạt giống là các `skin.xml` thật) kiểm mọi giá trị trả về nằm trong khoảng hợp lệ.

### 4. Gia cố tệp thực thi (cấu hình Release)
Thiết lập tại [`Directory.Build.props`](./Directory.Build.props):

| Cờ | Tác dụng |
|---|---|
| `/sdl`, `/GS` | Kiểm tra bảo mật bổ sung lúc biên dịch, chống tràn bộ đệm stack |
| `/guard:cf` | Control Flow Guard |
| `/DYNAMICBASE`, `/HIGHENTROPYVA` | ASLR (entropy cao trên x64) |
| `/NXCOMPAT` | DEP |
| `/CETCOMPAT` | Tương thích Intel CET Shadow Stack (x86/x64) |

Project C++/CLI `OpenHardwareMonitorApi` không hỗ trợ `/guard:cf` và `/CETCOMPAT` nên được loại trừ khỏi hai cờ này.

### 5. Thành phần bên thứ ba
| Thành phần | Phiên bản | Ghi chú |
|---|---|---|
| LibreHardwareMonitorLib.dll | 0.9.4 (net472) | SHA-256 `a0f2728f1734c236a9d02d9e25a88bc4f8cb7bd1faff1770726beb7af06bf8dc`, trùng khớp gói NuGet chính thức |
| TinyXML-2 | nhúng mã nguồn | Phân tích skin XML |

Khi cập nhật DLL bên thứ ba, chỉ lấy từ nguồn chính thức (NuGet/GitHub Releases của dự án) và ghi lại mã băm vào bảng trên.

<!-- web:bo -->
### 6. Quy trình phát triển
* **CodeQL** quét mã C/C++ mỗi lần push/PR và hằng tuần.
* **Dependabot** theo dõi phiên bản GitHub Actions.
* Workflow CI dùng quyền tối thiểu (`permissions: contents: read`) và ghim action theo phiên bản.
* Khuyến nghị bật cho repo: *Branch protection* cho `main` (yêu cầu PR + CI xanh), *Secret scanning*, *Push protection*, *Private vulnerability reporting*.
<!-- /web:bo -->

## Phạm vi

Ngoài phạm vi: lỗi chỉ tái hiện được khi kẻ tấn công **đã có** quyền Quản trị viên hoặc quyền ghi vào thư mục chương trình; plugin/skin của bên thứ ba; dịch vụ GitHub.
