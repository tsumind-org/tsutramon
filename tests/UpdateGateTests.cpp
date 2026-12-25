// Kiểm thử huy hiệu "bản cũ" (UpdateGate.h, APP_INTEGRITY 2.6): bản kê giả ký bằng khoá thử sinh tại chỗ, kiểm chữ ký rồi mới đếm.
//   cl /std:c++17 /EHsc /W4 /WX /utf-8 /I tsutramon tests\UpdateGateTests.cpp
#include <cstdio>
#include <string>
#include <vector>
#include "UpdateGate.h"
#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "crypt32.lib")

static int g_checks = 0;
static int g_failed = 0;

#define CHECK(expr) do { ++g_checks; if (!(expr)) { ++g_failed; std::printf("LOI dong %d: %s\n", __LINE__, #expr); } } while (0)

//Khoá ECDSA P-256 chỉ sống trong tiến trình kiểm thử
class TestKey
{
public:
    TestKey()
    {
        ok = BCryptOpenAlgorithmProvider(&m_alg, BCRYPT_ECDSA_P256_ALGORITHM, nullptr, 0) == 0
            && BCryptGenerateKeyPair(m_alg, &m_key, 256, 0) == 0
            && BCryptFinalizeKeyPair(m_key, 0) == 0;
        unsigned char blob[256]{};
        ULONG size = 0;
        ok = ok && BCryptExportKey(m_key, nullptr, BCRYPT_ECCPUBLIC_BLOB, blob, sizeof(blob), &size, 0) == 0
            && size == sizeof(BCRYPT_ECCKEY_BLOB) + 64;
        if (!ok)
            return;
        for (size_t i = sizeof(BCRYPT_ECCKEY_BLOB); i < size; ++i)
        {
            char hex[3];
            sprintf_s(hex, "%02x", blob[i]);
            public_hex += hex;
        }
    }
    ~TestKey()
    {
        if (m_key != nullptr)
            BCryptDestroyKey(m_key);
        if (m_alg != nullptr)
            BCryptCloseAlgorithmProvider(m_alg, 0);
    }
    TestKey(const TestKey&) = delete;
    TestKey& operator=(const TestKey&) = delete;

    std::string Sign(const std::string& data) const
    {
        const std::wstring hex = UpdateSecurity::Sha256Hex(data.data(), data.size());
        unsigned char digest[32]{};
        for (size_t i = 0; i < sizeof(digest); ++i)
            digest[i] = static_cast<unsigned char>(wcstoul(hex.substr(i * 2, 2).c_str(), nullptr, 16));
        unsigned char signature[64]{};
        ULONG size = 0;
        if (BCryptSignHash(m_key, nullptr, digest, sizeof(digest), signature, sizeof(signature), &size, 0) != 0)
            return "";
        char text[128]{};
        DWORD text_size = sizeof(text);
        if (!CryptBinaryToStringA(signature, size, CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, text, &text_size))
            return "";
        return text;
    }

    bool ok{ false };
    std::string public_hex;

private:
    BCRYPT_ALG_HANDLE m_alg{};
    BCRYPT_KEY_HANDLE m_key{};
};

static std::string Manifest(const std::string& latest, const std::string& recent)
{
    std::string xml = "<root>\n\t<version>" + latest + "</version>\n";
    if (!recent.empty())
        xml += "\t<recent>" + recent + "</recent>\n";
    return xml + "</root>\n";
}

static std::wstring Node(const std::string& xml, const std::string& name)
{
    const size_t begin = xml.find("<" + name + ">");
    const size_t end = xml.find("</" + name + ">");
    if (begin == std::string::npos || end == std::string::npos)
        return L"";
    const size_t start = begin + name.size() + 2;
    std::wstring value;
    for (size_t i = start; i < end; ++i)
        value += static_cast<wchar_t>(xml[i]);
    return value;
}

//Chậm đúng một bản (chưa có mức tối thiểu nào ép) vẫn phải khoá, và modal chỉ có hai nút: cập nhật, xuất dữ liệu
static void CoBanMoiThiKhoaKhongCoNutBoQua()
{
    using namespace UpdateGate;
    const int behind = CountBehind(L"26.12.0101", L"26.12.2401", L"26.12.2401,26.12.0101");
    CHECK(behind == 1);
    CHECK(MustLock(LevelFor(behind), false));
    CHECK(MustLock(LevelFor(2), false));
    CHECK(!MustLock(LevelFor(0), false));
    CHECK(!MustLock(LevelFor(behind), true));       //bản của trình quản lý gói: chỉ huy hiệu
    static_assert(sizeof(kModalButtons) / sizeof(kModalButtons[0]) == 2 && kModalButtons[0] == kButtonUpdate && kModalButtons[1] == kButtonExport,
        "Modal khoa chi co hai nut: cap nhat, xuat du lieu");
}

int main()
{
    CoBanMoiThiKhoaKhongCoNutBoQua();
    using UpdateGate::Level;
    const TestKey key;
    CHECK(key.ok);

    const struct
    {
        const char* latest;
        const char* recent;
        const wchar_t* current;
        int behind;
        Level level;
    } cases[] = {
        { "26.12.2401", "26.12.2401,26.12.0101,26.11.2502", L"26.12.2401", 0, Level::None },
        { "26.12.2401", "26.12.2401,26.12.0101,26.11.2502", L"26.12.2501", 0, Level::None },       //bản dựng mới hơn bản kê
        { "26.12.2401", "26.12.2401,26.12.0101,26.11.2502", L"26.12.0101", 1, Level::Warning },
        { "26.12.2401", "26.12.2401,26.12.0101,26.11.2502", L"26.11.2502", 2, Level::Critical },
        { "26.12.2401", "26.12.2401,26.12.0101,26.11.2502", L"1.91", 3, Level::Critical },
        { "26.12.2401", "", L"26.11.2502", 1, Level::Warning },                                     //thiếu recent: không đoán
        { "26.12.2401", "26.12.0101,26.11.2502", L"26.11.2501", 1, Level::Warning },                //phần tử đầu khác latest
        { "26.12.2401", "26.12.2401,26.12.2401,26.12.0101", L"26.11.2502", 1, Level::Warning },     //trùng
        { "26.12.2401", "26.12.2401,26.11.2502,26.12.0101", L"26.11.2501", 1, Level::Warning },     //sai thứ tự
        { "26.12.2401", "26.12.2401,abc", L"26.11.2501", 1, Level::Warning },
        { "26.12.2401", "26.12.2401,", L"26.11.2501", 1, Level::Warning },
        { "11.1", "11.1,10.1,9.1,8.1,7.1,6.1,5.1,4.1,3.1,2.1,1.1", L"1.0", 1, Level::Warning },     //quá 10 mục
        { "10.1", "10.1,9.1,8.1,7.1,6.1,5.1,4.1,3.1,2.1,1.1", L"1.0", 10, Level::Critical },
        { "khong-hop-le", "", L"26.11.2501", 0, Level::None },
    };
    for (const auto& item : cases)
    {
        const std::string xml = Manifest(item.latest, item.recent);
        const std::string signature = key.Sign(xml);
        CHECK(UpdateSecurity::VerifySignature(xml, signature, key.public_hex.c_str()));
        CHECK(!UpdateSecurity::VerifySignature(xml + " ", signature, key.public_hex.c_str()));
        CHECK(!UpdateSecurity::VerifySignature(xml, signature));        //khoá ghim trong ứng dụng không nhận khoá thử
        const int behind = UpdateGate::CountBehind(item.current, Node(xml, "version"), Node(xml, "recent"));
        CHECK(behind == item.behind);
        CHECK(UpdateGate::LevelFor(behind) == item.level);
    }

    std::printf("UpdateGateTests: %d phep kiem, %d loi\n", g_checks, g_failed);
    return g_failed == 0 ? 0 : 1;
}
