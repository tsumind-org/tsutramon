// Kiểm thử tự động cho logic thuần di trú tên sản phẩm (tsutramon/LegacyNames.h, ADR-0001 mục 3.4).
// Build và chạy trong CI (build.yml, job "Kiểm thử C++"); chạy tay:
//   cl /nologo /std:c++17 /EHsc /W4 /WX /utf-8 /sdl /I tsudev-trafficmonitor tests\LegacyNamesTests.cpp /Fe:LegacyNamesTests.exe
//   g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I tsutramon tests/LegacyNamesTests.cpp

#include "LegacyNames.h"
#include <iostream>
#include <map>
#include <set>
#include <vector>

using namespace LegacyNames;

static int g_failed = 0;
static int g_passed = 0;

static void Check(bool cond, const char* expr, int line)
{
    if (cond)
    {
        g_passed++;
    }
    else
    {
        g_failed++;
        std::cerr << "THAT BAI (dong " << line << "): " << expr << "\n";
    }
}
#define CHECK(x) Check((x), #x, __LINE__)

// Hệ thống giả: tập tệp tồn tại và ProductName của từng exe.
struct FakeSystem
{
    std::set<std::wstring> files;
    std::map<std::wstring, std::wstring> products;
    auto Exists() const { return [this](const std::wstring& p) { return files.count(p) > 0; }; }
    auto Product() const
    {
        return [this](const std::wstring& p) {
            auto it = products.find(p);
            return it == products.end() ? std::wstring() : it->second;
        };
    }
};

static void TestBangTen()
{
    // Tên hiện tại đúng ADR-0001 mục 3.4.
    CHECK(std::wstring(kCurrent.run_value) == L"TsuTramon");
    CHECK(std::wstring(kCurrent.appdata_dir) == L"TsuMIND\\TsuTramon");     // INSTALL_LOCATIONS.md mục 2
    CHECK(std::wstring(kCurrent.exe_name) == L"TsuTramon.exe");
    CHECK(std::wstring(kCurrent.product_name) == L"TsuTramon");
    CHECK(std::wstring(kCurrent.task_folder) == L"\\TsuTramon");
    // Đủ hai thế hệ cũ, mới nhất trước.
    CHECK(kLegacyCount == 2);
    CHECK(std::wstring(kLegacyGenerations[0].appdata_dir) == L"tsudev-trafficmonitor");
    CHECK(std::wstring(kLegacyGenerations[1].appdata_dir) == L"TrafficMonitor");
    // Cùng một loại định danh không trùng giữa các thế hệ (không thế hệ nào tự chặn/xoá chính mình).
    auto unique = [](const wchar_t* Generation::*field) {
        std::set<std::wstring> seen{ kCurrent.*field };
        for (const auto& g : kLegacyGenerations)
            seen.insert(g.*field);
        return seen.size() == kLegacyCount + 1;
    };
    CHECK(unique(&Generation::run_value));
    CHECK(unique(&Generation::mutex_release));
    CHECK(unique(&Generation::mutex_debug));
    CHECK(unique(&Generation::window_class));
    CHECK(unique(&Generation::product_name));
    for (const auto& g : kLegacyGenerations)
    {
        CHECK(!EqualsNoCase(g.appdata_dir, kCurrent.appdata_dir));
        CHECK(!EqualsNoCase(g.task_folder, kCurrent.task_folder));
        CHECK(!EqualsNoCase(g.exe_name, kCurrent.exe_name));
    }
    // Mutex/lớp cửa sổ của bản đã phát hành giữ đúng chuỗi cũ (đổi là mất khả năng chặn chạy song song).
    CHECK(std::wstring(kLegacyGenerations[0].mutex_release) == L"tsudev-trafficmonitor-1419J3XLKL1w8OZc");
    CHECK(std::wstring(kLegacyGenerations[0].window_class) == L"tsudev-trafficmonitor_r7XZaS4p");
    CHECK(std::wstring(kLegacyGenerations[1].mutex_release) == L"TrafficMonitor-1419J3XLKL1w8OZc");
    CHECK(std::wstring(kLegacyGenerations[1].window_class) == L"TrafficMonitor_r7XZaS4p");
}

static void TestTachDuongDan()
{
    CHECK(ExtractExePath(L"\"C:\\A B\\x.exe\"") == L"C:\\A B\\x.exe");
    CHECK(ExtractExePath(L"C:\\A\\x.exe") == L"C:\\A\\x.exe");
    CHECK(ExtractExePath(L"  \"C:\\A\\x.exe\"  ") == L"C:\\A\\x.exe");
    CHECK(ExtractExePath(L"\"C:\\A B\\x.exe\" -hide") == L"C:\\A B\\x.exe");
    CHECK(ExtractExePath(L"\"C:\\A\\x.exe") == L"C:\\A\\x.exe");    // thiếu ngoặc đóng
    CHECK(ExtractExePath(L"") == L"");
    CHECK(ExtractExePath(L"   ") == L"");
    CHECK(ExtractExePath(L"\"\"") == L"");
    CHECK(DirectoryOf(L"C:\\A\\x.exe") == L"C:\\A\\");
    CHECK(DirectoryOf(L"C:/A/x.exe") == L"C:/A/");
    CHECK(DirectoryOf(L"x.exe") == L"");
    CHECK(EqualsNoCase(L"C:\\Users\\An\\", L"c:\\users\\AN\\"));
    CHECK(!EqualsNoCase(L"C:\\a", L"C:\\b"));
    CHECK(!EqualsNoCase(L"C:\\a", L"C:\\a\\"));
}

static void TestTenSanPham()
{
    CHECK(IsOwnProductName(L"TsuTramon"));
    CHECK(IsOwnProductName(L"Tsu Tramon"));             // 26.11.2401 - 26.11.2502
    CHECK(IsOwnProductName(L"tsudev-trafficmonitor"));
    CHECK(IsOwnProductName(L"TrafficMonitor-VN"));
    CHECK(!IsOwnProductName(L"TrafficMonitor"));        // dự án gốc
    CHECK(!IsOwnProductName(L"trafficmonitor-vn"));     // phân biệt hoa thường
    CHECK(!IsOwnProductName(L""));
}

static void TestMucTuKhoiDong()
{
    const std::wstring module_dir = L"C:\\Apps\\TsuTramon\\";
    FakeSystem sys;
    sys.files = { L"C:\\Apps\\TsuTramon\\tsudev-trafficmonitor.exe", L"C:\\Old\\tsudev-trafficmonitor.exe",
                  L"C:\\Old\\TrafficMonitor.exe", L"C:\\Goc\\TrafficMonitor.exe", L"C:\\Khac\\x.exe" };
    sys.products = { { L"C:\\Old\\tsudev-trafficmonitor.exe", L"tsudev-trafficmonitor" },
                     { L"C:\\Old\\TrafficMonitor.exe", L"TrafficMonitor-VN" },
                     { L"C:\\Goc\\TrafficMonitor.exe", L"TrafficMonitor" } };
    auto own = [&](const std::wstring& cmd) { return IsOwnAutoRunTarget(cmd, module_dir, sys.Exists(), sys.Product()); };

    // Bản 1202 ở thư mục khác: nhận qua ProductName.
    CHECK(own(L"\"C:\\Old\\tsudev-trafficmonitor.exe\""));
    // Bản trước 1201 (TrafficMonitor-VN).
    CHECK(own(L"\"C:\\Old\\TrafficMonitor.exe\""));
    // Giải nén đè vào cùng thư mục: nhận theo thư mục (không phân biệt hoa thường).
    CHECK(own(L"\"c:\\apps\\tsutramon\\tsudev-trafficmonitor.exe\""));
    // exe đã bị xoá: mục mồ côi, nhận.
    CHECK(own(L"\"C:\\DaXoa\\tsudev-trafficmonitor.exe\""));
    // Dự án gốc TrafficMonitor còn cài: KHÔNG đụng.
    CHECK(!own(L"\"C:\\Goc\\TrafficMonitor.exe\""));
    // exe lạ không đọc được ProductName: KHÔNG đụng.
    CHECK(!own(L"\"C:\\Khac\\x.exe\""));
    // Lệnh rỗng: KHÔNG đụng.
    CHECK(!own(L""));
    CHECK(!own(L"\"\""));
    // module_dir rỗng (không xác định được) không được khớp mọi đường dẫn không có thư mục.
    FakeSystem sys2;
    sys2.files = { L"x.exe" };
    CHECK(!IsOwnAutoRunTarget(L"x.exe", L"", sys2.Exists(), sys2.Product()));
}

static void TestNguonDiTru()
{
    auto choose = [](std::set<std::wstring> have) {
        return ChooseAppDataMigrationSource([&](const std::wstring& d) { return have.count(d) > 0; });
    };
    // Máy mới, chưa có gì: không chép.
    CHECK(choose({}) == -1);
    // Đã có thư mục mới: không chép, kể cả khi còn thư mục cũ.
    CHECK(choose({ L"TsuMIND\\TsuTramon" }) == -1);
    CHECK(choose({ L"TsuMIND\\TsuTramon", L"tsutramon", L"tsudev-trafficmonitor", L"TrafficMonitor" }) == -1);
    // Nâng từ 26.11.2401 - 26.12.2403, kể cả khi còn thư mục của bản cũ hơn.
    CHECK(choose({ L"tsutramon" }) == 0);
    CHECK(choose({ L"tsutramon", L"tsudev-trafficmonitor", L"TrafficMonitor" }) == 0);
    // Nâng từ 1201/1202.
    CHECK(choose({ L"tsudev-trafficmonitor" }) == 1);
    // Nâng thẳng từ bản trước 1201.
    CHECK(choose({ L"TrafficMonitor" }) == 2);
    // Cả hai thế hệ cũ: lấy bản mới nhất (1202 đã chép từ TrafficMonitor và có lịch sử mới hơn).
    CHECK(choose({ L"tsudev-trafficmonitor", L"TrafficMonitor" }) == 1);
    // Hàm hỏi đúng thứ tự: thư mục mới trước, dừng ở thế hệ cũ đầu tiên có cấu hình.
    std::vector<std::wstring> asked;
    int r = ChooseAppDataMigrationSource([&](const std::wstring& d) { asked.push_back(d); return d == L"tsudev-trafficmonitor"; });
    CHECK(r == 1);
    CHECK(asked.size() == 3);
    CHECK(asked.size() == 3 && asked[0] == L"TsuMIND\\TsuTramon" && asked[1] == L"tsutramon" && asked[2] == L"tsudev-trafficmonitor");
}

// TM7: skin "tsudev_*" -> "tsumind_*"; SK1: mọi skin đi kèm -> "<NN>_<TênMôTả>_<Sang|Toi>"; tên khác (skin người dùng)
// giữ nguyên. Mọi tên cũ của cả hai lần đổi đi thẳng tới tên cuối.
static bool EndsWith(const std::wstring& s, const std::wstring& tail)
{
    return s.size() >= tail.size() && s.compare(s.size() - tail.size(), tail.size(), tail) == 0;
}

static void TestDoiTenSkin()
{
    CHECK(MigrateSkinName(L"0_tsudev_Cu") == L"01_CuTsuMIND_Sang");     // bản <= 26.11.2502
    CHECK(MigrateSkinName(L"0_tsumind_Cu") == L"01_CuTsuMIND_Sang");    // bản 26.12.0101
    CHECK(MigrateSkinName(L"tsudev_DoThi_Sang") == L"04_DoThi_Sang");
    CHECK(MigrateSkinName(L"tsumind_DoThi_Toi") == L"05_DoThi_Toi");
    CHECK(MigrateSkinName(L"tsudev_Logo") == L"02_LogoTsuTramon_Toi");
    CHECK(MigrateSkinName(L"tsumind_VongMang") == L"03_VongMang_Toi");
    CHECK(MigrateSkinName(L"GiaoDien10_Doc") == L"07_GonDoc_Sang");
    CHECK(MigrateSkinName(L"GiaoDien10") == L"06_GonNgang_Sang");       // không nhầm tiền tố với GiaoDien10_Doc
    CHECK(MigrateSkinName(L"GiaoDien03") == L"09_HoDem_Toi");
    CHECK(MigrateSkinName(L"TSUDEV_LOGO") == L"02_LogoTsuTramon_Toi");   // đường dẫn Windows không phân biệt hoa/thường
    CHECK(MigrateSkinName(L"giaodien11") == L"08_OMau_Toi");
    CHECK(MigrateSkinName(L"02_LogoTsuTramon_Toi") == L"02_LogoTsuTramon_Toi");   // đã là tên mới: chạy lại an toàn
    CHECK(MigrateSkinName(kDefaultSkin) == kDefaultSkin);
    CHECK(MigrateSkinName(L"xxx1") == L"xxx1");
    CHECK(MigrateSkinName(L"tsudev_Khac") == L"tsudev_Khac");           // skin người dùng tự đặt tên: không đụng
    CHECK(MigrateSkinName(L"GiaoDien12") == L"GiaoDien12");
    CHECK(MigrateSkinName(L"0_MacDinh") == L"0_MacDinh");               // skin đã gỡ: không đổi sang skin khác
    CHECK(MigrateSkinName(L"") == L"");
    CHECK(IsRenamedSkin(L"tsudev_DoThi_Toi"));
    CHECK(IsRenamedSkin(L"tsumind_DoThi_Toi"));
    CHECK(!IsRenamedSkin(L"05_DoThi_Toi"));
    CHECK(!IsRenamedSkin(L"0_default_"));
    // Tên cũ không trùng nhau; không tên mới nào lại là tên cũ (không chuỗi đổi tên); mọi tên mới theo mẫu
    // "<2 chữ số>_<...>_<Sang|Toi>" và skin mặc định là tên mới nhỏ nhất (đứng đầu danh sách thư mục).
    std::set<std::wstring> new_names;
    for (const auto& a : kSkinRenames)
    {
        const std::wstring n = a.new_name;
        new_names.insert(n);
        CHECK(MigrateSkinName(n) == n);
        CHECK(n.size() > 3 && n[0] >= L'0' && n[0] <= L'9' && n[1] >= L'0' && n[1] <= L'9' && n[2] == L'_');
        CHECK(EndsWith(n, L"_Sang") || EndsWith(n, L"_Toi"));
        CHECK(n >= std::wstring(kDefaultSkin));
        for (const auto& b : kSkinRenames)
            CHECK(&a == &b || !EqualsNoCase(a.old_name, b.old_name));
    }
    CHECK(new_names.size() == 13);
    std::set<std::wstring> prefixes;
    for (const auto& n : new_names)
        prefixes.insert(n.substr(0, 2));
    CHECK(prefixes.size() == new_names.size());                          // mỗi skin một số thứ tự
}

// SK1: dọn thư mục skin cũ còn sót sau khi giải nén bản mới đè bản cũ.
static void TestDonThuMucSkinCu()
{
    const std::vector<std::wstring> goc{ L"skin.ini", L"background.bmp", L"background_l.bmp" };
    const std::vector<std::wstring> khong_chon{ L"05_DoThi_Toi", L"", L"" };
    auto co = [](const std::wstring&) { return true; };
    auto khong = [](const std::wstring&) { return false; };
    CHECK(ShouldRemoveObsoleteSkinFolder(L"GiaoDien03", goc, false, khong_chon, co));
    CHECK(ShouldRemoveObsoleteSkinFolder(L"tsudev_Logo", std::vector<std::wstring>{ L"skin.ini", L"background.png",
        L"background_l.png", L"Thumbs.db" }, false, khong_chon, co));
    // Skin đã gỡ khỏi bản phát hành: KHÔNG xoá (không có bản thay thế).
    CHECK(!ShouldRemoveObsoleteSkinFolder(L"0_MacDinh", goc, false, khong_chon, co));
    CHECK(!ShouldRemoveObsoleteSkinFolder(L"GiaoDien01", goc, false, khong_chon, co));
    // Tên mới CHƯA có trên đĩa (giải nén dở, bản cũ chạy lại): giữ.
    CHECK(!ShouldRemoveObsoleteSkinFolder(L"GiaoDien03", goc, false, khong_chon, khong));
    // Đang chọn (rào chắn phụ: tên đang chọn vốn đã được MigrateSkinName trước khi dọn): giữ.
    CHECK(!ShouldRemoveObsoleteSkinFolder(L"GiaoDien03", goc, false, std::vector<std::wstring>{ L"giaodien03" }, co));
    CHECK(!ShouldRemoveObsoleteSkinFolder(L"GiaoDien03", goc, false, std::vector<std::wstring>{ L"", L"GiaoDien03" }, co));
    // Người dùng thêm tệp/thư mục con: giữ.
    CHECK(!ShouldRemoveObsoleteSkinFolder(L"GiaoDien03", std::vector<std::wstring>{ L"skin.ini", L"anh-cua-toi.png" },
        false, khong_chon, co));
    CHECK(!ShouldRemoveObsoleteSkinFolder(L"GiaoDien03", goc, true, khong_chon, co));
    // Skin người dùng, skin tên mới: không bao giờ xoá.
    CHECK(!ShouldRemoveObsoleteSkinFolder(L"SkinCuaToi", goc, false, khong_chon, co));
    CHECK(!ShouldRemoveObsoleteSkinFolder(L"09_HoDem_Toi", goc, false, khong_chon, co));
    CHECK(!ShouldRemoveObsoleteSkinFolder(kDefaultSkin, goc, false, khong_chon, co));
    // Thư mục rỗng của skin cũ: xoá.
    CHECK(ShouldRemoveObsoleteSkinFolder(L"GiaoDien09", std::vector<std::wstring>{}, false, khong_chon, co));
    // Lớp gọi được hỏi đúng tên mới.
    std::wstring hoi;
    ShouldRemoveObsoleteSkinFolder(L"tsumind_Logo", goc, false, khong_chon, [&](const std::wstring& n) { hoi = n; return true; });
    CHECK(hoi == L"02_LogoTsuTramon_Toi");
    // Nhiều mục cấu hình tên cũ cùng trỏ một tên mới: tên cũ mới hơn (tsumind_*) xếp sau tsudev_* nên thắng.
    CHECK(SkinRenameRank(L"tsumind_Logo") > SkinRenameRank(L"tsudev_Logo"));
    CHECK(SkinRenameRank(L"0_tsumind_Cu") > SkinRenameRank(L"0_tsudev_Cu"));
    CHECK(SkinRenameRank(L"TSUMIND_DOTHI_TOI") > SkinRenameRank(L"tsudev_DoThi_Toi"));
    CHECK(SkinRenameRank(L"02_LogoTsuTramon_Toi") == -1);
    CHECK(SkinRenameRank(L"SkinCuaToi") == -1);
}

int main()
{
    TestBangTen();
    TestTachDuongDan();
    TestTenSanPham();
    TestMucTuKhoiDong();
    TestNguonDiTru();
    TestDoiTenSkin();
    TestDonThuMucSkinCu();
    std::cout << "LegacyNamesTests: " << g_passed << " dat, " << g_failed << " that bai\n";
    return g_failed == 0 ? 0 : 1;
}
