#pragma once
////////////////////////////////////////////////////////////////////////////////////////////////////
// UpdateInstall.h - Cài bản cập nhật tại chỗ rồi tự mở lại (APP_INTEGRITY 2.7, 2.7.2; không phụ thuộc MFC).
//
// Nơi gọi: TsuTramon.cpp, sau khi UpdateDownload::DownloadPackage đã tải gói vào WorkDir() và SHA-256 khớp
// giá trị trong version_signed.xml. Kiểm thử: tests/UpdateInstallTests.cpp (job "Kiểm thử C++", gói phát hành thật).
//
// Các bước (sai ở bước nào thì bản đang chạy giữ nguyên):
//   1. Mở gói chỉ cho đọc và giữ handle tới khi giải nén xong; băm lại qua chính handle đó.
//   2. Giải nén bằng tar.exe của Windows (đường dẫn tuyệt đối, không cửa sổ) vào thư mục tạm CÙNG ổ với chương trình.
//   3. Kiểm gói: có TsuTramon.exe, cùng kiến trúc, đúng phiên bản đã ký và mới hơn bản đang chạy, không liên kết,
//      không chứa tệp dữ liệu người dùng.
//   4. Đổi từng tệp: tệp cũ chuyển vào thư mục lùi, tệp mới chuyển vào chỗ cũ (Windows cho đổi tên exe đang chạy).
//      TsuTramon.exe đổi sau cùng. Lỗi giữa chừng thì hoàn tác toàn bộ.
//   5. Mở bản mới kèm "--cho-thoat <pid>": bản mới chờ bản cũ thoát hẳn rồi mới chạy, và dọn thư mục tạm.
// Mất điện giữa bước 4: lần mở sau RecoverInterrupted() trả lại các tệp cũ. TsuTramon.exe đã đổi nghĩa là mọi tệp đã đổi (nó luôn
// sau cùng): khi đó chỉ dọn thư mục tạm, không trả tệp cũ đè lên bản mới đang chạy.
// InstallLock: chỉ một tiến trình được cài hoặc khôi phục trong một thư mục, kể cả khác phiên Windows hay khác quyền.
// Bản do Scoop/winget/Microsoft Store quản lý KHÔNG tự ghi đè (IsPackageManaged).
////////////////////////////////////////////////////////////////////////////////////////////////////

#include <windows.h>
#include <atomic>
#include <string>
#include <vector>
#include "StoreApp.h"
#include "UpdateSecurity.h"

#pragma comment(lib, "version.lib")
#pragma comment(lib, "user32.lib")      //CharLowerBuffW
#pragma comment(lib, "advapi32.lib")    //Registry

namespace UpdateInstall
{
    enum class Result
    {
        Ok,
        PackageChanged,     //Gói trên đĩa không còn khớp SHA-256 đã ký
        ExtractFailed,      //Không có tar.exe hoặc giải nén lỗi
        BadPackage,         //Thiếu exe, sai kiến trúc, có liên kết hoặc tệp dữ liệu người dùng
        WrongVersion,       //Phiên bản trong gói khác bản kê đã ký hoặc không mới hơn bản đang chạy
        SwapFailed          //Không thay được tệp; đã hoàn tác
    };

    inline const wchar_t* ResultName(Result r)
    {
        switch (r)
        {
        case Result::Ok: return L"Ok";
        case Result::PackageChanged: return L"PackageChanged";
        case Result::ExtractFailed: return L"ExtractFailed";
        case Result::BadPackage: return L"BadPackage";
        case Result::WrongVersion: return L"WrongVersion";
        case Result::SwapFailed: return L"SwapFailed";
        }
        return L"?";
    }

    inline constexpr const wchar_t* EXE_NAME = L"TsuTramon.exe";
    inline constexpr const wchar_t* PACKAGE_ROOT = L"TsuTramon";            //Thư mục gốc trong gói zip
    inline constexpr const wchar_t* WAIT_ARGUMENT = L"--cho-thoat";
    inline constexpr DWORD WAIT_PREVIOUS_MS = 600000;     //Bản cũ có thể đang chờ người dùng đóng một hộp thoại; có trần phòng pid bị dùng lại
    inline constexpr size_t MAX_PACKAGE_FILES = 5000;
    //Mục của bộ cài trong danh sách ứng dụng của Windows; mã là AppId trong packaging/windows/tsutramon.iss
    inline constexpr const wchar_t* UNINSTALL_KEY = L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\{A3D7C1E4-52B8-4F0E-9B6D-1C8E47F2A905}_is1";

    //Mọi đường dẫn thư mục trong tệp này kết thúc bằng '\'
    inline std::wstring WorkDir(const std::wstring& app_dir) { return app_dir + L".tsutramon-cap-nhat\\"; }

    namespace Detail
    {
        inline std::wstring StageDir(const std::wstring& app_dir) { return WorkDir(app_dir) + L"moi\\"; }
        inline std::wstring BackupDir(const std::wstring& app_dir) { return WorkDir(app_dir) + L"cu\\"; }
        //Có tệp này = đã thay đủ mọi tệp; thư mục lùi chỉ còn chờ dọn
        inline std::wstring DoneMark(const std::wstring& app_dir) { return WorkDir(app_dir) + L"xong"; }

        inline bool Exists(const std::wstring& path) { return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES; }

        inline bool IsRealDirectory(const std::wstring& path)
        {
            DWORD attr = GetFileAttributesW(path.c_str());
            return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) && !(attr & FILE_ATTRIBUTE_REPARSE_POINT);
        }

        inline std::wstring ToLower(std::wstring text)
        {
            CharLowerBuffW(&text[0], static_cast<DWORD>(text.size()));
            return text;
        }

        inline std::wstring WithoutSlash(const std::wstring& dir) { return dir.substr(0, dir.size() - 1); }

        //Liệt kê tệp (đường dẫn tương đối) và thư mục con; trả về false nếu gặp liên kết, quá nhiều mục hoặc lỗi đọc
        inline bool ListTree(const std::wstring& root, const std::wstring& rel, std::vector<std::wstring>& files, int depth = 0)
        {
            if (depth > 16)
                return false;
            WIN32_FIND_DATAW data{};
            HANDLE find = FindFirstFileW((root + rel + L"*").c_str(), &data);
            if (find == INVALID_HANDLE_VALUE)
                return false;
            bool ok = true;
            do
            {
                const std::wstring name = data.cFileName;
                if (name == L"." || name == L"..")
                    continue;
                if (data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
                    ok = false;
                else if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                    ok = ListTree(root, rel + name + L"\\", files, depth + 1);
                else
                    files.push_back(rel + name);
                if (files.size() > MAX_PACKAGE_FILES)
                    ok = false;
            } while (ok && FindNextFileW(find, &data));
            FindClose(find);
            return ok;
        }

        //Xoá cây thư mục; gặp liên kết thì chỉ gỡ liên kết, không đi vào đích
        inline bool RemoveTree(const std::wstring& dir)
        {
            const DWORD attr = GetFileAttributesW(WithoutSlash(dir).c_str());
            if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_REPARSE_POINT))
                return RemoveDirectoryW(WithoutSlash(dir).c_str()) != FALSE;
            WIN32_FIND_DATAW data{};
            HANDLE find = FindFirstFileW((dir + L"*").c_str(), &data);
            if (find != INVALID_HANDLE_VALUE)
            {
                do
                {
                    const std::wstring name = data.cFileName;
                    if (name == L"." || name == L"..")
                        continue;
                    const std::wstring path = dir + name;
                    const bool is_dir = (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
                    const bool is_link = (data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
                    if (is_dir && !is_link)
                    {
                        RemoveTree(path + L"\\");
                    }
                    else if (is_dir)
                    {
                        RemoveDirectoryW(path.c_str());
                    }
                    else
                    {
                        if (data.dwFileAttributes & FILE_ATTRIBUTE_READONLY)
                            SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_NORMAL);
                        DeleteFileW(path.c_str());
                    }
                } while (FindNextFileW(find, &data));
                FindClose(find);
            }
            return RemoveDirectoryW(WithoutSlash(dir).c_str()) != FALSE;
        }

        //Tạo các thư mục cha của root + rel (chỉ phần rel)
        inline bool MakeParents(const std::wstring& root, const std::wstring& rel)
        {
            for (size_t pos = rel.find(L'\\'); pos != std::wstring::npos; pos = rel.find(L'\\', pos + 1))
            {
                const std::wstring dir = root + rel.substr(0, pos);
                if (!CreateDirectoryW(dir.c_str(), nullptr) && !IsRealDirectory(dir))
                    return false;
            }
            return true;
        }

        //Chuyển tệp trong cùng ổ; thử lại vì phần mềm diệt virus hay giữ tệp vừa giải nén trong chốc lát
        inline bool MoveWithRetry(const std::wstring& from, const std::wstring& to, DWORD flags = 0)
        {
            for (int attempt = 0; attempt < 10; attempt++)
            {
                if (MoveFileExW(from.c_str(), to.c_str(), flags | MOVEFILE_WRITE_THROUGH))
                    return true;
                const DWORD error = GetLastError();
                if (error != ERROR_SHARING_VIOLATION && error != ERROR_ACCESS_DENIED && error != ERROR_LOCK_VIOLATION)
                    return false;
                Sleep(100);
            }
            return false;
        }

        inline std::wstring HashHandle(HANDLE file)
        {
            UpdateSecurity::Sha256Stream hasher;
            if (!hasher.IsValid())
                return std::wstring();
            std::vector<char> buffer(64 * 1024);
            DWORD read{};
            for (;;)
            {
                if (!ReadFile(file, buffer.data(), static_cast<DWORD>(buffer.size()), &read, nullptr))
                    return std::wstring();
                if (read == 0)
                    return hasher.FinishHex();
                if (!hasher.Update(buffer.data(), read))
                    return std::wstring();
            }
        }

        //tar.exe đi kèm Windows 10 1803 trở lên. Tiến trình 32-bit trên Windows 64-bit phải qua Sysnative.
        inline std::wstring TarPath()
        {
            wchar_t windows_dir[MAX_PATH]{};
            const UINT len = GetSystemWindowsDirectoryW(windows_dir, MAX_PATH);
            if (len == 0 || len >= MAX_PATH)
                return std::wstring();
            BOOL wow64 = FALSE;
            IsWow64Process(GetCurrentProcess(), &wow64);
            const std::wstring path = std::wstring(windows_dir) + (wow64 ? L"\\Sysnative\\tar.exe" : L"\\System32\\tar.exe");
            return Exists(path) ? path : std::wstring();
        }

        //Giải nén work_dir\zip_name vào work_dir\moi. Dùng tên tương đối ASCII: đường dẫn người dùng có dấu không qua tar.
        inline bool ExtractZip(const std::wstring& work_dir, const std::wstring& zip_name)
        {
            const std::wstring tar = TarPath();
            if (tar.empty() || !CreateDirectoryW((work_dir + L"moi").c_str(), nullptr))
                return false;
            std::wstring command = L"tar.exe -xf \"" + zip_name + L"\" -C moi";
            STARTUPINFOW startup{};
            startup.cb = sizeof(startup);
            PROCESS_INFORMATION process{};
            if (!CreateProcessW(tar.c_str(), &command[0], nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, work_dir.c_str(), &startup, &process))
                return false;
            DWORD exit_code = 1;
            if (WaitForSingleObject(process.hProcess, 120000) == WAIT_OBJECT_0)
            {
                GetExitCodeProcess(process.hProcess, &exit_code);
            }
            else
            {
                TerminateProcess(process.hProcess, 1);
                WaitForSingleObject(process.hProcess, 5000);
            }
            CloseHandle(process.hThread);
            CloseHandle(process.hProcess);
            return exit_code == 0;
        }

        //Trường Machine trong tiêu đề PE; 0 nếu không phải tệp PE
        inline WORD PeMachine(const std::wstring& path)
        {
            HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
            if (file == INVALID_HANDLE_VALUE)
                return 0;
            WORD machine = 0;
            IMAGE_DOS_HEADER dos{};
            DWORD read{};
            if (ReadFile(file, &dos, sizeof(dos), &read, nullptr) && read == sizeof(dos) && dos.e_magic == IMAGE_DOS_SIGNATURE
                && SetFilePointer(file, dos.e_lfanew, nullptr, FILE_BEGIN) != INVALID_SET_FILE_POINTER)
            {
                struct { DWORD signature; IMAGE_FILE_HEADER header; } nt{};
                if (ReadFile(file, &nt, sizeof(nt), &read, nullptr) && read == sizeof(nt) && nt.signature == IMAGE_NT_SIGNATURE)
                    machine = nt.header.Machine;
            }
            CloseHandle(file);
            return machine;
        }

        //FILEVERSION dạng số "a.b.c.d"; rỗng nếu tệp không có thông tin phiên bản
        inline std::wstring NumericFileVersion(const std::wstring& path)
        {
            DWORD ignored{};
            const DWORD size = GetFileVersionInfoSizeW(path.c_str(), &ignored);
            if (size == 0)
                return std::wstring();
            std::vector<BYTE> data(size);
            VS_FIXEDFILEINFO* info = nullptr;
            UINT info_size{};
            if (!GetFileVersionInfoW(path.c_str(), 0, size, data.data())
                || !VerQueryValueW(data.data(), L"\\", reinterpret_cast<void**>(&info), &info_size) || info == nullptr || info_size < sizeof(*info))
                return std::wstring();
            return std::to_wstring(HIWORD(info->dwFileVersionMS)) + L"." + std::to_wstring(LOWORD(info->dwFileVersionMS)) + L"."
                + std::to_wstring(HIWORD(info->dwFileVersionLS)) + L"." + std::to_wstring(LOWORD(info->dwFileVersionLS));
        }

        inline bool IsUserDataFile(const std::wstring& rel)
        {
            for (const wchar_t* name : { L"config.ini", L"global_cfg.ini", L"history_traffic.dat", L"error.log" })
            {
                if (_wcsicmp(rel.c_str(), name) == 0)
                    return true;
            }
            return _wcsnicmp(rel.c_str(), L"plugins\\", 8) == 0;
        }

        //Đã thay đủ mọi tệp: có dấu, hoặc TsuTramon.exe (luôn đổi sau cùng) có mặt ở cả hai nơi
        inline bool SwapCompleted(const std::wstring& app_dir)
        {
            return Exists(DoneMark(app_dir)) || (Exists(BackupDir(app_dir) + EXE_NAME) && Exists(app_dir + EXE_NAME));
        }

        inline bool CreateDoneMark(const std::wstring& app_dir)
        {
            HANDLE mark = CreateFileW(DoneMark(app_dir).c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (mark == INVALID_HANDLE_VALUE)
                return false;
            CloseHandle(mark);
            return true;
        }

        //Đang đổi tệp: thoát ứng dụng lúc này sẽ để lại bản cài dở
        inline std::atomic<bool> g_swapping{ false };
        //Ứng dụng đang thoát: không bắt đầu đổi tệp nữa
        inline std::atomic<bool> g_exiting{ false };

        //Trả lại mọi tệp trong thư mục lùi về chỗ cũ, ghi đè tệp mới đã đặt vào. Install không bao giờ lùi tệp dữ liệu người dùng,
        //nên tệp như vậy trong thư mục lùi là lạ: không chép ra.
        inline bool RestoreBackup(const std::wstring& app_dir)
        {
            const std::wstring backup = BackupDir(app_dir);
            if (!IsRealDirectory(WithoutSlash(backup)))
                return true;
            std::vector<std::wstring> files;
            if (!ListTree(backup, L"", files))
                return false;
            //Trả TsuTramon.exe trước: đứt giữa chừng thì SwapCompleted() vẫn thấy là chưa xong và lần sau trả tiếp
            for (auto& rel : files)
            {
                if (_wcsicmp(rel.c_str(), EXE_NAME) == 0)
                    std::swap(rel, files.front());
            }
            bool ok = true;
            for (const auto& rel : files)
            {
                if (IsUserDataFile(rel))
                    continue;
                if (!MakeParents(app_dir, rel) || !MoveWithRetry(backup + rel, app_dir + rel, MOVEFILE_REPLACE_EXISTING))
                {
                    //Exe chưa trả được thì không đụng tệp khác: exe mới không đi với tệp cũ
                    if (_wcsicmp(rel.c_str(), EXE_NAME) == 0)
                        return false;
                    ok = false;
                }
            }
            return ok;
        }
    }

    //Bản cài qua Scoop hoặc winget: trình quản lý gói giữ tệp, app không tự ghi đè (APP_INTEGRITY 2.7)
    inline bool IsScoopManaged(const std::wstring& app_dir)
    {
        const std::wstring lower = Detail::ToLower(app_dir);
        return lower.find(L"\\scoop\\apps\\") != std::wstring::npos
            || (Detail::Exists(app_dir + L"manifest.json") && Detail::Exists(app_dir + L"install.json"));
    }
    inline bool IsStoreManaged(const std::wstring& app_dir)
    {
        return StoreApp::IsPackaged() || Detail::ToLower(app_dir).find(L"\\windowsapps\\") != std::wstring::npos;
    }
    inline bool IsPackageManaged(const std::wstring& app_dir)
    {
        const std::wstring lower = Detail::ToLower(app_dir);
        return IsStoreManaged(app_dir) || IsScoopManaged(app_dir) || lower.find(L"\\winget\\packages\\") != std::wstring::npos
            || lower.find(L"\\winget\\links\\") != std::wstring::npos;
    }

    //Giữ một tệp mở độc quyền trong thư mục chương trình suốt lúc cài hoặc khôi phục; Windows tự xoá tệp khi tiến trình kết thúc
    class InstallLock
    {
    public:
        explicit InstallLock(const std::wstring& app_dir)
        {
            m_file = CreateFileW((app_dir + L".tsutramon-cap-nhat.khoa").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                FILE_ATTRIBUTE_HIDDEN | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
        }
        ~InstallLock()
        {
            if (m_file != INVALID_HANDLE_VALUE)
                CloseHandle(m_file);
        }
        InstallLock(const InstallLock&) = delete;
        InstallLock& operator=(const InstallLock&) = delete;
        //false: tiến trình khác đang giữ, hoặc thư mục không ghi được (khi đó cũng không có gì để cài hay khôi phục)
        bool Held() const { return m_file != INVALID_HANDLE_VALUE; }

    private:
        HANDLE m_file{ INVALID_HANDLE_VALUE };
    };

    //Gọi trước khi thoát ứng dụng: chờ luồng cài đổi xong tệp (thường dưới một giây).
    //exiting: chắc chắn thoát, nên luồng cài chưa kịp đổi tệp thì không bắt đầu nữa (tắt máy còn có thể bị huỷ: false)
    inline void WaitForSwap(bool exiting, DWORD timeout_ms = 15000)
    {
        if (exiting)
            Detail::g_exiting = true;
        for (DWORD waited = 0; Detail::g_swapping && waited < timeout_ms; waited += 50)
            Sleep(50);
    }

    //Tạo thư mục tạm trống trong thư mục chương trình; false nếu không ghi được (nơi gọi dùng đường tải về Downloads)
    inline bool PrepareWorkDir(const std::wstring& app_dir)
    {
        if (app_dir.empty() || app_dir.back() != L'\\')
            return false;
        const std::wstring work = WorkDir(app_dir);
        if (Detail::Exists(Detail::WithoutSlash(work)))
        {
            if (!Detail::IsRealDirectory(Detail::WithoutSlash(work)))
                return false;
            const std::wstring backup = Detail::BackupDir(app_dir);
            if (Detail::Exists(Detail::WithoutSlash(backup)))
            {
                //Bản lùi của lần trước chưa trả xong thì không được xoá
                if (!Detail::SwapCompleted(app_dir) || (!Detail::Exists(Detail::DoneMark(app_dir)) && !Detail::CreateDoneMark(app_dir)))
                    return false;
                //Xoá bản lùi trước dấu "xong": còn sót tệp mà mất dấu thì lần mở sau sẽ trả nhầm tệp cũ
                Detail::RemoveTree(backup);
                if (Detail::Exists(Detail::WithoutSlash(backup)))
                    return false;
            }
            Detail::RemoveTree(work);
        }
        if (!CreateDirectoryW(Detail::WithoutSlash(work).c_str(), nullptr))
            return false;
        SetFileAttributesW(Detail::WithoutSlash(work).c_str(), FILE_ATTRIBUTE_HIDDEN);
        return true;
    }

    //Gọi lúc khởi động, sau khi chắc chắn không còn bản nào khác đang chạy: lần cập nhật trước dở dang thì trả tệp cũ,
    //đã xong thì chỉ dọn. Trả về false nếu còn tệp chưa trả lại được (giữ nguyên thư mục lùi để lần sau thử tiếp).
    inline bool RecoverInterrupted(const std::wstring& app_dir)
    {
        const std::wstring work = WorkDir(app_dir);
        if (app_dir.empty() || !Detail::IsRealDirectory(Detail::WithoutSlash(work)))
            return true;
        if (Detail::SwapCompleted(app_dir))
        {
            //Đặt dấu trước rồi dọn thư mục lùi: còn sót tệp nào (diệt virus đang giữ) thì lần sau vẫn biết là đã xong
            const std::wstring backup = Detail::BackupDir(app_dir);
            if (!Detail::Exists(Detail::DoneMark(app_dir)) && !Detail::CreateDoneMark(app_dir))
                return false;
            for (int attempt = 0; attempt < 5 && Detail::Exists(Detail::WithoutSlash(backup)) && !Detail::RemoveTree(backup); attempt++)
                Sleep(100);
            if (Detail::Exists(Detail::WithoutSlash(backup)))
                return true;
        }
        else if (!Detail::RestoreBackup(app_dir))
        {
            return false;
        }
        Detail::RemoveTree(work);
        return true;
    }

    //Hoàn tác một lần cài đã xong (dùng khi không mở được bản mới, nên TsuTramon.exe mới không bị giữ)
    inline bool Rollback(const std::wstring& app_dir)
    {
        //Xoá dấu "xong" trước khi trả exe: đứt trước lúc trả exe thì giữ trọn bản mới, đứt sau đó thì lần mở sau trả tiếp
        const std::wstring mark = Detail::DoneMark(app_dir);
        if (!DeleteFileW(mark.c_str()) && Detail::Exists(mark))
            return false;
        Detail::g_swapping = true;
        const bool restored = Detail::RestoreBackup(app_dir);
        Detail::g_swapping = false;
        if (!restored)
            return false;
        Detail::RemoveTree(WorkDir(app_dir));
        return true;
    }

    //Cài gói work_dir\zip_name vào app_dir. signed_version, signed_sha256: từ version_signed.xml đã kiểm chữ ký.
    //self_exe: tệp đang chạy, để so kiến trúc. Ok: tệp mới đã ở đúng chỗ, bản lùi còn trong thư mục tạm.
    inline Result Install(const std::wstring& app_dir, const std::wstring& zip_name, const std::wstring& signed_version,
        const std::wstring& signed_sha256, const std::wstring& running_version, const std::wstring& self_exe)
    {
        using namespace Detail;
        const std::wstring work = WorkDir(app_dir);
        auto fail = [&](Result r) { RemoveTree(work); return r; };

        //1-2. Giữ handle (chỉ chia sẻ đọc) từ lúc băm tới lúc giải nén xong để gói không bị thay ở giữa
        HANDLE zip = CreateFileW((work + zip_name).c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (zip == INVALID_HANDLE_VALUE)
            return fail(Result::PackageChanged);
        const std::wstring actual = HashHandle(zip);
        if (actual.empty() || !UpdateSecurity::IsSha256Hex(signed_sha256) || !UpdateSecurity::Sha256Equals(actual, signed_sha256))
        {
            CloseHandle(zip);
            return fail(Result::PackageChanged);
        }
        const bool extracted = ExtractZip(work, zip_name);
        CloseHandle(zip);
        if (!extracted)
            return fail(Result::ExtractFailed);

        //3. Kiểm nội dung gói
        const std::wstring source = StageDir(app_dir) + PACKAGE_ROOT + L"\\";
        const std::wstring new_exe = source + EXE_NAME;
        std::vector<std::wstring> files;
        if (!IsRealDirectory(WithoutSlash(source)) || !ListTree(source, L"", files) || !Exists(new_exe))
            return fail(Result::BadPackage);
        for (const auto& rel : files)
        {
            if (IsUserDataFile(rel))
                return fail(Result::BadPackage);
        }
        const WORD machine = PeMachine(new_exe);
        if (machine == 0 || machine != PeMachine(self_exe))
            return fail(Result::BadPackage);
        const std::wstring package_version = NumericFileVersion(new_exe);
        if (package_version.empty() || UpdateSecurity::CompareVersion(package_version, signed_version) != 0
            || UpdateSecurity::CompareVersion(package_version, running_version) <= 0)
            return fail(Result::WrongVersion);

        //4. Đổi tệp, TsuTramon.exe sau cùng
        const std::wstring backup = BackupDir(app_dir);
        if (!CreateDirectoryW(WithoutSlash(backup).c_str(), nullptr))
            return fail(Result::SwapFailed);
        for (size_t i = 0; i + 1 < files.size(); i++)
        {
            if (_wcsicmp(files[i].c_str(), EXE_NAME) == 0)
            {
                std::swap(files[i], files.back());
                break;
            }
        }
        //Chuyển exe mới ra cạnh trước: phần chờ diệt virus nhả tệp nằm ở đây, nên lúc đổi exe chỉ còn hai lần đổi tên liền nhau
        const std::wstring ready_exe = work + EXE_NAME;
        if (!MoveWithRetry(new_exe, ready_exe))
            return fail(Result::SwapFailed);
        std::vector<std::wstring> added;    //Tệp mới không có bản cũ: hoàn tác là xoá
        bool ok = true;
        g_swapping = true;
        if (g_exiting)      //đọc sau khi đặt g_swapping: hoặc bên thoát thấy cờ và chờ, hoặc ở đây thấy đang thoát
        {
            g_swapping = false;
            return fail(Result::SwapFailed);
        }
        for (const auto& rel : files)
        {
            const std::wstring target = app_dir + rel;
            if (Exists(target))
                ok = MakeParents(backup, rel) && MoveWithRetry(target, backup + rel);
            else
                added.push_back(rel);
            ok = ok && MakeParents(app_dir, rel) && MoveWithRetry(&rel == &files.back() ? ready_exe : source + rel, target);
            if (!ok)
                break;
        }
        ok = ok && CreateDoneMark(app_dir);
        if (!ok)
        {
            //Trả tệp cũ trước, xoá tệp mới thêm sau: đứt ở giữa thì bản mới (nếu exe chưa trả được) vẫn đủ tệp
            if (RestoreBackup(app_dir))
            {
                for (const auto& rel : added)
                    DeleteFileW((app_dir + rel).c_str());
                RemoveTree(work);
            }
            g_swapping = false;
            return Result::SwapFailed;
        }
        g_swapping = false;
        return Result::Ok;
    }

    //Bản cài bằng bộ cài mà tự cập nhật tại chỗ thì số phiên bản trong danh sách ứng dụng của Windows còn cũ: ghi lại cho đúng.
    //Chỉ khi mục đó trỏ tới chính thư mục này; bản di động không có mục nên không làm gì. Trả về true nếu có sửa.
    inline bool SyncInstalledVersion(const std::wstring& app_dir, const std::wstring& version, const wchar_t* key_path = UNINSTALL_KEY)
    {
        HKEY key{};
        if (RegOpenKeyExW(HKEY_CURRENT_USER, key_path, 0, KEY_QUERY_VALUE | KEY_SET_VALUE, &key) != ERROR_SUCCESS)
            return false;
        auto read = [key](const wchar_t* name)
        {
            wchar_t buffer[1024]{};
            DWORD size = sizeof(buffer);
            const bool ok = RegGetValueW(key, nullptr, name, RRF_RT_REG_SZ, nullptr, buffer, &size) == ERROR_SUCCESS;
            return ok ? std::wstring(buffer) : std::wstring();
        };
        std::wstring location = read(L"InstallLocation");
        if (!location.empty() && location.back() != L'\\')
            location += L'\\';
        bool changed = false;
        if (!location.empty() && Detail::ToLower(location) == Detail::ToLower(app_dir) && read(L"DisplayVersion") != version)
        {
            const DWORD bytes = static_cast<DWORD>((version.size() + 1) * sizeof(wchar_t));
            changed = RegSetValueExW(key, L"DisplayVersion", 0, REG_SZ, reinterpret_cast<const BYTE*>(version.c_str()), bytes) == ERROR_SUCCESS;
        }
        RegCloseKey(key);
        return changed;
    }

    //Mở exe kèm "--cho-thoat <pid của tiến trình này>"
    inline bool LaunchNewVersion(const std::wstring& exe, const std::wstring& app_dir)
    {
        std::wstring command = L"\"" + exe + L"\" " + WAIT_ARGUMENT + L" " + std::to_wstring(GetCurrentProcessId());
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        PROCESS_INFORMATION process{};
        if (!CreateProcessW(exe.c_str(), &command[0], nullptr, nullptr, FALSE, 0, nullptr, app_dir.c_str(), &startup, &process))
            return false;
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
        return true;
    }

    //Đọc pid sau "--cho-thoat"; 0 nếu không có hoặc sai dạng
    inline DWORD ParseWaitPid(int argc, const wchar_t* const* argv)
    {
        for (int i = 1; i + 1 < argc; i++)
        {
            if (wcscmp(argv[i], WAIT_ARGUMENT) != 0)
                continue;
            const std::wstring value = argv[i + 1];
            if (value.empty() || value.size() > 10 || value.find_first_not_of(L"0123456789") != std::wstring::npos)
                return 0;
            const unsigned long long pid = _wcstoui64(value.c_str(), nullptr, 10);
            return pid > MAXDWORD ? 0 : static_cast<DWORD>(pid);
        }
        return 0;
    }

    //Bản mới gọi đầu tiên khi khởi động: chờ bản cũ lưu cấu hình và thoát. Tiến trình đã thoát thì trả về ngay.
    inline bool WaitForPreviousInstance(DWORD pid, DWORD timeout_ms = WAIT_PREVIOUS_MS)
    {
        if (pid == 0 || pid == GetCurrentProcessId())
            return true;
        HANDLE process = OpenProcess(SYNCHRONIZE, FALSE, pid);
        if (process == nullptr)
            return true;
        const bool exited = WaitForSingleObject(process, timeout_ms) == WAIT_OBJECT_0;
        CloseHandle(process);
        return exited;
    }
}
