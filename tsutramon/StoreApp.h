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

    //Họ gói do Partner Center cấp; tools/make_msix.ps1 đối chiếu với packaging/package.json
    inline constexpr wchar_t PACKAGE_FAMILY[] = L"TsuMIND.TsuTramon_fp9zcmw1wredc";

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

    //Chỉ nhận đúng gói TsuTramon: bản .zip do ứng dụng đóng gói khác mở không được coi là bản Store
    inline bool IsPackaged()
    {
        return PackageFamily() == PACKAGE_FAMILY;
    }

    //Ba hàm dưới chỉ dùng khi IsPackaged() (StoreApp.cpp)
    bool IsStartupEnabled();
    //Trả về false khi không đổi được: người dùng đã tắt trong Cài đặt hoặc Task Manager, chính sách của máy, hay lỗi của Windows
    bool SetStartup(bool enable);
    //Thư mục dữ liệu riêng của gói (LocalState), Windows xoá khi gỡ ứng dụng; rỗng nếu không phải bản Store
    std::wstring PackageDataDir();
    //Windows chuyển dữ liệu ghi vào %APPDATA% sang thư mục riêng của gói; trả về chỗ thật để mở bằng Explorer
    std::wstring RealDataDir(const std::wstring& config_dir);
}
