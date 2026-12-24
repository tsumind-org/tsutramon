#pragma once
// Chọn thư mục dữ liệu trong %AppData% (Roaming) và chép dữ liệu từ chỗ cũ ở lần chạy đầu (INSTALL_LOCATIONS.md mục 6, Phase DL1).
// KHÔNG phụ thuộc MFC/Win32: tests/AppDataMigrationTests.cpp chạy được trên mọi nền tảng.
//
// Tệp dấu ở chỗ mới được ghi SAU CÙNG. Lỗi giữa chừng thì chưa có dấu: phiên này dùng tiếp chỗ cũ, lần mở sau chép lại. Có dấu rồi thì
// không bao giờ chép nữa, kể cả khi người dùng xoá config.ini để đặt lại cấu hình: chép lại sẽ đè lịch sử cũ lên lịch sử mới.
// Việc chép không ghi vào chỗ cũ, quay về bản cũ vẫn dùng được.

#include "LegacyNames.h"
#include <filesystem>
#include <fstream>
#include <system_error>

namespace AppDataMigration
{
    namespace fs = std::filesystem;
    inline constexpr const wchar_t* kConfigFile = L"config.ini";
    inline constexpr const wchar_t* kHistoryFile = L"history_traffic.dat";
    inline constexpr const wchar_t* kPendingConfigFile = L"config.ini.dang-chep";
    inline constexpr const wchar_t* kDoneMarker = L".da-chuyen";

    inline bool IsFile(const fs::path& path)
    {
        std::error_code ec;
        return fs::is_regular_file(path, ec);
    }

    inline void WriteMarker(const fs::path& target)
    {
        std::ofstream(target / kDoneMarker) << "TsuTramon\n";
    }

    // Chép một tệp hoặc cả thư mục, ghi đè tệp trùng tên. Không dùng fs::copy: gặp thư mục trùng tên tệp thì nó chép vào trong mà không báo lỗi.
    inline bool CopyEntry(const fs::path& from, const fs::path& to)
    {
        std::error_code ec;
        const fs::file_status status = fs::status(from, ec);
        if (ec)
            return false;
        if (!fs::is_directory(status))
            return fs::copy_file(from, to, fs::copy_options::overwrite_existing, ec) && !ec;
        fs::create_directories(to, ec);
        if (ec)
            return false;
        fs::directory_iterator it(from, ec);
        for (; !ec && it != fs::directory_iterator(); it.increment(ec))
        {
            if (!CopyEntry(it->path(), to / it->path().filename()))
                return false;
        }
        return !ec;
    }

    // Chép mọi thứ từ source sang target. Chỉ gọi khi target chưa có dấu và chưa có config.ini.
    inline bool CopyData(const fs::path& source, const fs::path& target)
    {
        std::error_code ec;
        fs::create_directories(target, ec);
        if (ec)
            return false;
        fs::directory_iterator it(source, ec);
        for (; !ec && it != fs::directory_iterator(); it.increment(ec))
        {
            const fs::path name = it->path().filename();
            if (LegacyNames::EqualsNoCase(name.wstring(), kConfigFile) || LegacyNames::EqualsNoCase(name.wstring(), kPendingConfigFile))
                continue;
            if (!CopyEntry(it->path(), target / name))
                return false;
        }
        if (ec)
            return false;
        fs::copy_file(source / kConfigFile, target / kPendingConfigFile, fs::copy_options::overwrite_existing, ec);
        if (ec)
            return false;
        fs::rename(target / kPendingConfigFile, target / kConfigFile, ec);
        return !ec;
    }

    // Thư mục dữ liệu dùng cho phiên này (không có dấu phân cách cuối).
    //   other_instance_running: bản khác đang chạy và có thể còn ghi vào chỗ cũ, nên chưa chép.
    //   package_dir: thư mục riêng của gói Microsoft Store, rỗng với bản thường. Bản Store dùng chung chỗ của bản .exe nếu ở đó đã có cấu hình,
    //   còn lại dùng thư mục riêng để gỡ ứng dụng là hết dữ liệu. Không trông vào ảo hoá %AppData%: %AppData%\TsuMIND đã có (của ứng dụng khác)
    //   thì Windows ghi thẳng ra ngoài.
    inline fs::path Resolve(const fs::path& roaming, bool other_instance_running, const fs::path& package_dir = {})
    {
        const fs::path shared = roaming / LegacyNames::kCurrent.appdata_dir;
        const fs::path target = package_dir.empty() ? shared : package_dir;
        if (IsFile(target / kDoneMarker))
            return target;
        if (IsFile(target / kConfigFile))
        {
            WriteMarker(target);
            return target;
        }
        //Chỉ có dấu thì chưa đủ: bản di động cũng đặt dấu ở đây mà không để dữ liệu. Có dấu và lịch sử: người dùng vừa xoá config.ini.
        if (IsFile(shared / kConfigFile) || (IsFile(shared / kDoneMarker) && IsFile(shared / kHistoryFile)))
            return shared;
        const int index = LegacyNames::ChooseAppDataMigrationSource([&](const std::wstring& dir) { return IsFile(roaming / dir / kConfigFile); });
        if (index >= 0)
        {
            const fs::path source = roaming / LegacyNames::kLegacyAppDataDirs[index];
            if (other_instance_running || !CopyData(source, target))
                return source;
        }
        std::error_code ec;
        fs::create_directories(target, ec);
        WriteMarker(target);
        return target;
    }
}
