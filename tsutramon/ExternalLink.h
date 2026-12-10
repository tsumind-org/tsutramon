#pragma once
////////////////////////////////////////////////////////////////////////////////////////////////////
// ExternalLink.h - Danh sách trắng cho MỌI lối ra ngoài ứng dụng (PRODUCT_POLICY 3.9, ADR-0003 của repo;
// mẫu .standards/docs/templates/UNG_HO_VA_MO_NGOAI_APP.md mục 3).
// Logic thuần, không phụ thuộc MFC/Win32; kiểm thử ở tests/ExternalLinkTests.cpp và tests/fuzz/ExternalLinkFuzz.cpp.
// Danh sách ghim trong mã: không đọc từ cấu hình, tệp ngôn ngữ hay bản kê phiên bản.
////////////////////////////////////////////////////////////////////////////////////////////////////
#include <string>

namespace ExternalLink
{
    //Đích của liên kết, dùng để đặt câu hỏi xác nhận
    enum class Kind { Home, Product, Support, Releases, Source };

    struct Result
    {
        bool allowed{ false };
        Kind kind{ Kind::Home };
        std::wstring url;       //Chuỗi tuần tự hoá lại từ phần đã kiểm - chỉ mở chuỗi này, không mở chuỗi gốc
        std::wstring host;      //Tên miền chữ thường
    };

    inline constexpr size_t kMaxUrlLength = 2048;

    inline wchar_t Lower(wchar_t c)
    {
        return (c >= L'A' && c <= L'Z') ? static_cast<wchar_t>(c - L'A' + L'a') : c;
    }

    inline std::wstring ToLower(std::wstring s)
    {
        for (wchar_t& c : s)
            c = Lower(c);
        return s;
    }

    inline bool StartsWith(const std::wstring& s, const std::wstring& prefix)
    {
        return s.compare(0, prefix.size(), prefix) == 0;
    }

    //Đường dẫn bằng đúng /<chủ>/<repo> hoặc nằm dưới nó
    inline bool IsRepoPath(const std::wstring& path, const std::wstring& repo)
    {
        return path == repo || StartsWith(path, repo + L"/");
    }

    inline bool IsValidHost(const std::wstring& host)
    {
        if (host.empty() || host.front() == L'.' || host.back() == L'.')
            return false;
        size_t start = 0;
        while (start <= host.size())
        {
            size_t end = host.find(L'.', start);
            if (end == std::wstring::npos)
                end = host.size();
            const std::wstring label = host.substr(start, end - start);
            if (label.empty() || StartsWith(label, L"xn--"))
                return false;
            for (wchar_t c : label)
            {
                if (!((c >= L'a' && c <= L'z') || (c >= L'0' && c <= L'9') || c == L'-'))
                    return false;
            }
            start = end + 1;
        }
        return true;
    }

    //Đường dẫn không được có đoạn "." / ".." (kể cả mã hoá %2e) hay dấu phân cách mã hoá (%2f, %5c)
    inline bool IsPlainPath(const std::wstring& path)
    {
        const std::wstring lower = ToLower(path);
        if (lower.find(L"%2e") != std::wstring::npos || lower.find(L"%2f") != std::wstring::npos || lower.find(L"%5c") != std::wstring::npos)
            return false;
        const std::wstring wrapped = path + L"/";
        return wrapped.find(L"/./") == std::wstring::npos && wrapped.find(L"/../") == std::wstring::npos;
    }

    inline Result Check(const std::wstring& raw)
    {
        Result r;
        if (raw.empty() || raw.size() > kMaxUrlLength)
            return r;
        //Kiểm chuỗi gốc trước khi tách: chỉ ASCII in được, không khoảng trắng, không '\'
        for (wchar_t c : raw)
        {
            if (c <= 0x20 || c > 0x7E || c == L'\\')
                return r;
        }
        const std::wstring scheme = L"https://";
        if (ToLower(raw.substr(0, scheme.size())) != scheme)
            return r;
        size_t authority_end = raw.find_first_of(L"/?#", scheme.size());
        if (authority_end == std::wstring::npos)
            authority_end = raw.size();
        std::wstring authority = raw.substr(scheme.size(), authority_end - scheme.size());
        //'%' trong tên miền bị thư viện chuẩn tự giải mã; '@' là thông tin đăng nhập
        if (authority.find_first_of(L"%@") != std::wstring::npos)
            return r;
        const size_t colon = authority.find(L':');
        if (colon != std::wstring::npos)
        {
            if (authority.substr(colon + 1) != L"443")
                return r;
            authority.erase(colon);
        }
        const std::wstring host = ToLower(authority);
        if (!IsValidHost(host))
            return r;

        std::wstring rest = raw.substr(authority_end);
        if (rest.empty() || rest.front() != L'/')
            rest.insert(rest.begin(), L'/');
        const size_t path_end = rest.find_first_of(L"?#");
        const std::wstring path = rest.substr(0, path_end);
        if (!IsPlainPath(path))
            return r;

        const std::wstring domain = L"tsumind.com";
        const std::wstring sub = L".tsumind.com";
        if (host == domain)
            r.kind = StartsWith(path, L"/ung-ho") ? Kind::Support : Kind::Home;
        else if (host.size() > sub.size() && host.compare(host.size() - sub.size(), sub.size(), sub) == 0)
            r.kind = Kind::Product;
        else if (host == L"github.com")
        {
            //Repo của TsuMIND và đúng hai repo thư viện được ghi công trong hộp thoại Giới thiệu (ADR-0003)
            if (!StartsWith(path, L"/tsumind-org/") &&
                !IsRepoPath(path, L"/LibreHardwareMonitor/LibreHardwareMonitor") &&
                !IsRepoPath(path, L"/leethomason/tinyxml2"))
                return r;
            //Chỉ /<chủ>/<repo>/releases... mới là trang phát hành
            const size_t owner_end = path.find(L'/', 1);
            const size_t repo_end = owner_end == std::wstring::npos ? std::wstring::npos : path.find(L'/', owner_end + 1);
            r.kind = repo_end != std::wstring::npos && IsRepoPath(path.substr(repo_end), L"/releases") ? Kind::Releases : Kind::Source;
        }
        else
            return r;

        r.allowed = true;
        r.host = host;
        r.url = scheme + host + rest;
        return r;
    }

    //Nhãn ghi log cho liên kết bị chặn: chỉ scheme + host (cắt 100 ký tự), không đường dẫn/tham số
    inline std::wstring LogLabel(const std::wstring& raw)
    {
        const size_t colon = raw.find(L':');
        if (colon == std::wstring::npos)
            return L"(không rõ)";
        size_t end = colon + 1;
        if (raw.compare(end, 2, L"//") == 0)
        {
            end = raw.find_first_of(L"/\\?#", end + 2);
            if (end == std::wstring::npos)
                end = raw.size();
        }
        std::wstring label = raw.substr(0, end);
        const size_t at = label.rfind(L'@');
        if (at != std::wstring::npos)
        {
            const size_t slashes = label.find(L"//");
            label.erase(slashes == std::wstring::npos ? 0 : slashes + 2, at + 1 - (slashes == std::wstring::npos ? 0 : slashes + 2));
        }
        for (wchar_t& c : label)
        {
            if (c < 0x20 || c > 0x7E)
                c = L'?';
        }
        return label.substr(0, 100);
    }

    //Một lối ra duy nhất: kiểm danh sách trắng -> hỏi người dùng -> mở đúng chuỗi đã kiểm. Trả về true khi đã gọi mở.
    template <class Confirm, class Launch, class Blocked>
    bool Open(const std::wstring& raw, Confirm confirm, Launch launch, Blocked blocked)
    {
        const Result r = Check(raw);
        if (!r.allowed)
        {
            blocked(LogLabel(raw));
            return false;
        }
        if (!confirm(r))
            return false;
        launch(r.url);
        return true;
    }
}
