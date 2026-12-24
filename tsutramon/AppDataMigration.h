#pragma once
// Chọn thư mục dữ liệu trong %AppData% (Roaming) và chép dữ liệu từ chỗ cũ ở lần chạy đầu (INSTALL_LOCATIONS.md mục 6, Phase DL1).
// KHÔNG phụ thuộc MFC/Win32: tests/AppDataMigrationTests.cpp chạy được trên mọi nền tảng.
//
// config.ini ở chỗ mới là dấu "đã chép xong" nên luôn được đặt vào SAU CÙNG, bằng đổi tên. Lỗi hoặc mất điện giữa chừng thì chưa có
// dấu: phiên này dùng tiếp chỗ cũ, lần mở sau chép lại. Chỗ cũ không bị sửa, quay về bản cũ vẫn dùng được.

#include "LegacyNames.h"
#include <filesystem>
#include <system_error>

namespace AppDataMigration
{
    namespace fs = std::filesystem;
    inline constexpr const wchar_t* kConfigFile = L"config.ini";
    inline constexpr const wchar_t* kPendingConfigFile = L"config.ini.dang-chep";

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

    // Chép mọi thứ từ source sang target. Chỉ gọi khi target chưa có config.ini.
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

    // Thư mục dữ liệu dùng cho phiên này (không có dấu phân cách cuối). other_instance_running: bản khác đang chạy và có thể còn ghi vào
    // chỗ cũ, nên chưa chép.
    inline fs::path Resolve(const fs::path& roaming, bool other_instance_running)
    {
        const fs::path target = roaming / LegacyNames::kCurrent.appdata_dir;
        const int index = LegacyNames::ChooseAppDataMigrationSource([&](const std::wstring& dir) {
            std::error_code ec;
            return fs::is_regular_file(roaming / dir / kConfigFile, ec);
        });
        if (index < 0)
        {
            std::error_code ec;
            fs::create_directories(target, ec);
            return target;
        }
        const fs::path source = roaming / LegacyNames::kLegacyAppDataDirs[index];
        return !other_instance_running && CopyData(source, target) ? target : source;
    }
}
