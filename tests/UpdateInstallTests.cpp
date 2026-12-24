// Kiểm thử cập nhật một chạm (tsutramon/UpdateInstall.h) với hai gói phát hành THẬT: cài 26.12.0101 đè lên 26.11.2502.
// Đủ 6 ca của APP_INTEGRITY 2.7 và luồng tự mở lại của 2.7.2. Cần mạng; chạy trong CI (build.yml). Chạy tay trên Windows:
//   cl /nologo /std:c++17 /EHsc /W4 /WX /utf-8 /I tsutramon tests\UpdateInstallTests.cpp /Fe:UpdateInstallTests.exe
//   UpdateInstallTests.exe tests\fixtures
// Tệp test tự đóng vai "bản mới" ở ca mở lại: chạy với --cho-thoat thì chờ tiến trình cha thoát rồi ghi tệp dấu.

#include "UpdateDownload.h"
#include "UpdateInstall.h"
#include <fstream>
#include <iostream>
#include <iterator>

using UpdateInstall::Result;

static int g_failed = 0;
static int g_passed = 0;

static void Check(bool cond, const char* expr, int line)
{
    if (cond)
    {
        g_passed++;
    }
    else
    {
        g_failed++;
        std::cerr << "THAT BAI (dong " << line << "): " << expr << "\n";
    }
}
#define CHECK(x) Check((x), #x, __LINE__)

static const wchar_t* const OLD_URL = L"https://github.com/tsumind-org/tsutramon/releases/download/v26.11.2502/tsutramon_26.11.2502_windows-x64.zip";
static const wchar_t* const OLD_SHA = L"65d4222c31bb540a2d857f9e0c4960f0478ff5048ef2eb3e2e9ce6ba85bbd899";
static const wchar_t* const NEW_URL = L"https://github.com/tsumind-org/tsutramon/releases/download/v26.12.0101/tsutramon_26.12.0101_windows-x64.zip";
static const wchar_t* const NEW_SHA = L"c3eb7ca3b9f79a53c3dfdfa78bb6a6f8b00471fc220abf5e662502654a52ac8d";
static const wchar_t* const NEW_X86_URL = L"https://github.com/tsumind-org/tsutramon/releases/download/v26.12.0101/tsutramon_26.12.0101_windows-x86.zip";
static const wchar_t* const NEW_X86_SHA = L"230f76fd3ad005756aa2eaf47111ceb827decc475b9a6ecd11591bfa67c63a5a";
static const wchar_t* const OLD_VERSION = L"26.11.2502";
static const wchar_t* const NEW_VERSION = L"26.12.0101";
static const wchar_t* const ZIP = L"goi.zip";

static std::wstring g_root;     //Thư mục tạm của lần chạy, tên có dấu và khoảng trắng để thử đường dẫn tiếng Việt
static std::wstring g_app;      //Bản cài giả trong g_root

static bool Exists(const std::wstring& path) { return UpdateInstall::Detail::Exists(path); }
static std::wstring VersionOf(const std::wstring& path) { return UpdateInstall::Detail::NumericFileVersion(path); }

static void WriteText(const std::wstring& path, const std::string& text)
{
    std::ofstream(path.c_str(), std::ios::binary) << text;
}
static std::string ReadText(const std::wstring& path)
{
    std::ifstream f(path.c_str(), std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
}

static bool Download(const wchar_t* url, const wchar_t* sha, const std::wstring& name)
{
    UpdateDownload::Options options;
    options.user_agent = L"tsutramon-tests";
    options.mark_of_the_web = false;
    for (int attempt = 0; attempt < 3; attempt++)
    {
        std::wstring saved, actual;
        if (UpdateDownload::DownloadPackage(url, sha, g_root, options, saved, actual) == UpdateDownload::Result::Ok)
            return MoveFileExW(saved.c_str(), (g_root + name).c_str(), MOVEFILE_REPLACE_EXISTING) != FALSE;
        Sleep(3000);
    }
    return false;
}

//Dựng lại bản cài 26.11.2502 với cấu hình, skin riêng và plugin của người dùng
static bool FreshInstall()
{
    if (Exists(UpdateInstall::Detail::WithoutSlash(g_app)))
        UpdateInstall::Detail::RemoveTree(g_app);
    const std::wstring temp = g_root + L"dung\\";
    if (Exists(g_root + L"dung"))
        UpdateInstall::Detail::RemoveTree(temp);
    CreateDirectoryW((g_root + L"dung").c_str(), nullptr);
    if (!CopyFileW((g_root + L"cu.zip").c_str(), (temp + ZIP).c_str(), FALSE) || !UpdateInstall::Detail::ExtractZip(temp, ZIP)
        || !MoveFileExW((temp + L"moi\\TsuTramon").c_str(), UpdateInstall::Detail::WithoutSlash(g_app).c_str(), 0))
        return false;
    WriteText(g_app + L"config.ini", "cau-hinh-nguoi-dung");
    WriteText(g_app + L"history_traffic.dat", "lich-su");
    CreateDirectoryW((g_app + L"skins\\SkinRieng").c_str(), nullptr);
    WriteText(g_app + L"skins\\SkinRieng\\skin.xml", "skin-rieng");
    CreateDirectoryW((g_app + L"plugins").c_str(), nullptr);
    WriteText(g_app + L"plugins\\rieng.dll", "plugin");
    return VersionOf(g_app + UpdateInstall::EXE_NAME) == L"26.11.2502.0";
}

static bool StagePackage(const std::wstring& zip)
{
    return UpdateInstall::PrepareWorkDir(g_app) && CopyFileW((g_root + zip).c_str(), (UpdateInstall::WorkDir(g_app) + ZIP).c_str(), FALSE);
}

static Result RunInstall(const wchar_t* version = NEW_VERSION, const wchar_t* sha = NEW_SHA, const wchar_t* running = OLD_VERSION)
{
    return UpdateInstall::Install(g_app, ZIP, version, sha, running, g_app + UpdateInstall::EXE_NAME);
}

static void CheckUserData()
{
    CHECK(ReadText(g_app + L"config.ini") == "cau-hinh-nguoi-dung");
    CHECK(ReadText(g_app + L"history_traffic.dat") == "lich-su");
    CHECK(ReadText(g_app + L"skins\\SkinRieng\\skin.xml") == "skin-rieng");
    CHECK(ReadText(g_app + L"plugins\\rieng.dll") == "plugin");
}

//Bản cũ còn nguyên, không sót thư mục tạm
static void CheckUntouched()
{
    CHECK(VersionOf(g_app + UpdateInstall::EXE_NAME) == L"26.11.2502.0");
    CHECK(!Exists(UpdateInstall::Detail::WithoutSlash(UpdateInstall::WorkDir(g_app))));
    CheckUserData();
}

static bool CancelAfterFirstBlock(unsigned long long done, unsigned long long, void*) { return done == 0; }

static void TestSixCases(const std::wstring& fixtures)
{
    std::wcout << L"(a) goi hop le\n";
    CHECK(FreshInstall());
    CHECK(StagePackage(L"moi.zip"));
    CHECK(RunInstall() == Result::Ok);
    CHECK(VersionOf(g_app + UpdateInstall::EXE_NAME) == L"26.12.101.0");
    CHECK(VersionOf(UpdateInstall::Detail::BackupDir(g_app) + UpdateInstall::EXE_NAME) == L"26.11.2502.0");
    CheckUserData();
    CHECK(UpdateInstall::RecoverInterrupted(g_app));    //đã xong: chỉ dọn, KHÔNG trả bản cũ
    CHECK(VersionOf(g_app + UpdateInstall::EXE_NAME) == L"26.12.101.0");
    CHECK(!Exists(UpdateInstall::Detail::WithoutSlash(UpdateInstall::WorkDir(g_app))));

    std::wcout << L"(b) SHA-256 sai\n";
    CHECK(FreshInstall());
    CHECK(StagePackage(L"moi.zip"));
    CHECK(RunInstall(NEW_VERSION, OLD_SHA) == Result::PackageChanged);
    CheckUntouched();
    CHECK(StagePackage(L"moi.zip"));
    { std::ofstream((UpdateInstall::WorkDir(g_app) + ZIP).c_str(), std::ios::binary | std::ios::app) << "x"; }
    CHECK(RunInstall() == Result::PackageChanged);
    CheckUntouched();

    std::wcout << L"(c) chu ky sai\n";
    const std::string xml = ReadText(fixtures + L"\\version_signed.xml");
    const std::string sig = ReadText(fixtures + L"\\version_signed.xml.sig");
    CHECK(UpdateSecurity::VerifySignature(xml, sig));
    CHECK(!UpdateSecurity::VerifySignature(xml + " ", sig));

    std::wcout << L"(d) phien ban khong moi hon\n";
    CHECK(StagePackage(L"moi.zip"));
    CHECK(RunInstall(NEW_VERSION, NEW_SHA, NEW_VERSION) == Result::WrongVersion);
    CheckUntouched();
    CHECK(StagePackage(L"moi.zip"));
    CHECK(RunInstall(NEW_VERSION, NEW_SHA, L"26.12.0201") == Result::WrongVersion);
    CheckUntouched();

    std::wcout << L"(e) huy giua chung\n";
    CHECK(UpdateInstall::PrepareWorkDir(g_app));
    UpdateDownload::Options options;
    options.user_agent = L"tsutramon-tests";
    options.progress = CancelAfterFirstBlock;
    std::wstring saved, actual;
    CHECK(UpdateDownload::DownloadPackage(NEW_URL, NEW_SHA, UpdateInstall::WorkDir(g_app), options, saved, actual) == UpdateDownload::Result::Cancelled);
    CHECK(UpdateInstall::RecoverInterrupted(g_app));    //nơi gọi dọn bằng đúng hàm này
    CheckUntouched();

    std::wcout << L"(f) phien ban trong goi khac ban ke da ky\n";
    CHECK(StagePackage(L"moi.zip"));
    CHECK(RunInstall(L"26.12.0202") == Result::WrongVersion);
    CheckUntouched();
}

static void TestFailureHandling()
{
    std::wcout << L"Sai kien truc, goi hong\n";
    CHECK(StagePackage(L"moi-x86.zip"));
    CHECK(RunInstall(NEW_VERSION, NEW_X86_SHA) == Result::BadPackage);
    CheckUntouched();
    CHECK(UpdateInstall::PrepareWorkDir(g_app));
    WriteText(UpdateInstall::WorkDir(g_app) + ZIP, "khong phai zip");
    CHECK(RunInstall(NEW_VERSION, UpdateSecurity::Sha256Hex("khong phai zip", 14).c_str()) == Result::ExtractFailed);
    CheckUntouched();

    std::wcout << L"Tep bi khoa: hoan tac\n";
    CHECK(StagePackage(L"moi.zip"));
    HANDLE locked = CreateFileW((g_app + L"README.md").c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    CHECK(locked != INVALID_HANDLE_VALUE);
    CHECK(RunInstall() == Result::SwapFailed);
    CloseHandle(locked);
    CheckUntouched();

    std::wcout << L"Mat dien giua chung: lan mo sau tra tep cu\n";
    CHECK(StagePackage(L"moi.zip"));
    CHECK(RunInstall() == Result::Ok);
    CHECK(DeleteFileW(UpdateInstall::Detail::DoneMark(g_app).c_str()) != FALSE);
    CHECK(MoveFileExW((UpdateInstall::Detail::BackupDir(g_app) + UpdateInstall::EXE_NAME).c_str(), (g_app + UpdateInstall::EXE_NAME).c_str(),
        MOVEFILE_REPLACE_EXISTING) != FALSE);           //đúng trạng thái ngay trước khi đổi exe (tệp đổi sau cùng)
    CHECK(!UpdateInstall::PrepareWorkDir(g_app));       //không được xoá bản lùi chưa trả
    CHECK(UpdateInstall::RecoverInterrupted(g_app));
    CheckUntouched();

    std::wcout << L"Khong mo duoc ban moi: Rollback\n";
    CHECK(StagePackage(L"moi.zip"));
    CHECK(RunInstall() == Result::Ok);
    CHECK(UpdateInstall::Rollback(g_app));
    CheckUntouched();

    std::wcout << L"Rollback bi dut vi mot tep dang bi giu: lan mo sau tra tiep\n";
    const std::string old_readme = ReadText(g_app + L"README.md");
    CHECK(StagePackage(L"moi.zip"));
    CHECK(RunInstall() == Result::Ok);
    HANDLE held = CreateFileW((UpdateInstall::Detail::BackupDir(g_app) + L"README.md").c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    CHECK(held != INVALID_HANDLE_VALUE);
    CHECK(!UpdateInstall::Rollback(g_app));
    CHECK(!UpdateInstall::Detail::SwapCompleted(g_app));
    CloseHandle(held);
    CHECK(UpdateInstall::RecoverInterrupted(g_app));
    CheckUntouched();
    CHECK(ReadText(g_app + L"README.md") == old_readme);

    std::wcout << L"Rollback khi exe moi dang bi giu: giu tron ban moi\n";
    CHECK(StagePackage(L"moi.zip"));
    CHECK(RunInstall() == Result::Ok);
    const std::string readme = ReadText(g_app + L"README.md");
    held = CreateFileW((g_app + UpdateInstall::EXE_NAME).c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    CHECK(held != INVALID_HANDLE_VALUE);
    CHECK(!UpdateInstall::Rollback(g_app));
    CloseHandle(held);
    CHECK(ReadText(g_app + L"README.md") == readme);
    CHECK(UpdateInstall::RecoverInterrupted(g_app));
    CHECK(VersionOf(g_app + UpdateInstall::EXE_NAME) == L"26.12.101.0");
    CHECK(FreshInstall());

    std::wcout << L"Ung dung dang thoat: khong bat dau doi tep\n";
    CHECK(StagePackage(L"moi.zip"));
    UpdateInstall::WaitForSwap(true);
    CHECK(RunInstall() == Result::SwapFailed);
    UpdateInstall::Detail::g_exiting = false;
    CheckUntouched();

    std::wcout << L"Thay exe dang chay\n";
    CHECK(StagePackage(L"moi.zip"));
    HMODULE image = LoadLibraryExW((g_app + UpdateInstall::EXE_NAME).c_str(), nullptr, DONT_RESOLVE_DLL_REFERENCES);    //giữ ảnh như tiến trình đang chạy
    CHECK(image != nullptr);
    CHECK(RunInstall() == Result::Ok);
    if (image != nullptr)
        FreeLibrary(image);     //trước khi đọc phiên bản: GetFileVersionInfo theo đường dẫn trả thông tin của mô-đun đang nạp
    CHECK(VersionOf(g_app + UpdateInstall::EXE_NAME) == L"26.12.101.0");
    CHECK(UpdateInstall::RecoverInterrupted(g_app));
}

//Bản mới đang chạy (exe đang được nạp) là tiến trình gọi RecoverInterrupted: không được trả tệp cũ đè lên nó
static void TestRecoverWhileNewVersionRuns()
{
    const std::wstring exe = g_app + UpdateInstall::EXE_NAME;
    const std::wstring backup = UpdateInstall::Detail::BackupDir(g_app);
    const std::wstring work = UpdateInstall::Detail::WithoutSlash(UpdateInstall::WorkDir(g_app));

    std::wcout << L"Chet sau khi doi exe, truoc khi dat dau\n";
    CHECK(FreshInstall());
    CHECK(StagePackage(L"moi.zip"));
    CHECK(RunInstall() == Result::Ok);
    const std::string new_readme = ReadText(g_app + L"README.md");
    CHECK(ReadText(backup + L"README.md") != new_readme);
    CHECK(DeleteFileW(UpdateInstall::Detail::DoneMark(g_app).c_str()) != FALSE);
    HMODULE image = LoadLibraryExW(exe.c_str(), nullptr, DONT_RESOLVE_DLL_REFERENCES);
    CHECK(image != nullptr);
    CHECK(UpdateInstall::RecoverInterrupted(g_app));
    if (image != nullptr)
        FreeLibrary(image);
    CHECK(VersionOf(exe) == L"26.12.101.0");
    CHECK(ReadText(g_app + L"README.md") == new_readme);
    CHECK(!Exists(work));
    CheckUserData();

    std::wcout << L"Tep trong ban lui bi giu luc don\n";
    CHECK(FreshInstall());
    CHECK(StagePackage(L"moi.zip"));
    CHECK(RunInstall() == Result::Ok);
    HANDLE locked = CreateFileW((backup + L"README.md").c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    CHECK(locked != INVALID_HANDLE_VALUE);
    CHECK(UpdateInstall::RecoverInterrupted(g_app));
    CHECK(Exists(backup + L"README.md"));
    CHECK(Exists(UpdateInstall::Detail::DoneMark(g_app)));
    CHECK(UpdateInstall::RecoverInterrupted(g_app));    //lần mở sau, tệp vẫn bị giữ: vẫn không trả tệp cũ
    CHECK(ReadText(g_app + L"README.md") == new_readme);
    CHECK(!UpdateInstall::PrepareWorkDir(g_app));       //bấm cập nhật khi tệp vẫn bị giữ: không mất dấu
    CHECK(Exists(UpdateInstall::Detail::DoneMark(g_app)));
    CHECK(UpdateInstall::RecoverInterrupted(g_app));
    CHECK(ReadText(g_app + L"README.md") == new_readme);
    CloseHandle(locked);
    CHECK(UpdateInstall::PrepareWorkDir(g_app));        //lần cập nhật kế không bị khoá
    CHECK(UpdateInstall::RecoverInterrupted(g_app));
    CHECK(!Exists(work));
    CHECK(VersionOf(exe) == L"26.12.101.0");

    std::wcout << L"Thu muc ban lui la lien ket: chi go lien ket, khong xoa tep o dich\n";
    CHECK(FreshInstall());
    CHECK(UpdateInstall::PrepareWorkDir(g_app));
    CHECK(UpdateInstall::Detail::CreateDoneMark(g_app));
    CHECK(CreateDirectoryW((g_root + L"dich").c_str(), nullptr) != FALSE);
    WriteText(g_root + L"dich\\giu-lai.txt", "giu");
    CHECK(_wsystem((L"mklink /J \"" + UpdateInstall::Detail::WithoutSlash(backup) + L"\" \"" + g_root + L"dich\" >nul").c_str()) == 0);
    CHECK(UpdateInstall::RecoverInterrupted(g_app));
    CHECK(!Exists(work));
    CHECK(ReadText(g_root + L"dich\\giu-lai.txt") == "giu");

    std::wcout << L"Khoa thu muc\n";
    {
        UpdateInstall::InstallLock first(g_app);
        UpdateInstall::InstallLock second(g_app);
        CHECK(first.Held());
        CHECK(!second.Held());
    }
    CHECK(UpdateInstall::InstallLock(g_app).Held());
    CHECK(!Exists(g_app + L".tsutramon-cap-nhat.khoa"));

    std::wcout << L"Tep du lieu nguoi dung la trong ban lui: khong chep ra\n";
    CHECK(FreshInstall());
    CHECK(UpdateInstall::PrepareWorkDir(g_app));
    CHECK(CreateDirectoryW(UpdateInstall::Detail::WithoutSlash(backup).c_str(), nullptr) != FALSE);
    CHECK(CreateDirectoryW((backup + L"plugins").c_str(), nullptr) != FALSE);
    WriteText(backup + L"plugins\\la.dll", "la");
    CHECK(UpdateInstall::RecoverInterrupted(g_app));
    CHECK(!Exists(g_app + L"plugins\\la.dll"));
    CheckUntouched();
}

//Cổng phát hành: cài gói VỪA DỰNG đè lên bản đã phát hành (release.yml, job build x64)
static void TestBuiltPackage(const std::wstring& zip, const wchar_t* version)
{
    std::wcout << L"Goi vua dung\n";
    std::ifstream file(zip.c_str(), std::ios::binary);
    const std::string bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    CHECK(!bytes.empty());
    CHECK(CopyFileW(zip.c_str(), (g_root + L"vua-dung.zip").c_str(), FALSE) != FALSE);
    CHECK(FreshInstall());
    CHECK(StagePackage(L"vua-dung.zip"));
    CHECK(RunInstall(version, UpdateSecurity::Sha256Hex(bytes.data(), bytes.size()).c_str()) == Result::Ok);
    CHECK(UpdateSecurity::CompareVersion(VersionOf(g_app + UpdateInstall::EXE_NAME), version) == 0);
    CHECK(UpdateInstall::RecoverInterrupted(g_app));
    CheckUserData();
}

static void TestInstalledVersion()
{
    std::wcout << L"So phien ban trong danh sach ung dung\n";
    const wchar_t* path = L"Software\\TsuMIND\\TsuTramonTest";
    const std::wstring dir = L"C:\\Ung dung\\TsuTramon\\";
    RegDeleteTreeW(HKEY_CURRENT_USER, path);
    CHECK(!UpdateInstall::SyncInstalledVersion(dir, L"2.0", path));         //ban di dong: khong co muc, khong tu tao
    HKEY key{};
    CHECK(RegOpenKeyExW(HKEY_CURRENT_USER, path, 0, KEY_READ, &key) == ERROR_FILE_NOT_FOUND);
    CHECK(RegCreateKeyExW(HKEY_CURRENT_USER, path, 0, nullptr, 0, KEY_ALL_ACCESS, nullptr, &key, nullptr) == ERROR_SUCCESS);
    auto set = [key](const wchar_t* name, const std::wstring& value)
    {
        RegSetValueExW(key, name, 0, REG_SZ, reinterpret_cast<const BYTE*>(value.c_str()), static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t)));
    };
    auto version = [key]
    {
        wchar_t buffer[64]{};
        DWORD size = sizeof(buffer);
        RegGetValueW(key, nullptr, L"DisplayVersion", RRF_RT_REG_SZ, nullptr, buffer, &size);
        return std::wstring(buffer);
    };
    set(L"DisplayVersion", L"1.0");
    CHECK(!UpdateInstall::SyncInstalledVersion(dir, L"2.0", path));         //khong biet cai o dau
    set(L"InstallLocation", L"C:\\Cho khac\\");
    CHECK(!UpdateInstall::SyncInstalledVersion(dir, L"2.0", path));         //muc cua ban khac
    CHECK(version() == L"1.0");
    set(L"InstallLocation", L"c:\\ung DUNG\\TsuTramon");
    CHECK(UpdateInstall::SyncInstalledVersion(dir, L"2.0", path));
    CHECK(version() == L"2.0");
    CHECK(!UpdateInstall::SyncInstalledVersion(dir, L"2.0", path));         //da dung thi khong ghi lai
    RegCloseKey(key);
    RegDeleteTreeW(HKEY_CURRENT_USER, path);
}

static void TestPackageManaged()
{
    CHECK(UpdateInstall::IsScoopManaged(L"C:\\Users\\a\\scoop\\apps\\tsutramon\\current\\TsuTramon\\"));
    CHECK(UpdateInstall::IsPackageManaged(L"D:\\Scoop\\Apps\\tsutramon\\26.12.0101\\"));
    CHECK(UpdateInstall::IsPackageManaged(L"C:\\Users\\a\\AppData\\Local\\Microsoft\\WinGet\\Packages\\tsumind.TsuTramon\\"));
    CHECK(UpdateInstall::IsPackageManaged(L"C:\\Users\\a\\AppData\\Local\\Microsoft\\WinGet\\Links\\"));
    CHECK(!UpdateInstall::IsPackageManaged(L"C:\\Users\\a\\TsuTramon\\"));
    //Bản Microsoft Store: nhận theo thư mục cài và theo danh tính gói (tiến trình kiểm thử không nằm trong gói)
    CHECK(UpdateInstall::IsStoreManaged(L"C:\\Program Files\\WindowsApps\\TsuMIND.TsuTramon_26.12.2401.0_x64__fp9zcmw1wredc\\"));
    CHECK(UpdateInstall::IsPackageManaged(L"D:\\WindowsApps\\TsuMIND.TsuTramon_26.12.2401.0_x64__fp9zcmw1wredc\\"));
    CHECK(!UpdateInstall::IsStoreManaged(L"C:\\Users\\a\\AppData\\Local\\Programs\\TsuMIND\\TsuTramon\\"));
    CHECK(!StoreApp::IsPackaged());
    CHECK(!UpdateInstall::PrepareWorkDir(L""));
    CHECK(!UpdateInstall::PrepareWorkDir(g_root + L"khong-co\\"));
}

static void TestRelaunch(const std::wstring& self)
{
    std::wcout << L"Tu mo lai\n";
    const wchar_t* good[] = { L"a.exe", L"--cho-thoat", L"1234" };
    const wchar_t* bad[] = { L"a.exe", L"--cho-thoat", L"12x" };
    const wchar_t* huge[] = { L"a.exe", L"--cho-thoat", L"9999999999" };
    CHECK(UpdateInstall::ParseWaitPid(3, good) == 1234);
    CHECK(UpdateInstall::ParseWaitPid(2, good) == 0);
    CHECK(UpdateInstall::ParseWaitPid(3, bad) == 0);
    CHECK(UpdateInstall::ParseWaitPid(3, huge) == 0);
    CHECK(UpdateInstall::WaitForPreviousInstance(0));

    //Tiến trình "bản cũ" mở "bản mới" rồi còn sống 2 giây; bản mới chỉ được ghi dấu sau khi bản cũ thoát, đúng một lần
    std::wstring command = L"\"" + self + L"\" --vai-ban-cu \"" + UpdateInstall::Detail::WithoutSlash(g_root) + L"\"";
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    CHECK(CreateProcessW(self.c_str(), &command[0], nullptr, nullptr, FALSE, 0, nullptr, g_root.c_str(), &startup, &process) != FALSE);
    CHECK(WaitForSingleObject(process.hProcess, 500) == WAIT_TIMEOUT);
    CHECK(!Exists(g_root + L"da-mo-lai"));
    CHECK(WaitForSingleObject(process.hProcess, 20000) == WAIT_OBJECT_0);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    for (int i = 0; i < 100 && !Exists(g_root + L"da-mo-lai"); i++)
        Sleep(100);
    Sleep(500);
    CHECK(ReadText(g_root + L"da-mo-lai") == "1");
}

int wmain(int argc, wchar_t** argv)
{
    wchar_t self[MAX_PATH]{};
    GetModuleFileNameW(nullptr, self, MAX_PATH);
    if (const DWORD pid = UpdateInstall::ParseWaitPid(argc, argv))
    {
        //Vai "bản mới"; thư mục làm việc là thư mục chương trình
        if (!UpdateInstall::WaitForPreviousInstance(pid))
            return 2;
        std::ofstream("da-mo-lai", std::ios::binary | std::ios::app) << "1";
        return 0;
    }
    if (argc == 3 && wcscmp(argv[1], L"--vai-ban-cu") == 0)
    {
        if (!UpdateInstall::LaunchNewVersion(self, argv[2]))
            return 3;
        Sleep(2000);
        return 0;
    }

    wchar_t temp[MAX_PATH]{};
    GetTempPathW(MAX_PATH, temp);
    g_root = std::wstring(temp) + L"tsutramon thử cập nhật " + std::to_wstring(GetCurrentProcessId()) + L"\\";
    g_app = g_root + L"Ứng dụng\\";
    CHECK(CreateDirectoryW(UpdateInstall::Detail::WithoutSlash(g_root).c_str(), nullptr) != FALSE);
    const bool ready = Download(OLD_URL, OLD_SHA, L"cu.zip") && Download(NEW_URL, NEW_SHA, L"moi.zip") && Download(NEW_X86_URL, NEW_X86_SHA, L"moi-x86.zip");
    CHECK(ready);
    if (ready)
    {
        TestSixCases(argc > 1 ? argv[1] : L"tests\\fixtures");
        TestFailureHandling();
        TestRecoverWhileNewVersionRuns();
        if (argc > 3)
            TestBuiltPackage(argv[2], argv[3]);
        TestPackageManaged();
    TestInstalledVersion();
        TestRelaunch(self);
    }
    UpdateInstall::Detail::RemoveTree(g_root);

    std::cout << "UpdateInstallTests: " << g_passed << " dat, " << g_failed << " that bai\n";
    return g_failed == 0 ? 0 : 1;
}
