#pragma once
// Định danh theo từng thế hệ tên của sản phẩm và logic thuần chọn nguồn di trú (ADR-0001 mục 3.4).
// KHÔNG phụ thuộc MFC/Win32 để kiểm thử được trên mọi nền tảng (tests/LegacyNamesTests.cpp, job "Kiểm thử C++").
//
// Thế hệ tên:
//   1. TrafficMonitor-VN (trước 26.11.1201): Run "TrafficMonitor", %AppData%\TrafficMonitor, tác vụ \TrafficMonitor
//   2. tsudev-trafficmonitor (26.11.1201 - 26.11.1202): Run/%AppData%/tác vụ "tsudev-trafficmonitor"
//   3. Tsu Tramon (26.11.2401 - 26.11.2502): như thế hệ 4, chỉ khác ProductName "Tsu Tramon" (kLegacyProductNames)
//   4. TsuTramon (hiện tại, TM7 đổi tên TsuDEV -> TsuMIND): Run "TsuTramon", %AppData%\TsuMIND\TsuTramon (tới 26.12.2403:
//      %AppData%\tsutramon, kLegacyAppDataDirs), tác vụ \TsuTramon,
//      exe TsuTramon.exe; skin "tsudev_*" đổi thành "tsumind_*", SK1 chuẩn hoá mọi skin đi kèm (kSkinRenames)
// Thêm thế hệ mới: đẩy thế hệ hiện tại vào ĐẦU kLegacyGenerations (mới nhất trước), rồi sửa kCurrent.

#include <cstddef>
#include <string>

namespace LegacyNames
{
    struct Generation
    {
        const wchar_t* run_value;       // tên giá trị trong HKCU\Software\Microsoft\Windows\CurrentVersion\Run
        const wchar_t* appdata_dir;     // thư mục con trong %AppData% (Roaming)
        const wchar_t* task_folder;     // thư mục tác vụ tự khởi động trong Task Scheduler
        const wchar_t* mutex_release;   // mutex chặn chạy nhiều thực thể (bản Release)
        const wchar_t* mutex_debug;     // mutex của bản Debug
        const wchar_t* window_class;    // lớp cửa sổ chính
        const wchar_t* product_name;    // ProductName trong thông tin phiên bản của exe
        const wchar_t* exe_name;        // tên tệp exe
    };

    inline constexpr Generation kCurrent{
        L"TsuTramon", L"TsuMIND\\TsuTramon", L"\\TsuTramon",
        L"TsuTramon-1419J3XLKL1w8OZc", L"TsuTramon-e8Ahk24HP6JC8hDy",
        L"TsuTramon_r7XZaS4p", L"TsuTramon", L"TsuTramon.exe" };

    // Mới nhất trước: khi nhiều thế hệ cùng có dữ liệu thì lấy dữ liệu của bản gần nhất.
    inline constexpr Generation kLegacyGenerations[] = {
        { L"tsudev-trafficmonitor", L"tsudev-trafficmonitor", L"\\tsudev-trafficmonitor",
          L"tsudev-trafficmonitor-1419J3XLKL1w8OZc", L"tsudev-trafficmonitor-e8Ahk24HP6JC8hDy",
          L"tsudev-trafficmonitor_r7XZaS4p", L"tsudev-trafficmonitor", L"tsudev-trafficmonitor.exe" },
        { L"TrafficMonitor", L"TrafficMonitor", L"\\TrafficMonitor",
          L"TrafficMonitor-1419J3XLKL1w8OZc", L"TrafficMonitor-e8Ahk24HP6JC8hDy",
          L"TrafficMonitor_r7XZaS4p", L"TrafficMonitor-VN", L"TrafficMonitor.exe" },
    };
    inline constexpr std::size_t kLegacyCount = sizeof(kLegacyGenerations) / sizeof(kLegacyGenerations[0]);

    // Thư mục dữ liệu cũ trong %AppData%, mới nhất trước. Dài hơn kLegacyGenerations vì chỗ này đổi mà các định danh khác giữ nguyên.
    inline constexpr const wchar_t* kLegacyAppDataDirs[] = { L"tsutramon", L"tsudev-trafficmonitor", L"TrafficMonitor" };
    inline constexpr std::size_t kLegacyAppDataCount = sizeof(kLegacyAppDataDirs) / sizeof(kLegacyAppDataDirs[0]);

    // ProductName cũ chỉ khác ProductName (các định danh khác trùng thế hệ hiện tại nên không thành một Generation).
    inline constexpr const wchar_t* kLegacyProductNames[] = { L"Tsu Tramon" };

    // Skin đi kèm đổi tên (tên thư mục là khoá cấu hình: [config] skin_selected, [skins] skin_name_*_mode, mục
    // [skin_<tên>]). TM7: "tsudev_*" -> "tsumind_*". SK1 (10/12/2026): chuẩn hoá MỌI skin đi kèm thành
    // "<NN>_<TênMôTả>_<Sang|Toi>" (NN = thứ tự trong danh sách, skin mặc định đứng đầu; Sang/Toi = nền sáng/tối).
    // Mọi tên cũ trỏ THẲNG tới tên cuối (không chuỗi đổi tên). Bản mới đọc tên cũ rồi ghi tên mới; mục
    // [skin_<tên cũ>] giữ lại tới TM11 để hạ cấp không mất cài đặt. TMNC-EXCEPTION: tên cũ để di trú.
    struct SkinRename
    {
        const wchar_t* old_name;
        const wchar_t* new_name;
    };
    inline constexpr const wchar_t* kDefaultSkin = L"01_CuTsuMIND_Sang";
    inline constexpr SkinRename kSkinRenames[] = {
        { L"0_tsudev_Cu", L"01_CuTsuMIND_Sang" },
        { L"0_tsumind_Cu", L"01_CuTsuMIND_Sang" },
        { L"tsudev_Logo", L"02_LogoTsuTramon_Toi" },
        { L"tsumind_Logo", L"02_LogoTsuTramon_Toi" },
        { L"tsudev_VongMang", L"03_VongMang_Toi" },
        { L"tsumind_VongMang", L"03_VongMang_Toi" },
        { L"tsudev_DoThi_Sang", L"04_DoThi_Sang" },
        { L"tsumind_DoThi_Sang", L"04_DoThi_Sang" },
        { L"tsudev_DoThi_Toi", L"05_DoThi_Toi" },
        { L"tsumind_DoThi_Toi", L"05_DoThi_Toi" },
        { L"GiaoDien10", L"06_GonNgang_Sang" },
        { L"GiaoDien10_Doc", L"07_GonDoc_Sang" },
        { L"GiaoDien11", L"08_OMau_Toi" },
        { L"GiaoDien03", L"09_HoDem_Toi" },
        { L"GiaoDien05", L"10_HoaDao_Sang" },
        { L"GiaoDien06", L"11_VuTru_Toi" },
        { L"GiaoDien08", L"12_MeoDen_Toi" },
        { L"GiaoDien09", L"13_DongCo_Sang" },
    };

    // Tệp do bản phát hành đặt vào thư mục skin (và tệp Windows tự sinh). Thư mục skin cũ chỉ được dọn khi KHÔNG có
    // tệp nào khác - người dùng tự thêm/sửa gì vào đó thì giữ nguyên.
    inline constexpr const wchar_t* kBundledSkinFiles[] = {
        L"skin.ini", L"skin.xml", L"background.bmp", L"background_l.bmp", L"background.png", L"background_l.png",
        L"Thumbs.db", L"desktop.ini",
    };

    // So sánh không phân biệt hoa thường (chỉ chữ ASCII, đủ cho đường dẫn so với chính nó và tên sản phẩm).
    inline bool EqualsNoCase(const std::wstring& a, const std::wstring& b)
    {
        if (a.size() != b.size())
            return false;
        for (std::size_t i = 0; i < a.size(); i++)
        {
            wchar_t x = a[i], y = b[i];
            if (x >= L'A' && x <= L'Z') x = static_cast<wchar_t>(x - L'A' + L'a');
            if (y >= L'A' && y <= L'Z') y = static_cast<wchar_t>(y - L'A' + L'a');
            if (x != y)
                return false;
        }
        return true;
    }

    // Lấy đường dẫn exe từ lệnh lưu trong Run/tác vụ: bỏ khoảng trắng hai đầu và một cặp ngoặc kép bao ngoài.
    // Lệnh có tham số sau dấu ngoặc đóng ("C:\a b\x.exe" -arg) chỉ giữ phần trong ngoặc.
    inline std::wstring ExtractExePath(const std::wstring& command)
    {
        std::size_t begin = command.find_first_not_of(L" \t");
        if (begin == std::wstring::npos)
            return std::wstring();
        std::size_t end = command.find_last_not_of(L" \t");
        std::wstring s = command.substr(begin, end - begin + 1);
        if (!s.empty() && s.front() == L'"')
        {
            std::size_t close = s.find(L'"', 1);
            if (close == std::wstring::npos)
                return s.substr(1);
            return s.substr(1, close - 1);
        }
        return s;
    }

    // Thư mục chứa tệp (gồm dấu phân cách cuối), rỗng nếu không có dấu phân cách.
    inline std::wstring DirectoryOf(const std::wstring& path)
    {
        std::size_t index = path.find_last_of(L"\\/");
        if (index == std::wstring::npos)
            return std::wstring();
        return path.substr(0, index + 1);
    }

    // ProductName có phải của chính phần mềm này (mọi thế hệ tên) không. Phân biệt chữ hoa: "TrafficMonitor"
    // (dự án gốc, người dùng có thể cài riêng) KHÔNG phải của mình.
    inline bool IsOwnProductName(const std::wstring& product)
    {
        if (product == kCurrent.product_name)
            return true;
        for (const auto& g : kLegacyGenerations)
        {
            if (product == g.product_name)
                return true;
        }
        for (const wchar_t* name : kLegacyProductNames)
        {
            if (product == name)
                return true;
        }
        return false;
    }

    // Tên skin cũ (không phân biệt hoa/thường như đường dẫn Windows) -> tên mới; tên khác giữ nguyên.
    inline std::wstring MigrateSkinName(const std::wstring& name)
    {
        for (const auto& r : kSkinRenames)
        {
            if (EqualsNoCase(name, r.old_name))
                return r.new_name;
        }
        return name;
    }

    // Tên mục [skin_<tên>] có phải tên skin cũ đã đổi (giữ lại khi lưu, không xoá tới TM11).
    inline bool IsRenamedSkin(const std::wstring& name)
    {
        return MigrateSkinName(name) != name;
    }

    // Thứ tự của tên cũ trong kSkinRenames (tên cũ mới hơn đứng sau => số lớn hơn); -1 nếu không phải tên cũ.
    // Dùng khi cấu hình có nhiều mục [skin_<tên cũ>] cùng trỏ một tên mới (vd. tsudev_Logo và tsumind_Logo): mục mới nhất thắng.
    inline int SkinRenameRank(const std::wstring& name)
    {
        int rank = 0;
        for (const auto& r : kSkinRenames)
        {
            if (EqualsNoCase(name, r.old_name))
                return rank;
            rank++;
        }
        return -1;
    }

    inline bool IsBundledSkinFile(const std::wstring& file_name)
    {
        for (const auto* bundled : kBundledSkinFiles)
        {
            if (EqualsNoCase(file_name, bundled))
                return true;
        }
        return false;
    }

    // SK1: thư mục skin cũ trong "skins\" có nên xoá khi khởi động không. Giải nén bản mới đè lên bản cũ để lại cả
    // thư mục tên cũ lẫn tên mới (danh sách skin trùng lặp, lộn xộn). Chỉ xoá khi:
    //   - tên là skin đi kèm đã đổi tên VÀ thư mục tên mới đã có (bản sao trùng), hoặc là skin đi kèm đã gỡ;
    //   - không phải skin đang chọn (skin_selected / skin sáng / skin tối) - phòng cấu hình chưa di trú;
    //   - thư mục chỉ chứa tệp của bản phát hành (kBundledSkinFiles), không có thư mục con.
    // folder_entries: tên các mục trực tiếp trong thư mục (tệp và thư mục con, không gồm "." ".."), has_subfolder:
    // có thư mục con không. replacement_exists(tên mới) do lớp gọi kiểm trên đĩa.
    template <class Selected, class Entries, class ExistsFn>
    bool ShouldRemoveObsoleteSkinFolder(const std::wstring& folder_name, const Entries& folder_entries, bool has_subfolder,
        const Selected& selected_skins, ExistsFn replacement_exists)
    {
        if (!IsRenamedSkin(folder_name) || !replacement_exists(MigrateSkinName(folder_name)))
            return false;
        for (const auto& selected : selected_skins)
        {
            if (EqualsNoCase(std::wstring(selected), folder_name))
                return false;
        }
        if (has_subfolder)
            return false;
        for (const auto& entry : folder_entries)
        {
            if (!IsBundledSkinFile(entry))
                return false;
        }
        return true;
    }

    // Mục tự khởi động (Run/tác vụ) mang tên của thế hệ cũ có phải của mình để chuyển sang tên mới không.
    // Tên cũ "TrafficMonitor" có thể thuộc dự án gốc do người dùng cài riêng, nên chỉ nhận khi:
    //   - exe đích không còn (mục mồ côi, chuyển cũng không hại), hoặc
    //   - exe đích nằm cùng thư mục với exe đang chạy, hoặc
    //   - ProductName của exe đích là một trong các tên của phần mềm này.
    // file_exists/product_of: hàm hỏi hệ thống (thật trong app, giả trong test).
    template <typename FileExists, typename ProductOf>
    bool IsOwnAutoRunTarget(const std::wstring& command, const std::wstring& module_dir,
                            FileExists file_exists, ProductOf product_of)
    {
        std::wstring path = ExtractExePath(command);
        if (path.empty())
            return false;
        if (!file_exists(path))
            return true;
        if (!module_dir.empty() && EqualsNoCase(DirectoryOf(path), module_dir))
            return true;
        return IsOwnProductName(product_of(path));
    }

    // Chọn thư mục %AppData% cũ để chép sang thư mục mới ở lần chạy đầu sau khi đổi tên.
    // has_config(tên thư mục con) cho biết thư mục đó có config.ini không.
    // Trả về chỉ số trong kLegacyAppDataDirs, hoặc -1 nếu không cần chép (thư mục mới đã có cấu hình,
    // hoặc không thế hệ cũ nào có cấu hình). Thế hệ mới nhất có cấu hình được ưu tiên.
    template <typename HasConfig>
    int ChooseAppDataMigrationSource(HasConfig has_config)
    {
        if (has_config(std::wstring(kCurrent.appdata_dir)))
            return -1;
        for (std::size_t i = 0; i < kLegacyAppDataCount; i++)
        {
            if (has_config(std::wstring(kLegacyAppDataDirs[i])))
                return static_cast<int>(i);
        }
        return -1;
    }
}
