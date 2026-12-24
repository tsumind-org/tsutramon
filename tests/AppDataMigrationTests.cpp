// Kiểm thử chuyển thư mục dữ liệu (tsutramon/AppDataMigration.h, Phase DL1) trên thư mục tạm thật.
//   cl /nologo /std:c++17 /EHsc /W4 /WX /utf-8 /sdl /I tsutramon tests\AppDataMigrationTests.cpp /Fe:AppDataMigrationTests.exe
//   g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I tsutramon tests/AppDataMigrationTests.cpp
#include "AppDataMigration.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

namespace fs = std::filesystem;
using namespace AppDataMigration;

static int g_checks = 0, g_failed = 0;
#define CHECK(x) do { ++g_checks; if (!(x)) { ++g_failed; std::printf("LOI dong %d: %s\n", __LINE__, #x); } } while (0)

static void Ghi(const fs::path& p, const std::string& s)
{
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << s;
}
static std::string Doc(const fs::path& p)
{
    std::ifstream f(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
}

static const fs::path g_goc = fs::temp_directory_path() / "tsutramon-dl1-test";
static fs::path MoiRoaming()
{
    fs::remove_all(g_goc);
    fs::create_directories(g_goc);
    return g_goc;
}

int main()
{
    const fs::path moi = LegacyNames::kCurrent.appdata_dir;
    {   // Máy mới: tạo thư mục mới, không có gì để chép
        const fs::path r = MoiRoaming();
        CHECK(Resolve(r, false) == r / moi);
        CHECK(fs::is_directory(r / moi) && !fs::exists(r / moi / "config.ini"));
        // Về sau mới có dữ liệu ở chỗ cũ (chạy lại bản cũ): không đè chỗ mới
        Ghi(r / L"tsutramon" / "config.ini", "cu");
        CHECK(Resolve(r, false) == r / moi && !fs::exists(r / moi / "config.ini"));
    }
    {   // Nâng từ bản phát hành cuối (26.12.2403): cấu hình, lịch sử, cấu hình plugin sang đủ; chỗ cũ còn nguyên
        const fs::path r = MoiRoaming(), cu = r / L"tsutramon";
        Ghi(cu / "config.ini", "[config]\r\nx = 1\r\n");
        Ghi(cu / "history_traffic.dat", std::string(200000, 'h'));
        Ghi(cu / "plugins" / "a.ini", "p");
        CHECK(Resolve(r, false) == r / moi);
        CHECK(Doc(r / moi / "config.ini") == "[config]\r\nx = 1\r\n");
        CHECK(Doc(r / moi / "history_traffic.dat") == std::string(200000, 'h'));
        CHECK(Doc(r / moi / "plugins" / "a.ini") == "p");
        CHECK(!fs::exists(r / moi / kPendingConfigFile));
        CHECK(Doc(cu / "config.ini") == "[config]\r\nx = 1\r\n" && fs::exists(cu / "history_traffic.dat"));
        // Lần sau: dữ liệu mới thắng, không chép lại
        Ghi(r / moi / "history_traffic.dat", "moi");
        CHECK(Resolve(r, false) == r / moi);
        CHECK(Doc(r / moi / "history_traffic.dat") == "moi");
        // Xoá config.ini để đặt lại cấu hình (Help.md): lịch sử mới còn, cấu hình cũ không quay về
        fs::remove(r / moi / "config.ini");
        CHECK(Resolve(r, false) == r / moi);
        CHECK(Doc(r / moi / "history_traffic.dat") == "moi");
        CHECK(!fs::exists(r / moi / "config.ini"));
    }
    {   // Chỗ mới có cấu hình mà chưa có dấu: coi là đã xong, đặt dấu
        const fs::path r = MoiRoaming();
        Ghi(r / moi / "config.ini", "m");
        Ghi(r / moi / "history_traffic.dat", "moi");
        Ghi(r / L"tsutramon" / "config.ini", "cu");
        Ghi(r / L"tsutramon" / "history_traffic.dat", "cu");
        CHECK(Resolve(r, false) == r / moi);
        fs::remove(r / moi / "config.ini");
        CHECK(Resolve(r, false) == r / moi);
        CHECK(Doc(r / moi / "history_traffic.dat") == "moi");
    }
    {   // Bản Microsoft Store: máy mới thì ở thư mục gói, không tạo gì trong %AppData%
        const fs::path r = MoiRoaming(), goi = r / "goi";
        CHECK(Resolve(r, false, goi) == goi);
        CHECK(!fs::exists(r / moi));
    }
    {   // Bản Store, máy chỉ có chỗ cũ: chép vào thư mục gói; về sau bản .exe có cấu hình riêng cũng không đổi chỗ
        const fs::path r = MoiRoaming(), goi = r / "goi";
        Ghi(r / L"tsutramon" / "config.ini", "c");
        CHECK(Resolve(r, false, goi) == goi);
        CHECK(Doc(goi / "config.ini") == "c" && !fs::exists(r / moi));
        Ghi(r / moi / "config.ini", "exe");
        CHECK(Resolve(r, false, goi) == goi);
    }
    {   // Bản Store, máy đang dùng bản .exe mới: dùng chung
        const fs::path r = MoiRoaming(), goi = r / "goi";
        Ghi(r / moi / "config.ini", "exe");
        CHECK(Resolve(r, false, goi) == r / moi);
        CHECK(!fs::exists(goi));
    }
    {   // Bản Store dùng chung, người dùng xoá config.ini: vẫn dùng chung, không lấy lại lịch sử ở chỗ cũ
        const fs::path r = MoiRoaming(), goi = r / "goi";
        Ghi(r / L"tsutramon" / "config.ini", "cu");
        Ghi(r / L"tsutramon" / "history_traffic.dat", "lich su cu");
        CHECK(Resolve(r, false) == r / moi);
        Ghi(r / moi / "history_traffic.dat", "lich su moi");
        CHECK(Resolve(r, false, goi) == r / moi);
        fs::remove(r / moi / "config.ini");
        CHECK(Resolve(r, false, goi) == r / moi);
        CHECK(Doc(r / moi / "history_traffic.dat") == "lich su moi" && !fs::exists(goi));
    }
    {   // Chỗ chung chỉ có dấu do bản di động đặt: bản Store vẫn chép từ chỗ cũ
        const fs::path r = MoiRoaming(), goi = r / "goi";
        CHECK(Resolve(r, false) == r / moi);
        Ghi(r / L"tsutramon" / "config.ini", "cu");
        CHECK(Resolve(r, false, goi) == goi && Doc(goi / "config.ini") == "cu");
    }
    {   // Bản khác đang chạy: dùng chỗ cũ, chưa tạo gì ở chỗ mới
        const fs::path r = MoiRoaming(), cu = r / L"tsutramon";
        Ghi(cu / "config.ini", "c");
        CHECK(Resolve(r, true) == cu);
        CHECK(!fs::exists(r / moi));
        CHECK(Resolve(r, false) == r / moi);
    }
    {   // Lần trước dừng giữa chừng (chưa có config.ini): chép lại, tệp dở bị thay
        const fs::path r = MoiRoaming(), cu = r / L"tsutramon";
        Ghi(cu / "config.ini", "c");
        Ghi(cu / "history_traffic.dat", "du");
        Ghi(r / moi / "history_traffic.dat", "d");
        Ghi(r / moi / kPendingConfigFile, "do");
        CHECK(Resolve(r, false) == r / moi);
        CHECK(Doc(r / moi / "history_traffic.dat") == "du");
        CHECK(Doc(r / moi / "config.ini") == "c");
        CHECK(!fs::exists(r / moi / kPendingConfigFile));
    }
    {   // Không chép được (chỗ mới bị một tệp chiếm): dùng tiếp chỗ cũ, không mất cấu hình; hết vướng thì chép
        const fs::path r = MoiRoaming(), cu = r / L"tsutramon";
        Ghi(cu / "config.ini", "c");
        Ghi(r / moi, "tep chiem cho");
        CHECK(Resolve(r, false) == cu);
        CHECK(Doc(cu / "config.ini") == "c");
        fs::remove(r / moi);
        CHECK(Resolve(r, false) == r / moi);
    }
    {   // Lỗi ở một tệp: chưa đặt config.ini nên lần sau còn chép lại
        const fs::path r = MoiRoaming(), cu = r / L"tsutramon";
        Ghi(cu / "config.ini", "c");
        Ghi(cu / "history_traffic.dat", "h");
        fs::create_directories(r / moi / "history_traffic.dat" / "x");
        CHECK(Resolve(r, false) == cu);
        CHECK(!fs::exists(r / moi / "config.ini"));
    }
    {   // Thế hệ cũ hơn; nhiều thế hệ thì lấy bản gần nhất
        const fs::path r = MoiRoaming();
        Ghi(r / L"TrafficMonitor" / "config.ini", "1");
        Ghi(r / L"tsudev-trafficmonitor" / "config.ini", "2");
        CHECK(Resolve(r, false) == r / moi);
        CHECK(Doc(r / moi / "config.ini") == "2");
    }
    fs::remove_all(g_goc);
    std::printf("%d phep kiem, %d loi\n", g_checks, g_failed);
    return g_failed == 0 ? 0 : 1;
}
