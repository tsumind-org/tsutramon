#include "stdafx.h"
#include "DiskMonitor.h"
#include <Wbemidl.h>
#include <comdef.h>
#include <atlbase.h>
#pragma comment(lib, "wbemuuid.lib")

namespace
{
    void ReadSystemDrive(DiskHealth::Sample& sample)
    {
        wchar_t windows_dir[MAX_PATH]{};
        const UINT len = GetSystemWindowsDirectoryW(windows_dir, MAX_PATH);
        if (len < 3 || len >= MAX_PATH)
            return;
        const std::wstring root(windows_dir, 3);
        ULARGE_INTEGER available{}, total{};
        if (GetDiskFreeSpaceExW(root.c_str(), &available, &total, nullptr))
        {
            sample.free_bytes = available.QuadPart;
            sample.total_bytes = total.QuadPart;
        }
    }

    //MSFT_PhysicalDisk trong không gian tên Storage: đọc được bằng quyền người dùng thường
    void ReadPhysicalDisks(DiskHealth::Sample& sample)
    {
        CComPtr<IWbemLocator> locator;
        if (FAILED(locator.CoCreateInstance(CLSID_WbemLocator, nullptr, CLSCTX_INPROC_SERVER)))
            return;
        CComPtr<IWbemServices> services;
        if (FAILED(locator->ConnectServer(CComBSTR(L"ROOT\\Microsoft\\Windows\\Storage"), nullptr, nullptr, nullptr, WBEM_FLAG_CONNECT_USE_MAX_WAIT, nullptr, nullptr, &services)))
            return;
        if (FAILED(CoSetProxyBlanket(services, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, nullptr, RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE,
            nullptr, EOAC_NONE)))
            return;
        CComPtr<IEnumWbemClassObject> rows;
        if (FAILED(services->ExecQuery(CComBSTR(L"WQL"), CComBSTR(L"SELECT FriendlyName, HealthStatus, ObjectId FROM MSFT_PhysicalDisk"),
            WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY, nullptr, &rows)))
            return;
        for (int i = 0; i < 64; ++i)
        {
            CComPtr<IWbemClassObject> row;
            ULONG returned = 0;
            if (rows->Next(10000, 1, &row, &returned) != WBEM_S_NO_ERROR || returned == 0)
                break;
            DiskHealth::Disk disk;
            CComVariant name, health, id;
            if (SUCCEEDED(row->Get(L"FriendlyName", 0, &name, nullptr, nullptr)) && name.vt == VT_BSTR && name.bstrVal != nullptr)
                disk.name = name.bstrVal;
            if (SUCCEEDED(row->Get(L"HealthStatus", 0, &health, nullptr, nullptr)) && SUCCEEDED(health.ChangeType(VT_I4)))
                disk.health = DiskHealth::HealthFromCode(health.lVal);
            if (SUCCEEDED(row->Get(L"ObjectId", 0, &id, nullptr, nullptr)) && id.vt == VT_BSTR && id.bstrVal != nullptr)
                disk.id = id.bstrVal;
            sample.disks.push_back(disk);
        }
    }

    std::wstring ReadRegString(HKEY key, const wchar_t* sub_key, const wchar_t* value)
    {
        wchar_t buffer[1024]{};
        DWORD size = sizeof(buffer);
        if (RegGetValueW(key, sub_key, value, RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ, nullptr, buffer, &size) != ERROR_SUCCESS)
            return std::wstring();
        return buffer;
    }

    //Mỗi bản phân phối WSL 2 đăng ký thư mục chứa đĩa ảo của nó. Chỉ đọc kích thước, không mở tệp (DISK_AND_WSL_SAFETY D2.1).
    void ReadWslDisks(DiskHealth::Sample& sample)
    {
        HKEY lxss{};
        if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Lxss", 0, KEY_READ, &lxss) != ERROR_SUCCESS)
            return;
        for (DWORD i = 0; i < 64; ++i)
        {
            wchar_t name[256]{};
            DWORD name_len = ARRAYSIZE(name);
            if (RegEnumKeyExW(lxss, i, name, &name_len, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS)
                break;
            std::wstring dir = ReadRegString(lxss, name, L"BasePath");
            std::wstring file = ReadRegString(lxss, name, L"VhdFileName");
            if (dir.empty())
                continue;
            if (file.empty())
                file = L"ext4.vhdx";
            if (dir.back() != L'\\')
                dir += L'\\';
            WIN32_FILE_ATTRIBUTE_DATA data{};
            if (GetFileAttributesExW((dir + file).c_str(), GetFileExInfoStandard, &data) && !(data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
                sample.vhdx.push_back({ dir + file, (static_cast<uint64_t>(data.nFileSizeHigh) << 32) | data.nFileSizeLow });
        }
        RegCloseKey(lxss);
    }
}

DiskHealth::Sample DiskMonitor::Read()
{
    DiskHealth::Sample sample;
    ReadSystemDrive(sample);
    ReadWslDisks(sample);
    const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (SUCCEEDED(com))
    {
        ReadPhysicalDisks(sample);
        CoUninitialize();
    }
    return sample;
}
