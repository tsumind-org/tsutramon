// Kiểm thử LegacyAccountCleanup.h: xoá dữ liệu tài khoản của bản cũ, dùng thư mục tạm và mục Credential Manager riêng
// của test (không đụng dữ liệu thật).
//   cl /std:c++17 /EHsc /W4 /WX /utf-8 /I tsutramon tests\LegacyAccountCleanupTests.cpp
#include "LegacyAccountCleanup.h"
#include <cstdio>

static int g_checks = 0, g_failed = 0;
static void Check(bool ok, const char* what)
{
    ++g_checks;
    if (!ok)
    {
        ++g_failed;
        std::printf("LOI: %s\n", what);
    }
}

static bool Exists(const std::wstring& path) { return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES; }

static void Touch(const std::wstring& path)
{
    HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h != INVALID_HANDLE_VALUE)
        CloseHandle(h);
}

static bool HasCredential(const wchar_t* target)
{
    PCREDENTIALW cred = nullptr;
    if (!CredReadW(target, CRED_TYPE_GENERIC, 0, &cred))
        return false;
    CredFree(cred);
    return true;
}

int main()
{
    const wchar_t* target = L"tsumind-test/tsutramon/legacy-cleanup";
    wchar_t temp[MAX_PATH]{};
    GetTempPathW(MAX_PATH, temp);
    const std::wstring dir = std::wstring(temp) + L"tsutramon-cleanup-test-" + std::to_wstring(GetCurrentProcessId()) + L"\\";
    CreateDirectoryW(dir.c_str(), nullptr);

    for (const wchar_t* name : LegacyAccountCleanup::kFiles)
        Touch(dir + name);
    const std::wstring keep = dir + L"config.ini";
    Touch(keep);

    char secret[] = "test-token-not-real";
    CREDENTIALW cred{};
    cred.Type = CRED_TYPE_GENERIC;
    cred.TargetName = const_cast<LPWSTR>(target);
    cred.CredentialBlob = reinterpret_cast<LPBYTE>(secret);
    cred.CredentialBlobSize = sizeof(secret) - 1;
    cred.Persist = CRED_PERSIST_SESSION;
    Check(CredWriteW(&cred, 0) != FALSE && HasCredential(target), "tao muc Credential Manager thu");

    Check(LegacyAccountCleanup::RemoveData(dir, target), "xoa lan dau sach");
    Check(!HasCredential(target), "muc Credential Manager da xoa");
    for (const wchar_t* name : LegacyAccountCleanup::kFiles)
        Check(!Exists(dir + name), "tep tai khoan da xoa");
    Check(Exists(keep), "tep cau hinh giu nguyen");
    Check(LegacyAccountCleanup::RemoveData(dir, target), "chay lai khong loi");

    //Tệp không xoá được (đang bị giữ) thì báo chưa sạch
    const std::wstring locked = dir + LegacyAccountCleanup::kFiles[0];
    HANDLE h = CreateFileW(locked.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    Check(!LegacyAccountCleanup::RemoveData(dir, target), "tep bi giu: bao chua sach");
    CloseHandle(h);

    DeleteFileW(locked.c_str());
    DeleteFileW(keep.c_str());
    RemoveDirectoryW(dir.c_str());
    std::printf("LegacyAccountCleanupTests: %d phep kiem, %d loi\n", g_checks, g_failed);
    return g_failed == 0 ? 0 : 1;
}
