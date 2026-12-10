// Kiểm thử danh sách trắng lối ra ngoài ứng dụng (ExternalLink.h, PRODUCT_POLICY 3.9). Không gọi mạng.
//   cl /std:c++17 /EHsc /W4 /WX /utf-8 /I tsutramon tests\ExternalLinkTests.cpp
//   g++ -std=c++17 -Wall -Wextra -Werror -I tsutramon tests/ExternalLinkTests.cpp
#include <cstdio>
#include <string>
#include "ExternalLink.h"

static int g_checks = 0;
static int g_failed = 0;

static void Expect(bool ok, const wchar_t* url, const char* what)
{
    ++g_checks;
    if (!ok)
    {
        ++g_failed;
        std::string narrow;
        for (const wchar_t* p = url; *p; ++p)
            narrow += (*p >= 0x20 && *p < 0x7F) ? static_cast<char>(*p) : '?';
        std::printf("LOI: %s - %s\n", what, narrow.c_str());
    }
}

int main()
{
    using ExternalLink::Check;
    using ExternalLink::Kind;

    const wchar_t* allowed[] = {
        L"https://tsumind.com/ung-ho?app=tsutramon",
        L"HTTPS://TSUMIND.COM/",
        L"https://tsumind.com",
        L"https://tramon.tsumind.com/huong-dan/",
        L"https://tsumind.com:443/",
        L"https://tsumind.com/a%20b",
        L"https://github.com/tsumind-org/tsutramon",
        L"https://github.com/tsumind-org/tsutramon/releases/latest",
        L"https://github.com/tsumind-org/tsutramon/issues",
        L"https://github.com/LibreHardwareMonitor/LibreHardwareMonitor",
        L"https://github.com/leethomason/tinyxml2",
    };
    for (const wchar_t* url : allowed)
        Expect(Check(url).allowed, url, "phai qua");

    const wchar_t* blocked[] = {
        L"",
        L"http://tsumind.com/",
        L"https://tsumind.com.evil.vn/",
        L"https://eviltsumind.com/",
        L"https://user@tsumind.com/",
        L"https://@tsumind.com/",
        L"https://:@tsumind.com/",
        L"https://tsumind.com:8443/",
        L"https://tsumind.com:/",
        L"https://tsumind.com./",
        L"https://tsumind..com/",
        L"https://.tsumind.com/",
        L"https://tsumind.com\\@evil.vn/",
        L"https://%74sumind.com/",
        L"https://xn--tsumnd-x.com/",
        L"https://xn--a.tsumind.com/",
        L"https://tsum\u00EDnd.com/",
        L"https://tsumind.com/a b",
        L"https://tsumind.com/\r\n",
        L"https:///tsumind.com/",
        L"https://github.com/",
        L"https://github.com/khac/tsutramon",
        L"https://github.com/tsumind-orgx/a",
        L"https://github.com/tsumind-org",
        L"https://github.com/tsumind-org/../khac/x",
        L"https://github.com/tsumind-org/%2e%2e/khac/x",
        L"https://github.com/tsumind-org/a%2f..%2fb",
        L"https://github.com/leethomason/tinyxml2-gia",
        L"https://github.com.evil.vn/tsumind-org/",
        L"https://tsudev.com/pro",   // TMNC-EXCEPTION: ca kiểm tên miền cũ phải bị chặn
        L"javascript:alert(1)",
        L"intent://x",
        L"file:///c:/windows",
        L"data:text/html,x",
        L"mailto:a@tsumind.com",
        L"market://details?id=x",
    };
    for (const wchar_t* url : blocked)
        Expect(!Check(url).allowed, url, "phai truot");

    //Mở đúng chuỗi đã tuần tự hoá lại
    Expect(Check(L"HTTPS://TSUMIND.COM:443").url == L"https://tsumind.com/", L"HTTPS://TSUMIND.COM:443", "chuoi chuan hoa");
    Expect(Check(L"https://TSUmind.COM?x=1").url == L"https://tsumind.com/?x=1", L"https://TSUmind.COM?x=1", "chuoi chuan hoa co tham so");

    Expect(Check(L"https://tsumind.com/").kind == Kind::Home, L"home", "loai dich");
    Expect(Check(L"https://tsumind.com/ung-ho?app=tsutramon").kind == Kind::Support, L"ung-ho", "loai dich");
    Expect(Check(L"https://tramon.tsumind.com/nhat-ky/").kind == Kind::Product, L"san pham", "loai dich");
    Expect(Check(L"https://github.com/tsumind-org/tsutramon/releases/latest").kind == Kind::Releases, L"releases", "loai dich");
    Expect(Check(L"https://github.com/tsumind-org/tsutramon").kind == Kind::Source, L"source", "loai dich");

    Expect(Check(L"https://github.com/tsumind-org/tsutramon/blob/main/releases.md").kind == Kind::Source, L"tep releases.md", "loai dich");

    std::wstring long_url = L"https://tsumind.com/" + std::wstring(ExternalLink::kMaxUrlLength, L'a');
    Expect(!Check(long_url).allowed, L"url qua dai", "phai truot");

    //Luồng mở (mẫu mục 3 điểm 9): bị chặn thì không hỏi, Huỷ thì không mở, đồng ý thì mở đúng một lần chuỗi đã kiểm
    {
        int asked = 0, launched = 0;
        std::wstring opened, logged;
        bool answer = false;
        auto confirm = [&](const ExternalLink::Result&) { ++asked; Expect(launched == 0, L"hoi truoc khi mo", "thu tu"); return answer; };
        auto launch = [&](const std::wstring& u) { ++launched; opened = u; };
        auto blocked_log = [&](const std::wstring& l) { logged = l; };

        Expect(!ExternalLink::Open(L"https://tsumind.com", confirm, launch, blocked_log) && asked == 1 && launched == 0, L"huy", "khong mo");
        answer = true;
        Expect(ExternalLink::Open(L"HTTPS://TSUMIND.COM", confirm, launch, blocked_log) && asked == 2 && launched == 1, L"dong y", "mo mot lan");
        Expect(opened == L"https://tsumind.com/", L"dong y", "mo chuoi da kiem");
        Expect(!ExternalLink::Open(L"https://user:mk@evil.vn/duong?du=lieu", confirm, launch, blocked_log) && asked == 2 && launched == 1, L"chan", "khong hoi, khong mo");
        Expect(logged == L"https://evil.vn", L"nhan log", "chi scheme + host");
        Expect(ExternalLink::LogLabel(L"file:///C:/bi-mat.txt") == L"file://", L"nhan log file", "khong lo duong dan");
        Expect(ExternalLink::LogLabel(L"mailto:a@b.vn") == L"mailto:", L"nhan log mailto", "khong lo dia chi");
        Expect(ExternalLink::LogLabel(L"https://" + std::wstring(500, L'a')).size() == 100, L"nhan log dai", "cat 100");
    }

    std::printf("ExternalLinkTests: %d phep kiem, %d loi\n", g_checks, g_failed);
    return g_failed == 0 ? 0 : 1;
}
