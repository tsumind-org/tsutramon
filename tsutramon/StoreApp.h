#pragma once
////////////////////////////////////////////////////////////////////////////////////////////////////
// StoreApp.h - Bản cài từ Microsoft Store (gói MSIX, ADR-0006). Khác bản .exe/.zip ở ba điểm: thư mục chương trình chỉ đọc, Store giữ việc
// cập nhật, tự khởi động đi qua StartupTask của Windows (khoá Run trong gói bị ảo hoá nên Windows không đọc).
////////////////////////////////////////////////////////////////////////////////////////////////////
#include <windows.h>
#include <string>

namespace StoreApp
{
    //Trùng TaskId trong packaging/windows/msix/AppxManifest.xml.in
    inline constexpr wchar_t STARTUP_TASK_ID[] = L"TsuTramonStartup";

    //Tên họ gói (package family name) của tiến trình; rỗng nếu không chạy trong gói
    inline const std::wstring& PackageFamily()
    {
        static const std::wstring family = []
        {
            using Func = LONG(WINAPI*)(UINT32*, PWSTR);
            const HMODULE kernel = GetModuleHandleW(L"kernel32.dll");
            const Func func = kernel != nullptr ? reinterpret_cast<Func>(reinterpret_cast<void*>(GetProcAddress(kernel, "GetCurrentPackageFamilyName"))) : nullptr;
            wchar_t name[128]{};
            UINT32 length = 128;
            return func != nullptr && func(&length, name) == ERROR_SUCCESS ? std::wstring(name) : std::wstring();
        }();
        return family;
    }

    inline bool IsPackaged()
    {
        return !PackageFamily().empty();
    }

    //Ba hàm dưới chỉ dùng khi IsPackaged() (StoreApp.cpp)
    bool IsStartupEnabled();
    //Trả về false khi Windows không cho đổi: người dùng đã tắt trong Cài đặt hoặc Task Manager, hay chính sách của máy
    bool SetStartup(bool enable);
    //Windows chuyển dữ liệu ghi vào %APPDATA% sang thư mục riêng của gói; trả về chỗ thật để mở bằng Explorer
    std::wstring RealDataDir(const std::wstring& config_dir);
}
