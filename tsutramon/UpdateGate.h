#pragma once
////////////////////////////////////////////////////////////////////////////////////////////////////
// UpdateGate.h - Bản đang chạy chậm bao nhiêu bản so với bản kê ĐÃ KIỂM CHỮ KÝ, và huy hiệu tương ứng
// (APP_INTEGRITY 2.2, 2.6). Logic thuần, không phụ thuộc MFC; kiểm thử ở tests/UpdateGateTests.cpp.
// Bản kê là version_signed.xml của chính repo (ECDSA P-256). Trường <recent> (từ bản kê đầu tiên sau 26.12.0101) liệt kê các bản đã
// phát hành, mới nhất trước, cách nhau bằng dấu phẩy. Không có hoặc sai thì chỉ biết "có bản mới" (vàng), không đoán số bản.
////////////////////////////////////////////////////////////////////////////////////////////////////
#include <string>
#include <vector>
#include "UpdateSecurity.h"

namespace UpdateGate
{
    enum class Level { None, Warning, Critical };

    inline constexpr size_t kMaxRecent = 10;

    //Danh sách phiên bản giảm dần, không trùng, phần tử đầu đúng bằng latest; sai bất kỳ điều nào thì trả về rỗng
    inline std::vector<std::wstring> ParseRecent(const std::wstring& text, const std::wstring& latest)
    {
        std::vector<std::wstring> result;
        if (text.empty() || text.size() > 512)
            return result;
        size_t start = 0;
        while (start <= text.size())
        {
            size_t end = text.find(L',', start);
            if (end == std::wstring::npos)
                end = text.size();
            const std::wstring item = text.substr(start, end - start);
            const bool in_order = result.empty() ? UpdateSecurity::CompareVersion(item, latest) == 0
                                                 : UpdateSecurity::CompareVersion(item, result.back()) < 0;
            if (!UpdateSecurity::IsValidVersionString(item) || !in_order || result.size() == kMaxRecent)
                return {};
            result.push_back(item);
            start = end + 1;
        }
        return result;
    }

    //Số bản phát hành mới hơn bản đang chạy; 0 nếu đang dùng bản mới nhất
    inline int CountBehind(const std::wstring& current, const std::wstring& latest, const std::wstring& recent)
    {
        if (!UpdateSecurity::IsValidVersionString(latest) || UpdateSecurity::CompareVersion(latest, current) <= 0)
            return 0;
        int count = 0;
        for (const std::wstring& version : ParseRecent(recent, latest))
        {
            if (UpdateSecurity::CompareVersion(version, current) > 0)
                ++count;
        }
        return count > 0 ? count : 1;
    }

    inline Level LevelFor(int behind)
    {
        if (behind <= 0)
            return Level::None;
        return behind == 1 ? Level::Warning : Level::Critical;
    }

    //Có bản mới là khoá, kể cả mới chậm một bản. Riêng bản cài qua Scoop, winget, Microsoft Store chỉ mang huy hiệu (APP_INTEGRITY 2.1).
    inline bool MustLock(Level level, bool package_managed)
    {
        return level != Level::None && !package_managed;
    }

    //Mọi nút của modal khoá, theo thứ tự hiển thị. Không có nút "Để sau" hay "Bỏ qua" (APP_INTEGRITY 2.2).
    enum ModalButton { kButtonUpdate = 100, kButtonExport = 101 };
    inline constexpr ModalButton kModalButtons[] = { kButtonUpdate, kButtonExport };
}
