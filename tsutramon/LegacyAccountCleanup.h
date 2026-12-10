#pragma once
////////////////////////////////////////////////////////////////////////////////////////////////////
// LegacyAccountCleanup.h - Xoá dữ liệu còn sót của tính năng đăng nhập tài khoản (bản <= 26.12.0101) trên máy
// người dùng: phiên trong Windows Credential Manager, quyền lợi và khoá công khai đã lưu. Không gọi mạng;
// chạy lại nhiều lần không sao. Mục [tsudev_account] trong tệp cấu hình do LoadConfig xoá bằng CIniHelper.
// Kiểm thử: tests/LegacyAccountCleanupTests.cpp
////////////////////////////////////////////////////////////////////////////////////////////////////
#include <windows.h>
#include <wincred.h>
#include <string>
#pragma comment(lib, "advapi32.lib")

namespace LegacyAccountCleanup
{
    //Tên định danh do bản cũ ghi - giữ nguyên để tìm đúng dữ liệu cần xoá
    inline constexpr const wchar_t* kIniSection = L"tsudev_account";
    inline constexpr const wchar_t* kCredentialTarget = L"tsudev/tsutramon/refresh_token";
    inline constexpr const wchar_t* kFiles[] = {
        L"tsudev_entitlement.jws", L"tsudev_entitlement.jws.tmp", L"tsudev_jwks.json", L"tsudev_jwks.json.tmp" };

    //config_dir kết thúc bằng '\\'. Trả về true khi không còn gì sót lại.
    inline bool RemoveData(const std::wstring& config_dir, const wchar_t* credential_target = kCredentialTarget)
    {
        bool clean = CredDeleteW(credential_target, CRED_TYPE_GENERIC, 0) != FALSE || GetLastError() == ERROR_NOT_FOUND;
        if (config_dir.empty())
            return clean;
        for (const wchar_t* name : kFiles)
        {
            if (!DeleteFileW((config_dir + name).c_str()))
            {
                const DWORD error = GetLastError();
                if (error != ERROR_FILE_NOT_FOUND && error != ERROR_PATH_NOT_FOUND)
                    clean = false;
            }
        }
        return clean;
    }
}
