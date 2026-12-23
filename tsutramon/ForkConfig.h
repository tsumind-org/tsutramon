#pragma once
////////////////////////////////////////////////////////////////////////////////////////////////////
// ForkConfig.h - Cấu hình tập trung cho bản Việt hóa tsutramon
//
// Mọi URL, tên repo và giá trị mặc định riêng của bản Việt hóa được khai báo tại đây,
// để khi cần đổi repo/tổ chức chỉ phải sửa một chỗ duy nhất.
//
// Giấy phép: "Anti 996" License - xem tệp LICENSE ở thư mục gốc.
////////////////////////////////////////////////////////////////////////////////////////////////////

// Repo GitHub của bản Việt hóa: tsumind-org/tsutramon (TMNC-EXCEPTION: tên cũ tsudev-trafficmonitor, đổi 24/11/2026 - ADR-0001; tên cũ còn chuyển hướng)
#define FORK_GITHUB_OWNER           L"tsumind-org"
#define FORK_GITHUB_REPO            L"tsutramon"
#define FORK_GITHUB_BRANCH          L"main"
#define FORK_REPO_URL               L"https://github.com/tsumind-org/tsutramon"

// Tệp thông tin phiên bản dùng để kiểm tra cập nhật (định dạng XML, xem version_utf8.info)

// Tiền tố bắt buộc của mọi liên kết tải bản cập nhật.
// Bản cập nhật chỉ được chấp nhận khi liên kết tải trỏ đúng vào trang Releases của repo này,
// nhằm ngăn tệp thông tin phiên bản bị giả mạo chuyển hướng người dùng tới tệp độc hại.
#define FORK_RELEASE_DOWNLOAD_PREFIX L"https://github.com/tsudev-tsudev/tsudev-trafficmonitor/releases/download/"   // TMNC-EXCEPTION: tiền tố bản <= 26.11.1202 tin, giữ mãi (ADR-0001 3.1)
// Repo chuyển sang Organization (11/2026, tên org cũ - TMNC-EXCEPTION); GitHub chuyển hướng URL cũ sang repo mới.
// Chấp nhận cả hai tiền tố. release.yml vẫn ghi liên kết theo owner cũ (tsudev-tsudev, TMNC-EXCEPTION) vào version_signed.xml
// để các bản đã cài (chỉ tin tiền tố cũ) vẫn cập nhật được. KHÔNG tạo lại repo tên cũ dưới tài khoản cũ (TMNC-EXCEPTION):
// GitHub sẽ bỏ chuyển hướng và mọi bản đã cài mất kênh cập nhật.
#define FORK_RELEASE_DOWNLOAD_PREFIX_ORG L"https://github.com/tsudev-org/tsudev-trafficmonitor/releases/download/"   // TMNC-EXCEPTION: tên org/repo cũ, còn chuyển hướng
//Tên repo sau khi đổi thành tsutramon (ADR-0001 mục 3.1, 3.8), org đổi tên thành tsumind-org 30/11/2026 (D-18):
//bản 26.11.2401-26.11.2502 tin tiền tố org cũ + tsutramon, bản sau tin tsumind-org/tsutramon. Tiền tố này để manifest sau
//này có thể trỏ thẳng tên mới. Manifest vẫn PHẢI ghi tiền tố FORK_RELEASE_DOWNLOAD_PREFIX cho bản <= 26.11.1202.
#define FORK_RELEASE_DOWNLOAD_PREFIX_NEW L"https://github.com/tsumind-org/tsutramon/releases/download/"

// Thông tin phiên bản CÓ CHỮ KÝ (từ V1.88-vn): release.yml tạo version_signed.xml (phiên bản, liên kết tải,
// SHA-256 từng gói) và ký bằng ECDSA P-256/SHA-256; khóa bí mật chỉ nằm trong secret UPDATE_SIGNING_KEY
// của environment "release". Ứng dụng chỉ tin thông tin phiên bản khi chữ ký hợp lệ với khóa công khai dưới đây.
// "releases/latest/download" luôn trỏ bản phát hành mới nhất (không tính bản thử nghiệm).
// Từ 26.11.2501 trỏ thẳng tên repo mới (ADR-0001 mục 3.1); bản đã cài vẫn gọi tên cũ, chạy nhờ chuyển hướng của GitHub.
#define FORK_SIGNED_VERSION_URL     L"https://github.com/tsumind-org/tsutramon/releases/latest/download/version_signed.xml"
#define FORK_SIGNED_VERSION_SIG_URL L"https://github.com/tsumind-org/tsutramon/releases/latest/download/version_signed.xml.sig"
// Khóa công khai ECDSA P-256 (X||Y, 64 byte, dạng hex); bản PEM: tools/keys/update_signing_pub.pem
#define FORK_UPDATE_PUBLIC_KEY_HEX  "d8725c096fbcac2420427ef8b8d40dee09bd75ea0edd33cf6cbdee96d4f69752045a880fdebdcc42076b01b2d8acb82ab65457807fadc241a6802774e561c685"

// Máy chủ được phép trả dữ liệu cho GetURL sau khi theo chuyển hướng (redirect).
// URL cuối cùng phải là HTTPS và có host nằm trong danh sách này, phân tách bằng dấu "|".
#define FORK_TRUSTED_HOSTS          L"github.com|objects.githubusercontent.com|release-assets.githubusercontent.com|tramon.tsumind.com|tramon.tsudev.com|trafficmonitor.tsudev.com"   // TMNC-EXCEPTION: host cũ giữ tới TM11
// Máy chủ được phép ở MỌI bước chuyển hướng khi ứng dụng tự tải gói cập nhật (CUpdateHelper::DownloadPackage).
// Hẹp hơn FORK_TRUSTED_HOSTS: chỉ trang Releases của GitHub và máy chủ lưu tệp đính kèm của GitHub.
#define FORK_UPDATE_DOWNLOAD_HOSTS  L"github.com|objects.githubusercontent.com|release-assets.githubusercontent.com"

// Các trang tài liệu (website tramon.tsumind.com, sinh từ các tệp .md trong repo;
// bản .md trên GitHub vẫn giữ làm dự phòng). Ngôn ngữ khác tiếng Việt dùng tài liệu tiếng Anh (*_EN_URL) trên GitHub,
// chọn qua CTsuTramonApp::DocUrl().
#define FORK_HELP_URL               L"https://tramon.tsumind.com/huong-dan/hoi-dap/"
#define FORK_HELP_EN_URL            L"https://github.com/tsumind-org/tsutramon/blob/main/Help_en-us.md"
#define FORK_UPDATE_LOG_URL         L"https://tramon.tsumind.com/nhat-ky/"
#define FORK_UPDATE_LOG_EN_URL      L"https://github.com/tsumind-org/tsutramon/blob/main/UpdateLog/update_log_en-us.md"
#define FORK_WIKI_URL               L"https://tramon.tsumind.com/huong-dan/"
#define FORK_WIKI_EN_URL            L"https://github.com/tsumind-org/tsutramon/blob/main/README_en-us.md"
#define FORK_SKIN_TUTORIAL_URL      L"https://tramon.tsumind.com/huong-dan/tu-lam-giao-dien/"
#define FORK_SKIN_TUTORIAL_EN_URL   L"https://github.com/tsumind-org/tsutramon/blob/main/SkinTutorial_en-us.md"
#define FORK_SKIN_DOWNLOAD_URL      L"https://tramon.tsumind.com/huong-dan/kho-giao-dien/"
#define FORK_SKIN_DOWNLOAD_EN_URL   L"https://github.com/tsumind-org/tsutramon/blob/main/SkinGallery_en-us.md"
#define FORK_PLUGIN_DOWNLOAD_URL    L"https://tramon.tsumind.com/huong-dan/plugin/"
#define FORK_PLUGIN_DOWNLOAD_EN_URL L"https://github.com/tsumind-org/tsutramon/blob/main/Plugin_en-us.md"
#define FORK_PLUGIN_DEV_GUIDE_URL   L"https://tramon.tsumind.com/huong-dan/phat-trien-plugin/"
#define FORK_PLUGIN_DEV_GUIDE_EN_URL L"https://github.com/tsumind-org/tsutramon/blob/main/PluginDev_en-us.md"

// Hệ sinh thái TsuMIND (ECOSYSTEM_IDENTITY mục 2.3: hộp thoại Giới thiệu có liên kết tới tsumind.com)
#define TSUMIND_HOME_URL            L"https://tsumind.com"
// Ủng hộ: chỉ trang của hệ sinh thái nhận tiền (PRODUCT_POLICY 3.7.5, phiếu PRO3) - ứng dụng chỉ mở trang, không nhúng
// thông tin chuyển khoản. Bản <= 26.11.2502 mở tramon.tsumind.com/ung-ho/, trang đó nay chỉ dẫn sang đây.
#define TSUTRAMON_DONATE_URL        L"https://tsumind.com/ung-ho?app=tsutramon"
#define FORK_PRODUCT_URL            L"https://tramon.tsumind.com"
#define FORK_DOWNLOAD_PAGE_URL      L"https://tramon.tsumind.com/tai-ve/"

// Ghi công thư viện bên thứ ba (hộp thoại Giới thiệu)
#define THIRD_PARTY_LIBREHARDWAREMONITOR_URL L"https://github.com/LibreHardwareMonitor/LibreHardwareMonitor"
#define THIRD_PARTY_TINYXML2_URL    L"https://github.com/leethomason/tinyxml2"

// Ngôn ngữ mặc định khi chưa có cấu hình (lần chạy đầu tiên).
// Định dạng: "<BCP-47>|<DISPLAY_NAME>|<TRANSLATOR>" - phải khớp với phần [general] của language\Vietnamese.ini
#define DEFAULT_LANGUAGE_CONFIG     L"vi-VN|Tiếng Việt|TsuMIND"
