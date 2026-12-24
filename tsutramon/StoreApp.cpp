#include "stdafx.h"
#include "StoreApp.h"
#include <thread>
#include <shlobj.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.ApplicationModel.h>

#pragma comment(lib, "runtimeobject.lib")

namespace
{
    using winrt::Windows::ApplicationModel::StartupTask;
    using winrt::Windows::ApplicationModel::StartupTaskState;

    bool IsOn(StartupTaskState state)
    {
        return state == StartupTaskState::Enabled || state == StartupTaskState::EnabledByPolicy;
    }

    //Luồng giao diện có thể là STA (tuỳ bản Windows), không được chờ tác vụ WinRT ở đó: chạy ở luồng riêng (MTA) rồi đợi. Lỗi bất kỳ coi như không đổi được.
    template <typename Func>
    bool RunInMta(Func func)
    {
        bool result = false;
        std::thread([&]
        {
            try
            {
                winrt::init_apartment(winrt::apartment_type::multi_threaded);
                result = func(StartupTask::GetAsync(StoreApp::STARTUP_TASK_ID).get());
            }
            catch (...)
            {
                result = false;
            }
        }).join();
        return result;
    }
}

bool StoreApp::IsStartupEnabled()
{
    return RunInMta([](const StartupTask& task) { return IsOn(task.State()); });
}

bool StoreApp::SetStartup(bool enable)
{
    return RunInMta([enable](const StartupTask& task)
    {
        if (enable)
            return IsOn(task.State()) || IsOn(task.RequestEnableAsync().get());
        task.Disable();
        return !IsOn(task.State());
    });
}

std::wstring StoreApp::PackageDataDir()
{
    std::wstring result;
    PWSTR local = nullptr;
    if (IsPackaged() && SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local)))
        result = std::wstring(local) + L"\\Packages\\" + PackageFamily() + L"\\LocalState";
    CoTaskMemFree(local);
    return result;
}

std::wstring StoreApp::RealDataDir(const std::wstring& config_dir)
{
    PWSTR roaming = nullptr;
    PWSTR local = nullptr;
    std::wstring result = config_dir;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &roaming))
        && SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local)))
    {
        const std::wstring prefix = std::wstring(roaming) + L"\\";
        if (_wcsnicmp(config_dir.c_str(), prefix.c_str(), prefix.size()) == 0)
        {
            const std::wstring real = std::wstring(local) + L"\\Packages\\" + PackageFamily() + L"\\LocalCache\\Roaming\\" + config_dir.substr(prefix.size());
            if (GetFileAttributesW((real + L"config.ini").c_str()) != INVALID_FILE_ATTRIBUTES)
                result = real;
        }
    }
    CoTaskMemFree(roaming);
    CoTaskMemFree(local);
    return result;
}
