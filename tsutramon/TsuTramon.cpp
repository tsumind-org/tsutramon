
// TsuTramon.cpp : định nghĩa hành vi lớp của ứng dụng.
//

#include "stdafx.h"
#include "TsuTramon.h"
#include "LegacyAccountCleanup.h"
#include "TsuTramonDlg.h"
#include "crashtool.h"
#include "UpdateHelper.h"
#include "UpdateInstall.h"
#include "Test.h"
#include "WIC.h"
#include "auto_start_helper.h"
#include "AppAlreadyRuningDlg.h"
#include "WindowsSettingHelper.h"
#include <vector>
#pragma comment(lib, "version.lib")   //GetFileVersionInfoW (IsLegacyAutoRunTarget)
#include "SkinManager.h"
#include "SettingsHelper.h"
#ifndef DISABLE_WINDOWS_WEB_EXPERIENCE_DETECTOR
#include "winrt/base.h"
#endif
#include <gdiplus.h>
#include <memory>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace
{
    //Báo tiến độ tải gói cập nhật lên hộp thoại tiến độ của Windows (IProgressDialog); trả về false khi người dùng bấm Hủy
    bool UpdateDownloadProgress(unsigned long long done, unsigned long long total, void* context)
    {
        IProgressDialog* dialog = static_cast<IProgressDialog*>(context);
        if (dialog == nullptr)
            return true;
        if (dialog->HasUserCancelled())
            return false;
        if (total != 0)
            dialog->SetProgress64(done, total);
        return true;
    }

    //Hộp thoại tiến độ của Windows, có nút Hủy; trả về nullptr nếu không tạo được (việc tải vẫn chạy)
    IProgressDialog* StartUpdateProgress(const wstring& version, const wstring& link)
    {
        IProgressDialog* dialog = nullptr;
        if (FAILED(CoCreateInstance(CLSID_ProgressDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog))) || dialog == nullptr)
            return nullptr;
        CString line;
        line.Format(CCommon::LoadText(IDS_UPDATE_DOWNLOADING), version.c_str());
        dialog->SetTitle(CCommon::LoadText(IDS_UPDATE_DOWNLOAD_TITLE).GetString());
        dialog->SetLine(1, line.GetString(), FALSE, nullptr);
        dialog->SetLine(2, UpdateSecurity::SafeFileNameFromUrl(link).c_str(), TRUE, nullptr);
        dialog->StartProgressDialog(nullptr, nullptr, PROGDLG_NORMAL | PROGDLG_AUTOTIME | PROGDLG_NOMINIMIZE, nullptr);
        return dialog;
    }

    void StopUpdateProgress(IProgressDialog* dialog)
    {
        if (dialog == nullptr)
            return;
        dialog->StopProgressDialog();
        dialog->Release();
    }

    //Mở thư mục chứa tệp và chọn sẵn tệp bằng "explorer.exe /select,<tệp>" (đường dẫn tuyệt đối trong thư mục Windows).
    //Không dùng SHOpenFolderAndSelectItems: gọi từ luồng nền rồi CoUninitialize ngay thì cửa sổ thường không mở (thử 26.11.0905).
    void OpenFolderAndSelectFile(const wstring& path)
    {
        wchar_t windows_dir[MAX_PATH]{};
        UINT len = GetWindowsDirectoryW(windows_dir, MAX_PATH);
        if (len > 0 && len < MAX_PATH)
        {
            wstring explorer = wstring(windows_dir) + L"\\explorer.exe";
            wstring params = L"/select,\"" + path + L"\"";
            if (reinterpret_cast<INT_PTR>(ShellExecuteW(NULL, L"open", explorer.c_str(), params.c_str(), NULL, SW_SHOWNORMAL)) > 32)
                return;
        }
        wstring folder = path.substr(0, path.find_last_of(L'\\'));
        ShellExecuteW(NULL, L"open", folder.c_str(), NULL, NULL, SW_SHOWNORMAL);
    }

#ifdef WITHOUT_TEMPERATURE
    //Cập nhật một chạm (UpdateInstall.h): tải vào thư mục tạm cạnh chương trình, kiểm, thay tệp rồi mở lại bản mới.
    //Trả về false nếu không cài tại chỗ được (thư mục chỉ đọc, thiếu tar.exe...): nơi gọi dùng đường tải về Downloads.
    //Chỉ bản Lite: gói phát hành là bản Lite, bản đầy đủ chạy quyền quản trị nên không tự thay tệp.
    bool InstallUpdateInPlace(const wstring& version, const wstring& link, const wstring& sha256)
    {
        const wstring& app_dir = theApp.m_module_dir;
        //Người dùng đã đổi tên exe: gói mới sẽ nằm cạnh exe cũ thay vì thay nó
        if (_wcsicmp(theApp.m_module_path.c_str(), (app_dir + UpdateInstall::EXE_NAME).c_str()) != 0)
            return false;
        UpdateInstall::InstallLock lock(app_dir);
        if (!lock.Held() || !UpdateInstall::PrepareWorkDir(app_dir))
            return false;

        HRESULT co_result = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        IProgressDialog* dialog = StartUpdateProgress(version, link);
        wstring saved_path, actual_sha256;
        UpdateDownload::Result download = CUpdateHelper::DownloadPackage(link, sha256, saved_path, actual_sha256, UpdateDownloadProgress, dialog,
            UpdateInstall::WorkDir(app_dir));
        UpdateInstall::Result install = UpdateInstall::Result::ExtractFailed;
        if (download == UpdateDownload::Result::Ok)
        {
            install = UpdateInstall::Install(app_dir, saved_path.substr(saved_path.find_last_of(L'\\') + 1), version, sha256, VERSION, theApp.m_module_path);
            if (theApp.m_debug_log)
                CCommon::WriteLog((wstring(L"InstallUpdate: ") + UpdateInstall::ResultName(install)).c_str(), theApp.m_log_path.c_str());
        }
        StopUpdateProgress(dialog);
        if (SUCCEEDED(co_result))
            CoUninitialize();

        if (download != UpdateDownload::Result::Ok)
        {
            UpdateInstall::RecoverInterrupted(app_dir);     //Chưa thay tệp nào: chỉ dọn thư mục tạm
            if (download == UpdateDownload::Result::Cancelled)
                return true;
            if (download == UpdateDownload::Result::HashMismatch)
            {
                CString info;
                info.Format(CCommon::LoadText(IDS_UPDATE_SHA256_MISMATCH), sha256.c_str(), actual_sha256.c_str());
                AfxMessageBox(info, MB_OK | MB_ICONERROR);
                return true;
            }
            return false;
        }
        if (install == UpdateInstall::Result::ExtractFailed)
            return false;
        if (install == UpdateInstall::Result::Ok)
        {
            if (UpdateInstall::Detail::g_exiting)
                return true;    //Người dùng đã thoát: giữ bản mới, không tự mở lại
            if (UpdateInstall::LaunchNewVersion(app_dir + UpdateInstall::EXE_NAME, app_dir))
            {
                //Bản mới đang chờ tiến trình này thoát; thoát theo đường bình thường để cấu hình và lịch sử được lưu
                UpdateInstall::Detail::g_exiting = true;
                if (theApp.m_pMainWnd != nullptr)
                    ::PostMessage(theApp.m_pMainWnd->GetSafeHwnd(), WM_COMMAND, ID_APP_EXIT, 0);
                return true;
            }
            UpdateInstall::Rollback(app_dir);
        }
        if (UpdateInstall::Detail::g_exiting)
            return true;        //Người dùng đã thoát ứng dụng giữa chừng
        if (AfxMessageBox(CCommon::LoadText(IDS_UPDATE_INSTALL_FAILED), MB_YESNO | MB_ICONWARNING) == IDYES)
            CCommon::OpenExternal(FORK_DOWNLOAD_PAGE_URL);
        return true;
    }
#endif

    //Tự tải gói cập nhật, kiểm SHA-256 với giá trị trong thông tin phiên bản có chữ ký rồi lưu vào thư mục Downloads.
    //Chạy ở luồng kiểm tra cập nhật (luồng nền), không chặn giao diện; hộp thoại tiến độ có nút Hủy.
    //Trả về true nếu cần dùng đường dự phòng: mở liên kết tải trong trình duyệt (người dùng đã đồng ý).
    bool DownloadUpdatePackage(const wstring& version, const wstring& link, const wstring& sha256)
    {
        HRESULT co_result = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        IProgressDialog* dialog = StartUpdateProgress(version, link);

        wstring saved_path, actual_sha256;
        UpdateDownload::Result result = CUpdateHelper::DownloadPackage(link, sha256, saved_path, actual_sha256, UpdateDownloadProgress, dialog,
            UpdateDownload::GetDownloadsFolder());
        StopUpdateProgress(dialog);

        bool open_browser = false;
        CString info;
        switch (result)
        {
        case UpdateDownload::Result::Ok:
            info.Format(CCommon::LoadText(IDS_UPDATE_DOWNLOAD_OK), version.c_str(), saved_path.c_str(), actual_sha256.c_str());
            AfxMessageBox(info, MB_OK | MB_ICONINFORMATION);
            OpenFolderAndSelectFile(saved_path);
            break;
        case UpdateDownload::Result::Cancelled:
            break;
        case UpdateDownload::Result::HashMismatch:
            //Tệp đã bị xóa trong DownloadPackage; tuyệt đối không mở liên kết hay thư mục
            info.Format(CCommon::LoadText(IDS_UPDATE_SHA256_MISMATCH), sha256.c_str(), actual_sha256.c_str());
            AfxMessageBox(info, MB_OK | MB_ICONERROR);
            break;
        default:
            info.Format(CCommon::LoadText(IDS_UPDATE_DOWNLOAD_FAILED), sha256.c_str());
            open_browser = (AfxMessageBox(info, MB_YESNO | MB_ICONWARNING) == IDYES);
            break;
        }
        if (SUCCEEDED(co_result))
            CoUninitialize();
        return open_browser;
    }
}


// CTsuTramonApp

BEGIN_MESSAGE_MAP(CTsuTramonApp, CWinApp)
    //ON_COMMAND(ID_HELP, &CWinApp::OnHelp)
    ON_COMMAND(ID_HELP, &CTsuTramonApp::OnHelp)
    ON_COMMAND(ID_FREQUENTY_ASKED_QUESTIONS, &CTsuTramonApp::OnFrequentyAskedQuestions)
    ON_COMMAND(ID_UPDATE_LOG, &CTsuTramonApp::OnUpdateLog)
END_MESSAGE_MAP()


CTsuTramonApp* CTsuTramonApp::self = NULL;


// Hàm khởi tạo CTsuTramonApp
CTsuTramonApp::CTsuTramonApp()
{
    self = this;
    // Hỗ trợ Restart Manager
    //m_dwRestartManagerSupportFlags = AFX_RESTART_MANAGER_SUPPORT_RESTART;

    // TODO: Thêm mã khởi tạo tại đây,
    // Đặt mọi khởi tạo quan trọng trong InitInstance
    CRASHREPORT::StartCrashReport();
#ifndef DISABLE_WINDOWS_WEB_EXPERIENCE_DETECTOR
    if (m_win_version.IsWindows11OrLater())
        winrt::init_apartment();
#endif

    CheckWindows11Taskbar();
    m_theme_color = CCommon::GetWindowsThemeColor();
}

void CTsuTramonApp::LoadLanguageConfig()
{
    //Giao diện chỉ có tiếng Việt (HD-0018): không theo hệ thống, không theo ngôn ngữ đã lưu ở bản cũ
    m_general_data.language.fromConfigString(DEFAULT_LANGUAGE_CONFIG);
}

void CTsuTramonApp::LoadConfig()
{
    CSettingsHelper ini;

    //Thiết lập chung
    m_general_data.check_update_when_start = ini.GetBool(_T("general"), _T("check_update_when_start"), true);
    m_general_data.offline_mode = ini.GetBool(L"general", L"offline_mode", false);

    //Bản <= 26.12.0101 có đăng nhập tài khoản: xoá dữ liệu còn sót trên máy (không gọi mạng)
    LegacyAccountCleanup::RemoveData(m_config_dir);
    {
        CIniHelper writer{ m_config_path };
        if (writer.RemoveSection(LegacyAccountCleanup::kIniSection))
            writer.Save();
    }
    //m_general_data.allow_skin_cover_font = ini.GetBool(_T("general"), _T("allow_skin_cover_font"), true);
    //m_general_data.allow_skin_cover_text = ini.GetBool(_T("general"), _T("allow_skin_cover_text"), true);
    m_general_data.show_all_interface = ini.GetBool(L"general", L"show_all_interface", false);
    m_general_data.cpu_usage_acquire_method = static_cast<GeneralSettingData::CpuUsageAcquireMethod>(ini.GetInt(L"general", L"cpu_usage_acquire_method", GeneralSettingData::CA_PDH));
    m_general_data.monitor_time_span = ini.GetInt(L"general", L"monitor_time_span", 1000);
    if (m_general_data.monitor_time_span < MONITOR_TIME_SPAN_MIN || m_general_data.monitor_time_span > MONITOR_TIME_SPAN_MAX)
        m_general_data.monitor_time_span = 1000;
    m_general_data.hard_disk_name = ini.GetString(L"general", L"hard_disk_name", L"");
    m_general_data.cpu_core_name = ini.GetString(L"general", L"cpu_core_name", L"Core Average");
    m_general_data.hardware_monitor_item = ini.GetInt(L"general", L"hardware_monitor_item", 0);
    std::vector<std::wstring> connections_hide;
    ini.GetStringList(L"general", L"connections_hide", connections_hide, std::vector<std::wstring>{});
    m_general_data.connections_hide.FromVector(connections_hide);

    //Thiết lập chế độ màu Windows 10
    bool is_windows10_light_theme = CWindowsSettingHelper::IsWindows10LightTheme();
    if (is_windows10_light_theme)
        CCommon::SetColorMode(ColorMode::Light);
    else
        CCommon::SetColorMode(ColorMode::Default);

    //Thiết lập cửa sổ chính
    m_cfg_data.m_transparency = ini.GetInt(_T("config"), _T("transparency"), 80);
    m_main_wnd_data.m_always_on_top = ini.GetBool(_T("config"), _T("always_on_top"), true);
    m_main_wnd_data.m_lock_window_pos = ini.GetBool(_T("config"), _T("lock_window_pos"), false);
    m_general_data.show_notify_icon = ini.GetBool(_T("config"), _T("show_notify_icon"), true);
    m_cfg_data.m_show_more_info = ini.GetBool(_T("config"), _T("show_cpu_memory"), false);
    m_main_wnd_data.m_mouse_penetrate = ini.GetBool(_T("config"), _T("mouse_penetrate"), false);
    m_cfg_data.m_show_task_bar_wnd = ini.GetBool(_T("config"), _T("show_task_bar_wnd"), false);
    m_cfg_data.m_position_x = ini.GetInt(_T("config"), _T("position_x"), -1);
    m_cfg_data.m_position_y = ini.GetInt(_T("config"), _T("position_y"), -1);
    m_cfg_data.m_auto_select = ini.GetBool(_T("connection"), _T("auto_select"), true);
    m_cfg_data.m_select_all = ini.GetBool(_T("connection"), _T("select_all"), false);
    m_cfg_data.m_hide_main_window = ini.GetBool(_T("config"), _T("hide_main_window"), false);
    m_cfg_data.m_connection_name = CCommon::UnicodeToStr(ini.GetString(L"connection", L"connection_name", L"").c_str());
    m_cfg_data.m_skin_name = ini.GetString(_T("config"), _T("skin_selected"), _T(""));
    if (m_cfg_data.m_skin_name.substr(0, 8) == L".\\skins\\")       //Nếu tên skin đọc được có ".\\skins\\" ở đầu thì xóa đi. (Để tương thích với phiên bản trước)
        m_cfg_data.m_skin_name = m_cfg_data.m_skin_name.substr(7);
    CSkinManager::SkinNameNormalize(m_cfg_data.m_skin_name);
    m_cfg_data.m_skin_name = LegacyNames::MigrateSkinName(m_cfg_data.m_skin_name);     //TM7: skin tsudev_* -> tsumind_* (TMNC-EXCEPTION: tên cũ để di trú)

    m_cfg_data.skin_auto_adapt = ini.GetBool(L"skins", L"skin_auto_adapt", false);
    m_cfg_data.skin_name_dark_mode = LegacyNames::MigrateSkinName(ini.GetString(L"skins", L"skin_name_dark_mode", L""));
    m_cfg_data.skin_name_light_mode = LegacyNames::MigrateSkinName(ini.GetString(L"skins", L"skin_name_light_mode", L""));

    m_cfg_data.m_notify_icon_selected = ini.GetInt(_T("config"), _T("notify_icon_selected"), (m_win_version.IsWindows7() || m_win_version.IsWindows8Or8point1() ? 2 : m_cfg_data.m_dft_notify_icon));       //Win7/8/8.1 mặc định dùng biểu tượng vùng thông báo màu xanh, vì sau khi ẩn biểu tượng vùng thông báo thì biểu tượng trắng sẽ khó nhìn; các hệ thống khác mặc định dùng biểu tượng trắng
    m_cfg_data.m_notify_icon_auto_adapt = ini.GetBool(_T("config"), _T("notify_icon_auto_adapt"), true);
    if (m_cfg_data.m_notify_icon_auto_adapt)
        AutoSelectNotifyIcon();
    m_main_wnd_data.swap_up_down = ini.GetBool(_T("config"), _T("swap_up_down"), false);
    m_main_wnd_data.hide_main_wnd_when_fullscreen = ini.GetBool(_T("config"), _T("hide_main_wnd_when_fullscreen"), true);

    //Vì thiết lập màu chữ, phông chữ, văn bản hiển thị của cửa sổ chính không còn đọc từ tệp cấu hình mà được lưu trong thiết lập riêng của từng skin, nên ở đây chỉ khởi tạo chúng bằng giá trị cố định
    m_main_wnd_data.text_colors[TDI_UP] = RGB(255, 255, 255);
    m_main_wnd_data.specify_each_item_color = false;
    m_main_wnd_data.font.name = m_str_table.GetLanguageInfo().default_font_name.c_str();
    m_main_wnd_data.font.size = 10;
    m_main_wnd_data.disp_str.Get(TDI_UP) = CCommon::LoadText(IDS_UPLOAD_DISP, L": ");
    m_main_wnd_data.disp_str.Get(TDI_DOWN) = CCommon::LoadText(IDS_DOWNLOAD_DISP, L": ");
    m_main_wnd_data.disp_str.Get(TDI_CPU) = L"CPU: ";
    m_main_wnd_data.disp_str.Get(TDI_MEMORY) = CCommon::LoadText(IDS_MEMORY_DISP, _T(": "));

    m_main_wnd_data.speed_short_mode = ini.GetBool(_T("config"), _T("speed_short_mode"), false);
    m_main_wnd_data.separate_value_unit_with_space = ini.GetBool(_T("config"), _T("separate_value_unit_with_space"), true);
    m_main_wnd_data.show_tool_tip = ini.GetBool(_T("config"), _T("show_tool_tip"), true);
    m_main_wnd_data.memory_display = static_cast<MemoryDisplay>(ini.GetInt(L"config", L"memory_display", static_cast<int>(MemoryDisplay::USAGE_PERCENTAGE)));
    m_main_wnd_data.unit_byte = ini.GetBool(_T("config"), _T("unit_byte"), true);
    m_main_wnd_data.speed_unit = static_cast<SpeedUnit>(ini.GetInt(_T("config"), _T("speed_unit"), 0));
    m_main_wnd_data.hide_unit = ini.GetBool(_T("config"), _T("hide_unit"), false);
    m_main_wnd_data.hide_percent = ini.GetBool(_T("config"), _T("hide_percent"), false);
    m_main_wnd_data.double_click_action = static_cast<DoubleClickAction>(ini.GetInt(_T("config"), _T("double_click_action"), 0));
    m_main_wnd_data.double_click_exe = ini.GetString(L"config", L"double_click_exe", (theApp.m_system_dir + L"\\Taskmgr.exe").c_str());

    m_main_wnd_data.m_alow_out_of_border = ini.GetBool(_T("config"), _T("alow_out_of_border"), false);
    m_main_wnd_data.m_edge_auto_hide = ini.GetBool(_T("config"), _T("edge_auto_hide"), true);
    m_cfg_data.m_edge_dock = ini.GetInt(_T("config"), _T("edge_dock"), 0);

    m_general_data.traffic_tip_enable = ini.GetBool(L"notify_tip", L"traffic_tip_enable", false);
    m_general_data.traffic_tip_value = ini.GetInt(L"notify_tip", L"traffic_tip_value", 200);
    m_general_data.traffic_tip_unit = ini.GetInt(L"notify_tip", L"traffic_tip_unit", 0);
    m_general_data.disk_warning.enable = ini.GetBool(L"notify_tip", L"disk_warning_enable", true);
    m_general_data.disk_warning.free_percent = ini.GetInt(L"notify_tip", L"disk_free_percent", 15);
    m_general_data.disk_warning.vhdx_growth_gb = ini.GetInt(L"notify_tip", L"vhdx_growth_gb", 10);     //chỉ sửa được trong config.ini
    m_general_data.disk_warning = DiskHealth::Clamp(m_general_data.disk_warning);
    m_general_data.memory_usage_tip.enable = ini.GetBool(L"notify_tip", L"memory_usage_tip_enable", false);
    m_general_data.memory_usage_tip.tip_value = ini.GetInt(L"notify_tip", L"memory_tip_value", 80);
    m_general_data.cpu_temp_tip.enable = ini.GetBool(L"notify_tip", L"cpu_temperature_tip_enable", false);
    m_general_data.cpu_temp_tip.tip_value = ini.GetInt(L"notify_tip", L"cpu_temperature_tip_value", 80);
    m_general_data.gpu_temp_tip.enable = ini.GetBool(L"notify_tip", L"gpu_temperature_tip_enable", false);
    m_general_data.gpu_temp_tip.tip_value = ini.GetInt(L"notify_tip", L"gpu_temperature_tip_value", 80);
    m_general_data.hdd_temp_tip.enable = ini.GetBool(L"notify_tip", L"hdd_temperature_tip_enable", false);
    m_general_data.hdd_temp_tip.tip_value = ini.GetInt(L"notify_tip", L"hdd_temperature_tip_value", 80);
    m_general_data.mainboard_temp_tip.enable = ini.GetBool(L"notify_tip", L"mainboard_temperature_tip_enable", false);
    m_general_data.mainboard_temp_tip.tip_value = ini.GetInt(L"notify_tip", L"mainboard_temperature_tip_value", 80);

    //Thiết lập cửa sổ thanh tác vụ
    m_taskbar_data.back_color = ini.GetInt(_T("task_bar"), _T("task_bar_back_color"), m_taskbar_data.dft_back_color);
    m_taskbar_data.transparent_color = ini.GetInt(_T("task_bar"), _T("transparent_color"), m_taskbar_data.dft_transparent_color);
    if (m_taskbar_data.IsTaskbarTransparent()) //Nếu nền thanh tác vụ trong suốt thì cần chuyển đổi màu
    {
        CCommon::TransparentColorConvert(m_taskbar_data.back_color);
        CCommon::TransparentColorConvert(m_taskbar_data.transparent_color);
    }
    m_taskbar_data.status_bar_color = ini.GetInt(_T("task_bar"), _T("status_bar_color"), m_taskbar_data.dft_status_bar_color);
    //m_taskbar_data.text_color = GetPrivateProfileInt(_T("task_bar"), _T("task_bar_text_color"), 0x00ffffffU, m_config_path.c_str());
    ini.LoadTaskbarWndColors(_T("task_bar"), _T("task_bar_text_color"), m_taskbar_data.text_colors, m_taskbar_data.dft_text_colors);
    m_taskbar_data.specify_each_item_color = ini.GetBool(L"task_bar", L"specify_each_item_color", false);
    //m_cfg_data.m_tbar_show_cpu_memory = ini.GetBool(_T("task_bar"), _T("task_bar_show_cpu_memory"), false);
    m_taskbar_data.display_item.FromInt(ini.GetInt(L"task_bar", L"tbar_display_item", DisplayItemSet{ TDI_UP, TDI_DOWN }.ToInt()));
    m_taskbar_data.show_taskbar_wnd_in_secondary_display = ini.GetBool(L"task_bar", L"show_taskbar_wnd_in_secondary_display", false);
    m_taskbar_data.secondary_display_index = ini.GetInt(L"task_bar", L"secondary_display_index", 0);

    //Phiên bản không có giám sát nhiệt độ: không hiển thị các mục liên quan đến giám sát nhiệt độ
#ifdef WITHOUT_TEMPERATURE
    m_taskbar_data.display_item.Remove(TDI_CPU_TEMP);
    m_taskbar_data.display_item.Remove(TDI_GPU_TEMP);
    m_taskbar_data.display_item.Remove(TDI_HDD_TEMP);
    m_taskbar_data.display_item.Remove(TDI_MAIN_BOARD_TEMP);
#endif

    //Nếu đã tắt giám sát một phần cứng trong Tùy chọn thì không hiển thị các mục giám sát nhiệt độ tương ứng
    if (!m_general_data.IsHardwareEnable(HI_CPU))
        m_taskbar_data.display_item.Remove(TDI_CPU_TEMP);
    if (!m_general_data.IsHardwareEnable(HI_GPU))
    {
        m_taskbar_data.display_item.Remove(TDI_GPU_TEMP);
    }
    if (!m_general_data.IsHardwareEnable(HI_HDD))
    {
        m_taskbar_data.display_item.Remove(TDI_HDD_TEMP);
    }
    if (!m_general_data.IsHardwareEnable(HI_MBD))
        m_taskbar_data.display_item.Remove(TDI_MAIN_BOARD_TEMP);

    //m_taskbar_data.swap_up_down = ini.GetBool(_T("task_bar"), _T("task_bar_swap_up_down"), false);

    if (m_taskbar_data.back_color == 0 && !m_taskbar_data.text_colors.empty() && m_taskbar_data.text_colors.begin()->second.label == 0)     //Phòng khi màu nền và màu chữ đọc được đều bằng 0 (màu đen) thì đặt màu chữ và màu nền về màu mặc định
    {
        m_taskbar_data.back_color = m_taskbar_data.dft_back_color;
        m_taskbar_data.text_colors.begin()->second.label = m_taskbar_data.dft_text_colors;
    }

    FontInfo default_font;
    default_font.name = m_str_table.GetLanguageInfo().default_font_name.c_str();
    default_font.size = 9;
    ini.LoadFontData(_T("task_bar"), m_taskbar_data.font, default_font);

    //Tải thiết lập văn bản hiển thị
    ini.LoadDisplayStr(L"task_bar", m_taskbar_data.disp_str, false);
    ini.LoadPluginDisplayStr(L"plugin_display_str_taskbar_window", m_taskbar_data.disp_str, false);

    m_taskbar_data.tbar_wnd_on_left = ini.GetBool(_T("task_bar"), _T("task_bar_wnd_on_left"), false);
    m_taskbar_data.speed_short_mode = ini.GetBool(_T("task_bar"), _T("task_bar_speed_short_mode"), true);
    m_taskbar_data.tbar_wnd_snap = ini.GetBool(_T("task_bar"), _T("task_bar_wnd_snap"), false);
    m_taskbar_data.unit_byte = ini.GetBool(_T("task_bar"), _T("unit_byte"), true);
    m_taskbar_data.speed_unit = static_cast<SpeedUnit>(ini.GetInt(_T("task_bar"), _T("task_bar_speed_unit"), 0));
    m_taskbar_data.hide_unit = ini.GetBool(_T("task_bar"), _T("task_bar_hide_unit"), false);
    m_taskbar_data.hide_percent = ini.GetBool(_T("task_bar"), _T("task_bar_hide_percent"), false);
    m_taskbar_data.value_right_align = ini.GetBool(_T("task_bar"), _T("value_right_align"), true);
    m_taskbar_data.horizontal_arrange = ini.GetBool(_T("task_bar"), _T("horizontal_arrange"), false);
    m_taskbar_data.show_status_bar = ini.GetBool(_T("task_bar"), _T("show_status_bar"), true);
    m_taskbar_data.separate_value_unit_with_space = ini.GetBool(_T("task_bar"), _T("separate_value_unit_with_space"), true);
    m_taskbar_data.show_tool_tip = ini.GetBool(_T("task_bar"), _T("show_tool_tip"), true);
    m_taskbar_data.digits_number = ini.GetInt(_T("task_bar"), _T("digits_number"), 4);
    m_taskbar_data.memory_display = static_cast<MemoryDisplay>(ini.GetInt(L"task_bar", L"memory_display", static_cast<int>(MemoryDisplay::USAGE_PERCENTAGE)));
    m_taskbar_data.double_click_action = static_cast<DoubleClickAction>(ini.GetInt(_T("task_bar"), _T("double_click_action"), 0));
    m_taskbar_data.double_click_exe = ini.GetString(L"task_bar", L"double_click_exe", (theApp.m_system_dir + L"\\Taskmgr.exe").c_str());
    m_taskbar_data.cm_graph_type = ini.GetBool(_T("task_bar"), _T("cm_graph_type"), true);
    m_taskbar_data.show_graph_dashed_box = ini.GetBool(L"task_bar", L"show_graph_dashed_box", false);
    m_taskbar_data.item_space = ini.GetInt(L"task_bar", L"item_space", 8);
    m_taskbar_data.vertical_margin = ini.GetInt(L"task_bar", L"vertical_margin", 0);
    m_taskbar_data.window_offset_top = ini.GetInt(L"task_bar", L"window_offset_top", 0);
    m_taskbar_data.window_offset_left = ini.GetInt(L"task_bar", L"window_offset_left", 0);
    m_taskbar_data.ValidItemSpace();
    m_taskbar_data.ValidWindowOffsetTop();
    m_taskbar_data.ValidWindowOffsetLeft();
    m_taskbar_data.avoid_overlap_with_widgets = ini.GetBool(_T("task_bar"), _T("avoid_overlap_with_widgets"), false);
    m_taskbar_data.taskbar_left_space_win11 = ini.GetInt(L"task_bar", L"taskbar_left_space_win11", 160);
    m_taskbar_data.taskbar_right_space_win11 = ini.GetInt(L"task_bar", L"taskbar_right_space_win11", 280);

    if (m_win_version.IsWindows10OrLater())     //Chỉ Win10 mới hỗ trợ tự động thích ứng chủ đề sáng/tối của hệ thống
        m_taskbar_data.auto_adapt_light_theme = ini.GetBool(L"task_bar", L"auto_adapt_light_theme", false);
    else
        m_taskbar_data.auto_adapt_light_theme = false;
    m_taskbar_data.dark_default_style = ini.GetInt(L"task_bar", L"dark_default_style", 0);
    m_taskbar_data.light_default_style = ini.GetInt(L"task_bar", L"light_default_style", TASKBAR_DEFAULT_LIGHT_STYLE_INDEX);

    if (m_win_version.IsWindows8OrLater())
        m_taskbar_data.auto_set_background_color = ini.GetBool(L"task_bar", L"auto_set_background_color", false);
    else
        m_taskbar_data.auto_set_background_color = false;

    m_taskbar_data.item_order.Init();
    m_taskbar_data.item_order.FromString(ini.GetString(L"task_bar", L"item_order", L""));
    m_taskbar_data.plugin_display_item.FromString(ini.GetString(L"task_bar", L"plugin_display_item", L""));
    m_taskbar_data.auto_save_taskbar_color_settings_to_preset = ini.GetBool(L"task_bar", L"auto_save_taskbar_color_settings_to_preset", true);

    m_taskbar_data.show_netspeed_figure = ini.GetBool(L"task_bar", L"show_netspeed_figure", true);
    m_taskbar_data.netspeed_figure_max_value = ini.GetInt(L"task_bar", L"netspeed_figure_max_value", 10);
    m_taskbar_data.netspeed_figure_max_value_unit = ini.GetInt(L"task_bar", L"netspeed_figure_max_value_unit", 1);
    m_taskbar_data.graph_color_following_system = ini.GetBool(L"task_bar", L"graph_color_following_system", true);

    if (CTaskBarDlgDrawCommonSupport::CheckSupport())
        m_taskbar_data.disable_d2d = ini.GetBool(L"task_bar", L"disable_d2d", true);
    else
        m_taskbar_data.disable_d2d = true;
    m_taskbar_data.enable_colorful_emoji = ini.GetBool(L"task_bar", L"enable_colorful_emoji", true);

    //Thiết lập khác
    //m_cfg_data.m_show_internet_ip = ini.GetBool(L"connection_details", L"show_internet_ip", false);
    m_cfg_data.m_use_log_scale = ini.GetBool(_T("histroy_traffic"), _T("use_log_scale"), true);
    m_cfg_data.m_sunday_first = ini.GetBool(_T("histroy_traffic"), _T("sunday_first"), true);
    m_cfg_data.m_view_type = static_cast<HistoryTrafficViewType>(ini.GetInt(_T("histroy_traffic"), _T("view_type"), static_cast<int>(HistoryTrafficViewType::HV_DAY)));

    m_notify_interval = ini.GetInt(_T("other"), _T("notify_interval"), 60);
    m_exit_when_start_by_restart_manager = ini.GetBool(_T("other"), _T("exit_when_start_by_restart_manager"), true);
    m_debug_log = ini.GetBool(_T("other"), _T("debug_log"), false);
    //Vì trên Win7 thiết lập màu trong suốt cho cửa sổ thanh tác vụ sẽ khiến cửa sổ này không hiển thị, nên mặc định vô hiệu thiết lập màu trong suốt trên Win7
    m_taksbar_transparent_color_enable = ini.GetBool(L"other", L"taksbar_transparent_color_enable", !m_win_version.IsWindows7());
    m_last_light_mode = ini.GetBool(L"other", L"last_light_mode", CWindowsSettingHelper::IsWindows10LightTheme());
    m_show_mouse_panetrate_tip = ini.GetBool(L"other", L"show_mouse_panetrate_tip", true);
    m_show_dot_net_notinstalled_tip = ini.GetBool(L"other", L"show_dot_net_notinstalled_tip", true);
}

void CTsuTramonApp::SaveConfig()
{
    CSettingsHelper ini;

    //Thiết lập chung
    ini.WriteBool(_T("general"), _T("check_update_when_start"), m_general_data.check_update_when_start);
    ini.WriteBool(L"general", L"offline_mode", m_general_data.offline_mode);
    //ini.WriteBool(_T("general"), _T("allow_skin_cover_font"), m_general_data.allow_skin_cover_font);
    //ini.WriteBool(_T("general"), _T("allow_skin_cover_text"), m_general_data.allow_skin_cover_text);
    ini.WriteString(_T("general"), _T("language"), m_general_data.language.toConfigString());
    ini.WriteBool(L"general", L"show_all_interface", m_general_data.show_all_interface);
    ini.WriteInt(L"general", L"cpu_usage_acquire_method", m_general_data.cpu_usage_acquire_method);
    ini.WriteInt(L"general", L"monitor_time_span", m_general_data.monitor_time_span);
    ini.WriteString(L"general", L"hard_disk_name", m_general_data.hard_disk_name);
    ini.WriteString(L"general", L"cpu_core_name", m_general_data.cpu_core_name);
    ini.WriteInt(L"general", L"hardware_monitor_item", m_general_data.hardware_monitor_item);
    ini.WriteStringList(L"general", L"connections_hide", m_general_data.connections_hide.ToVector());

    //Thiết lập cửa sổ chính
    ini.WriteInt(L"config", L"transparency", m_cfg_data.m_transparency);
    ini.WriteBool(L"config", L"always_on_top", m_main_wnd_data.m_always_on_top);
    ini.WriteBool(L"config", L"lock_window_pos", m_main_wnd_data.m_lock_window_pos);
    ini.WriteBool(L"config", L"show_notify_icon", m_general_data.show_notify_icon);
    ini.WriteBool(L"config", L"show_cpu_memory", m_cfg_data.m_show_more_info);
    ini.WriteBool(L"config", L"mouse_penetrate", m_main_wnd_data.m_mouse_penetrate);
    ini.WriteBool(L"config", L"show_task_bar_wnd", m_cfg_data.m_show_task_bar_wnd);
    ini.WriteInt(L"config", L"position_x", m_cfg_data.m_position_x);
    ini.WriteInt(L"config", L"position_y", m_cfg_data.m_position_y);
    ini.WriteBool(L"connection", L"auto_select", m_cfg_data.m_auto_select);
    ini.WriteBool(L"connection", L"select_all", m_cfg_data.m_select_all);
    //ini.SaveMainWndColors(L"config", L"text_color", m_main_wnd_data.text_colors);
    //ini.WriteBool(_T("config"), _T("specify_each_item_color"), m_main_wnd_data.specify_each_item_color);
    ini.WriteInt(L"config", L"hide_main_window", m_cfg_data.m_hide_main_window);
    ini.WriteString(L"connection", L"connection_name", CCommon::StrToUnicode(m_cfg_data.m_connection_name.c_str()));
    ini.WriteString(_T("config"), _T("skin_selected"), m_cfg_data.m_skin_name.c_str());

    ini.WriteBool(L"skins", L"skin_auto_adapt", m_cfg_data.skin_auto_adapt);
    ini.WriteString(L"skins", L"skin_name_dark_mode", m_cfg_data.skin_name_dark_mode);
    ini.WriteString(L"skins", L"skin_name_light_mode", m_cfg_data.skin_name_light_mode);

    ini.WriteInt(L"config", L"notify_icon_selected", m_cfg_data.m_notify_icon_selected);
    ini.WriteBool(L"config", L"notify_icon_auto_adapt", m_cfg_data.m_notify_icon_auto_adapt);

    //ini.SaveFontData(L"config", m_main_wnd_data.font);

    ini.WriteBool(L"config", L"swap_up_down", m_main_wnd_data.swap_up_down);
    ini.WriteBool(L"config", L"hide_main_wnd_when_fullscreen", m_main_wnd_data.hide_main_wnd_when_fullscreen);

    //ini.SaveDisplayStr(L"config", m_main_wnd_data.disp_str);
    //ini.SavePluginDisplayStr(L"plugin_display_str_main_window", m_main_wnd_data.disp_str);

    ini.WriteBool(L"config", L"speed_short_mode", m_main_wnd_data.speed_short_mode);
    ini.WriteBool(L"config", L"separate_value_unit_with_space", m_main_wnd_data.separate_value_unit_with_space);
    ini.WriteBool(L"config", L"show_tool_tip", m_main_wnd_data.show_tool_tip);
    ini.WriteInt(L"config", L"memory_display", static_cast<int>(m_main_wnd_data.memory_display));
    ini.WriteBool(L"config", L"unit_byte", m_main_wnd_data.unit_byte);
    ini.WriteInt(L"config", L"speed_unit", static_cast<int>(m_main_wnd_data.speed_unit));
    ini.WriteBool(L"config", L"hide_unit", m_main_wnd_data.hide_unit);
    ini.WriteBool(L"config", L"hide_percent", m_main_wnd_data.hide_percent);
    ini.WriteInt(L"config", L"double_click_action", static_cast<int>(m_main_wnd_data.double_click_action));
    ini.WriteString(L"config", L"double_click_exe", m_main_wnd_data.double_click_exe);

    ini.WriteInt(L"config", L"alow_out_of_border", m_main_wnd_data.m_alow_out_of_border);
    ini.WriteBool(L"config", L"edge_auto_hide", m_main_wnd_data.m_edge_auto_hide);
    ini.WriteInt(L"config", L"edge_dock", m_cfg_data.m_edge_dock);

    ini.WriteBool(L"notify_tip", L"traffic_tip_enable", m_general_data.traffic_tip_enable);
    ini.WriteInt(L"notify_tip", L"traffic_tip_value", m_general_data.traffic_tip_value);
    ini.WriteInt(L"notify_tip", L"traffic_tip_unit", m_general_data.traffic_tip_unit);
    ini.WriteBool(L"notify_tip", L"disk_warning_enable", m_general_data.disk_warning.enable);
    ini.WriteInt(L"notify_tip", L"disk_free_percent", m_general_data.disk_warning.free_percent);
    ini.WriteInt(L"notify_tip", L"vhdx_growth_gb", m_general_data.disk_warning.vhdx_growth_gb);
    ini.WriteBool(L"notify_tip", L"memory_usage_tip_enable", m_general_data.memory_usage_tip.enable);
    ini.WriteInt(L"notify_tip", L"memory_tip_value", m_general_data.memory_usage_tip.tip_value);
    ini.WriteBool(L"notify_tip", L"cpu_temperature_tip_enable", m_general_data.cpu_temp_tip.enable);
    ini.WriteInt(L"notify_tip", L"cpu_temperature_tip_value", m_general_data.cpu_temp_tip.tip_value);
    ini.WriteBool(L"notify_tip", L"gpu_temperature_tip_enable", m_general_data.gpu_temp_tip.enable);
    ini.WriteInt(L"notify_tip", L"gpu_temperature_tip_value", m_general_data.gpu_temp_tip.tip_value);
    ini.WriteBool(L"notify_tip", L"hdd_temperature_tip_enable", m_general_data.hdd_temp_tip.enable);
    ini.WriteInt(L"notify_tip", L"hdd_temperature_tip_value", m_general_data.hdd_temp_tip.tip_value);
    ini.WriteBool(L"notify_tip", L"mainboard_temperature_tip_enable", m_general_data.mainboard_temp_tip.enable);
    ini.WriteInt(L"notify_tip", L"mainboard_temperature_tip_value", m_general_data.mainboard_temp_tip.tip_value);

    //Thiết lập cửa sổ thanh tác vụ
    ini.WriteInt(L"task_bar", L"task_bar_back_color", m_taskbar_data.back_color);
    ini.WriteInt(L"task_bar", L"transparent_color", m_taskbar_data.transparent_color);
    ini.WriteInt(L"task_bar", L"status_bar_color", m_taskbar_data.status_bar_color);
    ini.SaveTaskbarWndColors(L"task_bar", L"task_bar_text_color", m_taskbar_data.text_colors);
    ini.WriteBool(L"task_bar", L"specify_each_item_color", m_taskbar_data.specify_each_item_color);
    //ini.WriteBool(L"task_bar", L"task_bar_show_cpu_memory", m_cfg_data.m_tbar_show_cpu_memory);
    ini.WriteInt(L"task_bar", L"tbar_display_item", m_taskbar_data.display_item.ToInt());
    ini.SaveFontData(L"task_bar", m_taskbar_data.font);
    //ini.WriteBool(L"task_bar", L"task_bar_swap_up_down", m_taskbar_data.swap_up_down);
    ini.WriteBool(L"task_bar", L"show_taskbar_wnd_in_secondary_display", m_taskbar_data.show_taskbar_wnd_in_secondary_display);
    ini.WriteInt(L"task_bar", L"secondary_display_index", m_taskbar_data.secondary_display_index);

    ini.SaveDisplayStr(L"task_bar", m_taskbar_data.disp_str);
    ini.SavePluginDisplayStr(L"plugin_display_str_taskbar_window", m_taskbar_data.disp_str);

    ini.WriteBool(L"task_bar", L"task_bar_wnd_on_left", m_taskbar_data.tbar_wnd_on_left);
    ini.WriteBool(L"task_bar", L"task_bar_wnd_snap", m_taskbar_data.tbar_wnd_snap);
    ini.WriteBool(L"task_bar", L"task_bar_speed_short_mode", m_taskbar_data.speed_short_mode);
    ini.WriteBool(L"task_bar", L"unit_byte", m_taskbar_data.unit_byte);
    ini.WriteInt(L"task_bar", L"task_bar_speed_unit", static_cast<int>(m_taskbar_data.speed_unit));
    ini.WriteBool(L"task_bar", L"task_bar_hide_unit", m_taskbar_data.hide_unit);
    ini.WriteBool(L"task_bar", L"task_bar_hide_percent", m_taskbar_data.hide_percent);
    ini.WriteBool(L"task_bar", L"value_right_align", m_taskbar_data.value_right_align);
    ini.WriteBool(L"task_bar", L"horizontal_arrange", m_taskbar_data.horizontal_arrange);
    ini.WriteBool(L"task_bar", L"show_status_bar", m_taskbar_data.show_status_bar);
    ini.WriteBool(L"task_bar", L"separate_value_unit_with_space", m_taskbar_data.separate_value_unit_with_space);
    ini.WriteBool(L"task_bar", L"show_tool_tip", m_taskbar_data.show_tool_tip);
    ini.WriteInt(L"task_bar", L"digits_number", m_taskbar_data.digits_number);
    ini.WriteInt(L"task_bar", L"memory_display", static_cast<int>(m_taskbar_data.memory_display));
    ini.WriteInt(L"task_bar", L"double_click_action", static_cast<int>(m_taskbar_data.double_click_action));
    ini.WriteString(L"task_bar", L"double_click_exe", m_taskbar_data.double_click_exe);
    ini.WriteBool(L"task_bar", L"cm_graph_type", m_taskbar_data.cm_graph_type);
    ini.WriteBool(L"task_bar", L"show_graph_dashed_box", m_taskbar_data.show_graph_dashed_box);
    ini.WriteInt(L"task_bar", L"item_space", m_taskbar_data.item_space);
    ini.WriteInt(L"task_bar", L"vertical_margin", m_taskbar_data.vertical_margin);
    ini.WriteInt(L"task_bar", L"window_offset_top", m_taskbar_data.window_offset_top);
    ini.WriteInt(L"task_bar", L"window_offset_left", m_taskbar_data.window_offset_left);
    ini.WriteBool(L"task_bar", L"avoid_overlap_with_widgets", m_taskbar_data.avoid_overlap_with_widgets);
    ini.WriteInt(L"task_bar", L"taskbar_left_space_win11", m_taskbar_data.taskbar_left_space_win11);
    ini.WriteInt(L"task_bar", L"taskbar_right_space_win11", m_taskbar_data.taskbar_right_space_win11);

    ini.WriteBool(L"task_bar", L"auto_adapt_light_theme", m_taskbar_data.auto_adapt_light_theme);
    ini.WriteInt(L"task_bar", L"dark_default_style", m_taskbar_data.dark_default_style);
    ini.WriteInt(L"task_bar", L"light_default_style", m_taskbar_data.light_default_style);
    ini.WriteBool(L"task_bar", L"auto_set_background_color", m_taskbar_data.auto_set_background_color);

    ini.WriteString(L"task_bar", L"item_order", m_taskbar_data.item_order.ToString());
    ini.WriteString(L"task_bar", L"plugin_display_item", m_taskbar_data.plugin_display_item.ToString());
    ini.WriteBool(L"task_bar", L"auto_save_taskbar_color_settings_to_preset", m_taskbar_data.auto_save_taskbar_color_settings_to_preset);

    ini.WriteBool(L"task_bar", L"show_netspeed_figure", m_taskbar_data.show_netspeed_figure);
    ini.WriteInt(L"task_bar", L"netspeed_figure_max_value", m_taskbar_data.netspeed_figure_max_value);
    ini.WriteInt(L"task_bar", L"netspeed_figure_max_value_unit", m_taskbar_data.netspeed_figure_max_value_unit);
    ini.WriteBool(L"task_bar", L"graph_color_following_system", m_taskbar_data.graph_color_following_system);

    ini.WriteBool(L"task_bar", L"disable_d2d", m_taskbar_data.disable_d2d);
    ini.WriteBool(L"task_bar", L"enable_colorful_emoji", m_taskbar_data.enable_colorful_emoji);

    //Thiết lập khác
    //ini.WriteBool(L"connection_details", L"show_internet_ip", m_cfg_data.m_show_internet_ip);
    ini.WriteBool(L"histroy_traffic", L"use_log_scale", m_cfg_data.m_use_log_scale);
    ini.WriteBool(L"histroy_traffic", L"sunday_first", m_cfg_data.m_sunday_first);
    ini.WriteInt(L"histroy_traffic", L"view_type", static_cast<int>(m_cfg_data.m_view_type));

    ini.WriteBool(_T("other"), _T("no_multistart_warning"), m_no_multistart_warning);
    ini.WriteBool(_T("other"), _T("exit_when_start_by_restart_manager"), m_exit_when_start_by_restart_manager);
    ini.WriteBool(_T("other"), _T("debug_log"), m_debug_log);
    ini.WriteInt(_T("other"), _T("notify_interval"), m_notify_interval);
    ini.WriteBool(_T("other"), _T("taksbar_transparent_color_enable"), m_taksbar_transparent_color_enable);
    ini.WriteBool(_T("other"), _T("last_light_mode"), m_last_light_mode);
    ini.WriteBool(_T("other"), _T("show_mouse_panetrate_tip"), m_show_mouse_panetrate_tip);
    ini.WriteBool(_T("other"), _T("show_dot_net_notinstalled_tip"), m_show_dot_net_notinstalled_tip);

    ini.WriteString(L"config", L"plugin_disabled", m_cfg_data.plugin_disabled.ToString());

    ini.WriteString(L"app", L"version", VERSION);

    //Kiểm tra lưu có thành công không
    if (!ini.Save())
    {
        if (m_cannot_save_config_warning)
        {
            CString info = CCommon::LoadText(IDS_CONNOT_SAVE_CONFIG_WARNING);
            info.Replace(_T("<%file_path%>"), m_config_path.c_str());
            AfxMessageBox(info, MB_ICONWARNING);
        }
        m_cannot_save_config_warning = false;
        return;
    }
}

void CTsuTramonApp::LoadPluginDisabledSettings()
{
    CIniHelper ini{ m_config_path };
    m_cfg_data.plugin_disabled.FromString(ini.GetString(L"config", L"plugin_disabled", L""));
}

void CTsuTramonApp::LoadGlobalConfig()
{
    if (StoreApp::IsPackaged())     //Thư mục cài của Microsoft Store chỉ đọc
    {
        m_module_dir_writable = false;
        m_general_data.portable_mode = false;
        return;
    }
    bool portable_mode_default{ false };
    wstring global_cfg_path{ m_module_dir + L"global_cfg.ini" };
    if (!CCommon::FileExist(global_cfg_path.c_str()))       //Nếu global_cfg.ini không tồn tại thì dựa vào việc thư mục AppData/Roaming/tsutramon có config.ini hay không để xác định vị trí lưu tệp cấu hình
    {
        portable_mode_default = !CCommon::FileExist((m_appdata_dir + L"config.ini").c_str());
    }

    CIniHelper ini{ global_cfg_path };
    m_general_data.portable_mode = ini.GetBool(L"config", L"portable_mode", portable_mode_default);

    //Thực hiện một lần lưu để kiểm tra thư mục hiện tại có quyền ghi không
    m_module_dir_writable = ini.Save();

    if (m_module_dir.find(CCommon::GetTemplateDir()) != wstring::npos)      //Nếu đường dẫn hiện tại nằm trong thư mục Temp thì buộc lưu dữ liệu vào Appdata
    {
        m_module_dir_writable = false;
    }

    if (!m_module_dir_writable)              //Nếu thư mục hiện tại không có quyền ghi thì đặt lưu cấu hình vào thư mục AppData
    {
        m_general_data.portable_mode = false;
    }
}

void CTsuTramonApp::SaveGlobalConfig()
{
    if (StoreApp::IsPackaged())
        return;
    CIniHelper ini{ m_module_dir + L"global_cfg.ini" };
    ini.WriteBool(L"config", L"portable_mode", m_general_data.portable_mode);

    //Kiểm tra lưu có thành công không
    if (!ini.Save())
    {
        //if (m_cannot_save_global_config_warning)
        //{
        //    CString info;
        //    info.LoadString(IDS_CONNOT_SAVE_CONFIG_WARNING);
        //    info.Replace(_T("<%file_path%>"), m_module_dir.c_str());
        //    AfxMessageBox(info, MB_ICONWARNING);
        //}
        //m_cannot_save_global_config_warning = false;
        //return;
    }
}

int CTsuTramonApp::DPI(int pixel)
{
    return m_dpi * pixel / 96;
}

void CTsuTramonApp::DPI(CRect& rect)
{
    rect.left = DPI(rect.left);
    rect.right = DPI(rect.right);
    rect.top = DPI(rect.top);
    rect.bottom = DPI(rect.bottom);
}

void CTsuTramonApp::DPIFromWindow(CWnd* pWnd)
{
    CWindowDC dc(pWnd);
    HDC hDC = dc.GetSafeHdc();
    m_dpi = GetDeviceCaps(hDC, LOGPIXELSY);
}

void CTsuTramonApp::CheckUpdate(UpdateCheck mode)
{
    const bool message = mode == UpdateCheck::Manual;
    if (m_checking_update)      //Nếu vẫn đang kiểm tra cập nhật thì trả về ngay
        return;
    //Chế độ ngoại tuyến hoàn toàn chặn cả kiểm tra cập nhật (AUTH_AND_ACCOUNT 14.1)
    if (m_general_data.offline_mode)
    {
        if (message)
            AfxMessageBox(CCommon::LoadText(IDS_OFFLINE_MODE_UPDATE_BLOCKED), MB_OK | MB_ICONINFORMATION);
        return;
    }
    CFlagLocker update_locker(m_checking_update);
    CWaitCursor wait_cursor;

    wstring version;        //Phiên bản chương trình
    wstring link;           //Liên kết tải về
    CUpdateHelper update_helper;
    if (!update_helper.CheckForUpdate())
    {
        if (message)
            AfxMessageBox(CCommon::LoadText(IDS_CHECK_UPDATE_FAILD), MB_OK | MB_ICONWARNING);
        return;
    }
    version = update_helper.GetVersion();
    //Lưu ý: trình biên dịch định nghĩa cả _M_X64 khi build ARM64EC, nên phải kiểm tra _M_ARM64EC trước
    wstring sha256;         //SHA-256 của gói tải về (từ thông tin phiên bản có chữ ký)
#if defined _M_ARM64EC
    link = update_helper.GetLinkArm64ec();
    sha256 = update_helper.GetSha256Arm64ec();
#elif defined _M_X64
    link = update_helper.GetLink64();
    sha256 = update_helper.GetSha256x64();
#else
    link = update_helper.GetLink();
    sha256 = update_helper.GetSha256();
#endif
    if (version.empty() || link.empty())
    {
        if (message)
        {
            CString info = CCommon::LoadText(IDS_CHECK_UPDATE_ERROR);
            info += _T("\r\nrow_data=");
            info += std::to_wstring(update_helper.IsRowData()).c_str();
            if (update_helper.IsSignatureInvalid())
                info += _T("\r\nsignature=invalid");

            AfxMessageBox(info, MB_OK | MB_ICONWARNING);
        }
        return;
    }
    const int behind = UpdateGate::CountBehind(VERSION, version, update_helper.GetRecent());
    if (behind > 0)
    {
        //Cửa sổ chính gắn huy hiệu và hiện modal ở luồng giao diện
        UpdateOffer* offer = new UpdateOffer{ version, link, sha256, UpdateGate::LevelFor(behind) };
        if (m_pMainWnd == nullptr || !::PostMessage(m_pMainWnd->GetSafeHwnd(), WM_UPDATE_AVAILABLE, static_cast<WPARAM>(mode), reinterpret_cast<LPARAM>(offer)))
            delete offer;
    }
    else if (message)
    {
        AfxMessageBox(CCommon::LoadText(IDS_ALREADY_UPDATED), MB_OK | MB_ICONINFORMATION);
    }
}

void CTsuTramonApp::CheckUpdateInThread(UpdateCheck mode)
{
    AfxBeginThread(CheckUpdateThreadFunc, reinterpret_cast<LPVOID>(static_cast<INT_PTR>(mode)));
}

void CTsuTramonApp::InstallUpdateInThread(const UpdateOffer& offer)
{
    if (m_installing_update.exchange(true))
        return;
    UpdateOffer* copy = new UpdateOffer(offer);
    if (AfxBeginThread(InstallUpdateThreadFunc, copy) == nullptr)
    {
        delete copy;
        m_installing_update = false;
    }
}

UINT CTsuTramonApp::InstallUpdateThreadFunc(LPVOID lpParam)
{
    CCommon::SetThreadLanguage(theApp.m_general_data.language.language_id);
    std::unique_ptr<UpdateOffer> offer(static_cast<UpdateOffer*>(lpParam));
    //Kiểm lại liên kết ngay trước khi dùng (phòng thủ nhiều lớp). Thiếu SHA-256 hợp lệ hoặc không phải gói .zip: chỉ mở trang Tải về.
    bool open_browser = true;
    if (CUpdateHelper::IsTrustedDownloadUrl(offer->link) && UpdateSecurity::IsSha256Hex(offer->sha256) && !UpdateSecurity::SafeFileNameFromUrl(offer->link).empty())
    {
#ifdef WITHOUT_TEMPERATURE
        //Bản cài qua Scoop/winget không có modal nên không tới đây; vẫn chặn để không bao giờ ghi đè tệp của trình quản lý gói
        if (!UpdateInstall::IsPackageManaged(theApp.m_module_dir) && InstallUpdateInPlace(offer->version, offer->link, offer->sha256))
        {
            open_browser = false;
        }
        else
#endif
        {
            open_browser = DownloadUpdatePackage(offer->version, offer->link, offer->sha256);
        }
    }
    if (open_browser)
        CCommon::OpenExternal(FORK_DOWNLOAD_PAGE_URL);      //Trang Tải về ghim trong mã, không lấy liên kết từ bản kê
    theApp.m_installing_update = false;
    if (theApp.m_pMainWnd != nullptr)
        ::PostMessage(theApp.m_pMainWnd->GetSafeHwnd(), WM_UPDATE_AVAILABLE, 0, 0);
    return 0;
}

UINT CTsuTramonApp::CheckUpdateThreadFunc(LPVOID lpParam)
{
    CCommon::SetThreadLanguage(theApp.m_general_data.language.language_id);     //Thiết lập ngôn ngữ cho luồng
#ifndef _DEBUG      //Ở bản DEBUG không kiểm tra cập nhật khi khởi động
    theApp.CheckUpdate(static_cast<UpdateCheck>(reinterpret_cast<INT_PTR>(lpParam)));
#endif
    return 0;
}

UINT CTsuTramonApp::InitOpenHardwareMonitorLibThreadFunc(LPVOID lpParam)
{
#ifndef WITHOUT_TEMPERATURE
    CSingleLock sync(&theApp.m_minitor_lib_critical, TRUE);
    theApp.m_pMonitor = OpenHardwareMonitorApi::CreateInstance();
    if (theApp.m_pMonitor == nullptr)
    {
        AfxMessageBox(OpenHardwareMonitorApi::GetErrorMessage().c_str(), MB_ICONERROR | MB_OK);
    }
    //Thiết lập trạng thái bật của giám sát phần cứng
    theApp.UpdateOpenHardwareMonitorEnableState();
#endif
    return 0;
}

bool  CTsuTramonApp::SetAutoRun(bool auto_run, bool task_scheduler)
{
    if (StoreApp::IsPackaged())
        return StoreApp::SetStartup(auto_run);
    if (task_scheduler)
    {
        //Thiết lập tự khởi động cùng Windows bằng Task Scheduler
        return SetAutoRunByTaskScheduler(auto_run);
    }
    else
    {
        //Tự khởi động cùng Windows bằng cách thêm khóa Registry
        return SetAutoRunByRegistry(auto_run);
    }
}

bool CTsuTramonApp::GetAutoRun(wstring* auto_run_path, bool task_scheduler)
{
    if (auto_run_path != nullptr)
        auto_run_path->clear();
    if (StoreApp::IsPackaged())
        return !task_scheduler && StoreApp::IsStartupEnabled();

    if (task_scheduler)
    {
        //Dùng Task Scheduler để tự khởi động cùng Windows
        return is_auto_start_task_active_for_this_user(auto_run_path);
    }
    else
    {
        //Tự khởi động cùng Windows bằng cách thêm khóa Registry
        CRegKey key;
        if (key.Open(HKEY_CURRENT_USER, _T("Software\\Microsoft\\Windows\\CurrentVersion\\Run")) != ERROR_SUCCESS)
        {
            //Mở khóa Registry “Software\\Microsoft\\Windows\\CurrentVersion\\Run” thất bại thì trả về false
            return false;
        }
        wchar_t buff[256];
        ULONG size{ 256 };
        if (key.QueryStringValue(AUTORUN_VALUE_NAME, buff, &size) == ERROR_SUCCESS)       //Nếu tìm thấy giá trị “TsuTramon”
        {
            if (auto_run_path != nullptr)
            {
                //Đường dẫn lưu
                *auto_run_path = buff;
                //Bỏ dấu ngoặc kép ở đầu và cuối
                *auto_run_path = LegacyNames::ExtractExePath(buff);
            }
            return (m_module_path_reg == buff); //Nếu giá trị “TsuTramon” là đường dẫn chương trình hiện tại thì trả về true, ngược lại trả về false
        }
        else
        {
            return false;       //Không tìm thấy giá trị “TsuTramon”, trả về false
        }
    }
}

bool CTsuTramonApp::SetAutoRunByRegistry(bool auto_run)
{
    CRegKey key;
    //Mở khóa Registry
    if (key.Open(HKEY_CURRENT_USER, _T("Software\\Microsoft\\Windows\\CurrentVersion\\Run")) != ERROR_SUCCESS)
    {
        AfxMessageBox(CCommon::LoadText(IDS_AUTORUN_FAILED_NO_KEY), MB_OK | MB_ICONWARNING);
        return false;
    }
    if (auto_run)       //Ghi khóa Registry
    {
        //Khi thiết lập tự khởi động qua Registry thì xóa mục tự khởi động trong Task Scheduler
        SetAutoRunByTaskScheduler(false);

        if (key.SetStringValue(AUTORUN_VALUE_NAME, m_module_path_reg.c_str()) != ERROR_SUCCESS)
        {
            AfxMessageBox(CCommon::LoadText(IDS_AUTORUN_FAILED_NO_ACCESS), MB_OK | MB_ICONWARNING);
            return false;
        }
    }
    else        //Xóa khóa Registry
    {
        //Trước khi xóa, kiểm tra khóa Registry có tồn tại không; nếu không tồn tại thì trả về ngay
        wchar_t buff[256];
        ULONG size{ 256 };
        if (key.QueryStringValue(AUTORUN_VALUE_NAME, buff, &size) != ERROR_SUCCESS)
            return false;
        if (key.DeleteValue(AUTORUN_VALUE_NAME) != ERROR_SUCCESS)
        {
            AfxMessageBox(CCommon::LoadText(IDS_AUTORUN_DELETE_FAILED), MB_OK | MB_ICONWARNING);
            return false;
        }
    }
    return true;
}

//ProductName trong thông tin phiên bản của exe (rỗng nếu không đọc được)
static wstring ReadProductName(const wstring& path)
{
    DWORD handle{};
    DWORD size = GetFileVersionInfoSizeW(path.c_str(), &handle);
    if (size == 0)
        return wstring();
    std::vector<BYTE> data(size);
    if (!GetFileVersionInfoW(path.c_str(), 0, size, data.data()))
        return wstring();
    struct LangCodePage { WORD lang; WORD code_page; } *translate{};
    UINT len{};
    if (!VerQueryValueW(data.data(), L"\\VarFileInfo\\Translation", reinterpret_cast<LPVOID*>(&translate), &len) || len < sizeof(LangCodePage))
        return wstring();
    wchar_t key[64];
    swprintf_s(key, L"\\StringFileInfo\\%04x%04x\\ProductName", translate[0].lang, translate[0].code_page);
    LPWSTR product{};
    if (!VerQueryValueW(data.data(), key, reinterpret_cast<LPVOID*>(&product), &len) || product == nullptr)
        return wstring();
    return product;
}

bool CTsuTramonApp::IsLegacyAutoRunTarget(const wstring& target_path) const
{
    //Mục tự khởi động mang tên cũ có thể thuộc bản cũ của chính phần mềm này hoặc thuộc dự án gốc TrafficMonitor do
    //người dùng cài riêng. Quy tắc nhận (có test): LegacyNames::IsOwnAutoRunTarget.
    return LegacyNames::IsOwnAutoRunTarget(target_path, m_module_dir,
        [](const wstring& path) { return CCommon::FileExist(path.c_str()); },
        [](const wstring& path) { return ReadProductName(path); });
}

void CTsuTramonApp::MigrateLegacyAutoRun()
{
    //Chuyển tự khởi động của mọi thế hệ tên cũ (LegacyNames::kLegacyGenerations) sang tên hiện tại.
    //1. Giá trị Registry Run tên cũ
    CRegKey key;
    if (key.Open(HKEY_CURRENT_USER, _T("Software\\Microsoft\\Windows\\CurrentVersion\\Run")) == ERROR_SUCCESS)
    {
        for (const auto& gen : LegacyNames::kLegacyGenerations)
        {
            wchar_t buff[MAX_PATH + 3]{};
            ULONG size{ MAX_PATH + 3 };
            if (key.QueryStringValue(gen.run_value, buff, &size) == ERROR_SUCCESS && IsLegacyAutoRunTarget(buff))
            {
                key.DeleteValue(gen.run_value);
                wchar_t cur[MAX_PATH + 3]{};
                ULONG cur_size{ MAX_PATH + 3 };
                if (key.QueryStringValue(AUTORUN_VALUE_NAME, cur, &cur_size) != ERROR_SUCCESS)
                    key.SetStringValue(AUTORUN_VALUE_NAME, m_module_path_reg.c_str());
            }
        }
    }

    //2. Tác vụ Task Scheduler trong thư mục tên cũ
    for (const auto& gen : LegacyNames::kLegacyGenerations)
    {
        wstring legacy_task_path;
        is_auto_start_task_active_for_this_user(&legacy_task_path, gen.task_folder);
        if (!legacy_task_path.empty() && IsLegacyAutoRunTarget(legacy_task_path))
        {
            delete_auto_start_task_for_this_user(gen.task_folder);
            wstring cur_task_path;
            is_auto_start_task_active_for_this_user(&cur_task_path);
            if (cur_task_path.empty())
                create_auto_start_task_for_this_user(true);
        }
    }
}

bool CTsuTramonApp::SetAutoRunByTaskScheduler(bool auto_run)
{
    bool succeed = delete_auto_start_task_for_this_user();     //Xóa tự khởi động cùng Windows trước
    if (auto_run)
    {
        //Khi thiết lập tự khởi động qua Task Scheduler thì xóa mục tự khởi động trong Registry
        SetAutoRunByRegistry(false);

        succeed = create_auto_start_task_for_this_user(true);
    }
    return succeed;
}

CString CTsuTramonApp::GetSystemInfoString()
{
    CString info;
    info += _T("System Info:\r\n");

    CString strTmp;
    strTmp.Format(_T("Windows Version: %d.%d build %d"), m_win_version.GetMajorVersion(),
        m_win_version.GetMinorVersion(), m_win_version.GetBuildNumber());
    info += strTmp;

    if (m_win_version.IsWine())
        info += _T(" (Wine)");

    info += _T("\r\n");

    strTmp.Format(_T("DPI: %d"), m_dpi);
    info += strTmp;
    info += _T("\r\n");

    info += _T("Version: ");
    info += VERSION;
    info += _T(" ");
#ifdef _M_X64
    info += _T("x64");
#elif defined _M_ARM64EC
    info += _T("Arm64EC");
#else
    info += _T("x86");
#endif

#ifdef WITHOUT_TEMPERATURE
    info += _T(" (Lite)");
#endif

    info += _T("\r\nLast compiled date: ");
    info += CCommon::GetLastCompileTime();

    return info;
}


void CTsuTramonApp::InitMenuResourse()
{
    //Nạp menu
    CCommon::LoadMenuResource(m_main_menu, IDR_MENU1);
    CCommon::LoadMenuResource(m_main_menu_plugin, IDR_MENU1);
    CCommon::LoadMenuResource(m_taskbar_menu, IDR_TASK_BAR_MENU);
    CCommon::LoadMenuResource(m_taskbar_menu_plugin, IDR_TASK_BAR_MENU);

    //Thêm mục bổ sung cho menu plugin
    m_main_menu_plugin_sub_menu.CreatePopupMenu();
    m_main_menu_plugin_sub_menu.AppendMenu(MF_STRING | MF_ENABLED, ID_PLUGIN_OPTIONS, CCommon::LoadText(IDS_PLUGIN_OPTIONS, _T("...")));
    m_main_menu_plugin_sub_menu.AppendMenu(MF_STRING | MF_ENABLED, ID_PLUGIN_DETAIL, CCommon::LoadText(IDS_PLUGIN_INFO, _T("...")));
    CMenuIcon::AddIconToMenuItem(m_main_menu_plugin_sub_menu.GetSafeHmenu(), ID_PLUGIN_OPTIONS, FALSE, GetMenuIcon(IDI_SETTINGS));
    CMenuIcon::AddIconToMenuItem(m_main_menu_plugin_sub_menu.GetSafeHmenu(), ID_PLUGIN_DETAIL, FALSE, GetMenuIcon(IDI_INFO));
    CMenu* main_menu_plugin = m_main_menu_plugin.GetSubMenu(0);
    main_menu_plugin->AppendMenu(MF_SEPARATOR);
    main_menu_plugin->AppendMenu(MF_POPUP | MF_STRING, reinterpret_cast<UINT_PTR>(m_main_menu_plugin_sub_menu.m_hMenu), _T("<plugin name>"));

    m_taskbar_menu_plugin_sub_menu.CreatePopupMenu();
    m_taskbar_menu_plugin_sub_menu.AppendMenu(MF_STRING | MF_ENABLED, ID_PLUGIN_OPTIONS_TASKBAR, CCommon::LoadText(IDS_PLUGIN_OPTIONS, _T("...")));
    m_taskbar_menu_plugin_sub_menu.AppendMenu(MF_STRING | MF_ENABLED, ID_PLUGIN_DETAIL_TASKBAR, CCommon::LoadText(IDS_PLUGIN_INFO, _T("...")));
    CMenuIcon::AddIconToMenuItem(m_taskbar_menu_plugin_sub_menu.GetSafeHmenu(), ID_PLUGIN_OPTIONS_TASKBAR, FALSE, GetMenuIcon(IDI_SETTINGS));
    CMenuIcon::AddIconToMenuItem(m_taskbar_menu_plugin_sub_menu.GetSafeHmenu(), ID_PLUGIN_DETAIL_TASKBAR, FALSE, GetMenuIcon(IDI_INFO));
    CMenu* taskbar_menu_plugin = m_taskbar_menu_plugin.GetSubMenu(0);
    taskbar_menu_plugin->AppendMenu(MF_SEPARATOR);
    taskbar_menu_plugin->AppendMenu(MF_POPUP | MF_STRING, reinterpret_cast<UINT_PTR>(m_taskbar_menu_plugin_sub_menu.m_hMenu), _T("<plugin name>"));

    //Thêm biểu tượng cho mục menu
    auto addIconsForMainWindowMenu = [&](const CMenu& menu)
    {
        CMenuIcon::AddIconToMenuItem(menu.GetSubMenu(0)->GetSafeHmenu(), 0, TRUE, GetMenuIcon(IDI_CONNECTION));
        CMenuIcon::AddIconToMenuItem(menu.GetSubMenu(0)->GetSafeHmenu(), 11, TRUE, GetMenuIcon(IDI_FUNCTION));
        CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_NETWORK_INFO, FALSE, GetMenuIcon(IDI_INFO));
        if (!m_win_version.IsWindows11OrLater())
            CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_ALWAYS_ON_TOP, FALSE, GetMenuIcon(IDI_PIN));
        if (!m_win_version.IsWindows11OrLater())
            CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_MOUSE_PENETRATE, FALSE, GetMenuIcon(IDI_MOUSE));
        if (!m_win_version.IsWindows11OrLater())
            CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_LOCK_WINDOW_POS, FALSE, GetMenuIcon(IDI_LOCK));
        //if (!m_win_version.IsWindows11OrLater())
        //    CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_SHOW_NOTIFY_ICON, FALSE, GetMenuIcon(IDI_NOTIFY));
        if (!m_win_version.IsWindows11OrLater())
            CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_SHOW_CPU_MEMORY, FALSE, GetMenuIcon(IDI_MORE));
        if (!m_win_version.IsWindows11OrLater())
            CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_SHOW_TASK_BAR_WND, FALSE, GetMenuIcon(IDI_TASKBAR_WINDOW));
        if (!m_win_version.IsWindows11OrLater())
            CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_SHOW_MAIN_WND, FALSE, GetMenuIcon(IDI_MAIN_WINDOW));
        CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_CHANGE_SKIN, FALSE, GetMenuIcon(IDI_SKIN));
        CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_CHANGE_NOTIFY_ICON, FALSE, GetMenuIcon(IDI_NOTIFY));
        CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_TRAFFIC_HISTORY, FALSE, GetMenuIcon(IDI_STATISTICS));
        CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_PLUGIN_MANAGE, FALSE, GetMenuIcon(IDI_PLUGINS));
        CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_OPTIONS, FALSE, GetMenuIcon(IDI_SETTINGS));
        CMenuIcon::AddIconToMenuItem(menu.GetSubMenu(0)->GetSafeHmenu(), 14, TRUE, GetMenuIcon(IDI_HELP));
        CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_HELP, FALSE, GetMenuIcon(IDI_HELP));
        CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_APP_ABOUT, FALSE, GetMenuIcon(IDR_MAINFRAME));
        CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_APP_EXIT, FALSE, GetMenuIcon(IDI_EXIT));
    };
    //Menu chuột phải của cửa sổ chính
    addIconsForMainWindowMenu(m_main_menu);
    addIconsForMainWindowMenu(m_main_menu_plugin);

    //Menu chuột phải của cửa sổ thanh tác vụ
    auto addIconsForTaksbarWindowMenu = [&](const CMenu& menu)
    {
        CMenuIcon::AddIconToMenuItem(menu.GetSubMenu(0)->GetSafeHmenu(), 0, TRUE, GetMenuIcon(IDI_CONNECTION));
        CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_NETWORK_INFO, FALSE, GetMenuIcon(IDI_INFO));
        CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_TRAFFIC_HISTORY, FALSE, GetMenuIcon(IDI_STATISTICS));
        CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_DISPLAY_SETTINGS, FALSE, GetMenuIcon(IDI_ITEM));
        //if (!m_win_version.IsWindows11OrLater())
        //    CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_SHOW_NOTIFY_ICON, FALSE, GetMenuIcon(IDI_NOTIFY));
        if (!m_win_version.IsWindows11OrLater())
            CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_SHOW_MAIN_WND, FALSE, GetMenuIcon(IDI_MAIN_WINDOW));
        CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_SHOW_TASK_BAR_WND, FALSE, GetMenuIcon(IDI_CLOSE));
        CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_OPEN_TASK_MANAGER, FALSE, GetMenuIcon(IDI_TASK_MANAGER));
        CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_OPTIONS2, FALSE, GetMenuIcon(IDI_SETTINGS));
        CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_PLUGIN_MANAGE, FALSE, GetMenuIcon(IDI_PLUGINS));
        CMenuIcon::AddIconToMenuItem(menu.GetSubMenu(0)->GetSafeHmenu(), 13, TRUE, GetMenuIcon(IDI_HELP));
        CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_HELP, FALSE, GetMenuIcon(IDI_HELP));
        CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_APP_ABOUT, FALSE, GetMenuIcon(IDR_MAINFRAME));
        CMenuIcon::AddIconToMenuItem(menu.GetSafeHmenu(), ID_APP_EXIT, FALSE, GetMenuIcon(IDI_EXIT));
    };
    addIconsForTaksbarWindowMenu(m_taskbar_menu);
    addIconsForTaksbarWindowMenu(m_taskbar_menu_plugin);

#ifdef _DEBUG
    m_main_menu.GetSubMenu(0)->AppendMenu(MF_BYCOMMAND, ID_CMD_TEST, _T("Test Command"));
#endif
}

HICON CTsuTramonApp::GetMenuIcon(UINT id)
{
    auto iter = m_menu_icons.find(id);
    if (iter != m_menu_icons.end())
    {
        return iter->second;
    }
    else
    {
        HICON hIcon = CCommon::LoadIconResource(id, DPI(16));
        m_menu_icons[id] = hIcon;
        return hIcon;
    }
}

void CTsuTramonApp::AutoSelectNotifyIcon()
{
    if (m_win_version.GetMajorVersion() >= 10)
    {
        bool light_mode = CWindowsSettingHelper::IsWindows10LightTheme();
        if (light_mode)     //Ở chế độ sáng, nếu biểu tượng màu trắng thì đổi thành màu đen
        {
            if (m_cfg_data.m_notify_icon_selected == 0)
                m_cfg_data.m_notify_icon_selected = 4;
            if (m_cfg_data.m_notify_icon_selected == 1)
                m_cfg_data.m_notify_icon_selected = 5;
        }
        else     //Ở chế độ tối, nếu biểu tượng màu đen thì đổi thành màu trắng
        {
            if (m_cfg_data.m_notify_icon_selected == 4)
                m_cfg_data.m_notify_icon_selected = 0;
            if (m_cfg_data.m_notify_icon_selected == 5)
                m_cfg_data.m_notify_icon_selected = 1;
        }
    }
}

// Đối tượng CTsuTramonApp duy nhất

CTsuTramonApp theApp;


// Khởi tạo CTsuTramonApp

BOOL CTsuTramonApp::InitInstance()
{
    //Bảo mật: chống DLL hijacking - giới hạn thứ tự tìm DLL ngay khi khởi động
    CCommon::HardenDllSearchOrder();

    //Vừa được bản cũ mở sau khi cập nhật: chờ bản cũ lưu cấu hình và thoát trước khi đọc bất kỳ tệp nào
    UpdateInstall::WaitForPreviousInstance(UpdateInstall::ParseWaitPid(__argc, __wargv));

    //Thay tên lớp mặc định của chương trình dạng hộp thoại
    WNDCLASS wc;
    ::GetClassInfo(AfxGetInstanceHandle(), _T("#32770"), &wc);       //Tên lớp mặc định của mọi hộp thoại MFC là #32770
    wc.lpszClassName = APP_CLASS_NAME;      //Đổi tên lớp của hộp thoại thành tên lớp mới
    AfxRegisterClass(&wc);

    //Thiết lập đường dẫn tệp cấu hình
    wchar_t path[MAX_PATH];
    GetModuleFileNameW(NULL, path, MAX_PATH);
    m_module_path = path;
    if (m_module_path.find(L' ') != wstring::npos)
    {
        //Nếu đường dẫn có khoảng trắng thì thêm dấu ngoặc kép vào đầu và cuối đường dẫn chương trình
        m_module_path_reg = L'\"';
        m_module_path_reg += m_module_path;
        m_module_path_reg += L'\"';
    }
    else
    {
        m_module_path_reg = m_module_path;
    }
    m_module_dir = CCommon::GetModuleDir();
    m_system_dir = CCommon::GetSystemDir();
    m_appdata_dir = CCommon::GetAppDataConfigDir();

    LoadGlobalConfig();

#ifdef _DEBUG
    m_config_dir = L".\\";
    m_skin_path = L".\\skins\\";
#else
    if (m_general_data.portable_mode)
        m_config_dir = m_module_dir;
    else
        m_config_dir = m_appdata_dir;
    m_skin_path = m_module_dir + L"skins\\";
#endif
    //Đường dẫn tệp cấu hình chương trình trong AppData
    m_config_path = m_config_dir + L"config.ini";
    m_history_traffic_path = m_config_dir + L"history_traffic.dat";
    m_log_path = m_config_dir + L"error.log";

    //#ifndef _DEBUG
    //  //Đường dẫn tệp cấu hình cũ nằm trong thư mục chương trình
    //  wstring config_path_old = m_module_dir + L"config.ini";
    //  wstring history_traffic_path_old = m_module_dir + L"history_traffic.dat";
    //  wstring log_path_old = m_module_dir + L"error.log";
    //  //Nếu thư mục chương trình có tệp cấu hình thì chuyển sang thư mục tương ứng trong AppData
    //  CCommon::MoveAFile(config_path_old.c_str(), m_config_path.c_str());
    //  CCommon::MoveAFile(history_traffic_path_old.c_str(), m_history_traffic_path.c_str());
    //  CCommon::MoveAFile(log_path_old.c_str(), m_log_path.c_str());
    //#endif // !_DEBUG

    LoadLanguageConfig();

    //Khởi tạo ngôn ngữ giao diện
    CCommon::SetThreadLanguage(m_general_data.language.language_id);

    //Khởi tạo tài nguyên chuỗi
    m_str_table.Init();

    //Cấu hình ngôn ngữ lưu cả tên hiển thị và người dịch; khi gói ngôn ngữ đổi tên hiển thị
    //(ví dụ "Tiếng Việt (Chuẩn)" -> "Tiếng Việt") thì cấu hình cũ không còn khớp chính xác.
    //Khi đó chuyển sang gói cùng mã BCP-47 (ưu tiên cùng người dịch) để ô chọn ngôn ngữ và cấu hình lưu lại vẫn đúng.
    m_general_data.language = m_str_table.FindLanguage(m_general_data.language);

    //Kiểm tra đã có thực thể nào đang chạy chưa
    CIniHelper ini{ m_config_path };
    m_no_multistart_warning = ini.GetBool(_T("other"), _T("no_multistart_warning"), false);
    //Mutex tên hiện tại; mutex của mọi thế hệ tên cũ chỉ để nhận ra bản cũ đang chạy (không cho chạy song song)
#ifdef _DEBUG
    const wchar_t* LegacyNames::Generation::* mutex_field = &LegacyNames::Generation::mutex_debug;
#else
    const wchar_t* LegacyNames::Generation::* mutex_field = &LegacyNames::Generation::mutex_release;
#endif
    HANDLE hMutex = ::CreateMutex(NULL, TRUE, LegacyNames::kCurrent.*mutex_field);
    bool already_running = (hMutex != NULL && GetLastError() == ERROR_ALREADY_EXISTS);
    for (const auto& gen : LegacyNames::kLegacyGenerations)
    {
        if (already_running)
            break;
        HANDLE hLegacy = ::OpenMutex(SYNCHRONIZE, FALSE, gen.*mutex_field);
        if (hLegacy != NULL)
        {
            already_running = true;
            ::CloseHandle(hLegacy);
        }
    }
    if (hMutex != NULL)
    {
        if (already_running)
        {
            //char buff[128];
            //string cmd_line_str{ CCommon::UnicodeToStr(cmd_line.c_str()) };
            //sprintf_s(buff, "when_start=%d, m_no_multistart_warning=%d, cmd_line=%s", when_start, m_no_multistart_warning, cmd_line_str.c_str());
            //CCommon::WriteLog(buff, _T(".\\start.log"));
            if (!m_no_multistart_warning)
            {
                //Tìm handle cửa sổ chính của thực thể đang chạy (tên hiện tại hoặc một thế hệ tên cũ)
                HWND exist_handel = ::FindWindow(APP_CLASS_NAME, NULL);
                for (const auto& gen : LegacyNames::kLegacyGenerations)
                {
                    if (exist_handel != NULL)
                        break;
                    exist_handel = ::FindWindow(gen.window_class, NULL);
                }
                if (exist_handel != NULL)
                {
                    //Hiện hộp thoại “TsuTramon đang chạy”
                    CAppAlreadyRuningDlg dlg(exist_handel);
                    dlg.DoModal();
                }
                else
                {
                    AfxMessageBox(CCommon::LoadText(IDS_AN_INSTANCE_RUNNING));
                }
            }
            return FALSE;
        }
    }

#ifdef WITHOUT_TEMPERATURE
    //Dọn thư mục tạm của lần cập nhật trước, dở dang thì trả tệp cũ. Chỉ khi chắc chắn là bản duy nhất: giữ được mutex và khoá thư mục.
    const bool store_app = StoreApp::IsPackaged();      //Microsoft Store giữ tệp và số phiên bản
    if (hMutex != NULL && !store_app)
    {
        UpdateInstall::InstallLock lock(m_module_dir);
        if (lock.Held())
            UpdateInstall::RecoverInterrupted(m_module_dir);
    }
    if (!store_app)
        UpdateInstall::SyncInstalledVersion(m_module_dir, VERSION);
#endif

    //Chuyển tự khởi động cùng Windows của các thế hệ tên cũ sang tên mới
    if (!StoreApp::IsPackaged())
        MigrateLegacyAutoRun();

    //Khởi tạo GDI+
    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    GdiplusStartup(&m_gdiplusToken, &gdiplusStartupInput, NULL);

    //Ban đầu dùng DPI của màn hình
    DPIFromWindow(nullptr);

    //Nạp plugin
    LoadPluginDisabledSettings();
    m_plugins.LoadPlugins();

    //Tải thiết lập từ tệp ini
    LoadConfig();

    m_taskbar_default_style.LoadConfig();

    //SaveConfig();

    // Nếu manifest của ứng dụng chạy trên Windows XP chỉ định
    // dùng ComCtl32.dll phiên bản 6 trở lên để bật kiểu hiển thị trực quan,
    //thì cần gọi InitCommonControlsEx(). Nếu không sẽ không tạo được cửa sổ.
    INITCOMMONCONTROLSEX InitCtrls;
    InitCtrls.dwSize = sizeof(InitCtrls);
    // Thiết lập để bao gồm tất cả những gì cần dùng trong ứng dụng
    // các lớp điều khiển chung (common control).
    InitCtrls.dwICC = ICC_WIN95_CLASSES;
    InitCommonControlsEx(&InitCtrls);

    CWinApp::InitInstance();


    AfxEnableControlContainer();

    // Tạo shell manager, phòng khi hộp thoại có chứa
    // bất kỳ điều khiển shell tree view hoặc shell list view nào.
    CShellManager* pShellManager = new CShellManager;

    // Kích hoạt trình quản lý hiển thị “Windows Native” để bật chủ đề trong các điều khiển MFC
    CMFCVisualManager::SetDefaultManager(RUNTIME_CLASS(CMFCVisualManagerWindows));

    // Khởi tạo chuẩn
    // Nếu không dùng các tính năng này và muốn giảm
    // kích thước tệp thực thi cuối cùng thì nên bỏ các
    // các thủ tục khởi tạo cụ thể không cần thiết
    // Thay đổi khóa Registry dùng để lưu thiết lập
    // TODO: Nên sửa chuỗi này cho phù hợp,
    // ví dụ đổi thành tên công ty hoặc tổ chức
    //SetRegistryKey(_T("Local AppWizard-Generated Applications"));        //Tạm thời không dùng Registry để lưu dữ liệu

#ifndef WITHOUT_TEMPERATURE
    //Kiểm tra đã cài .NET Framework 4.5 chưa
    if (!CWindowsSettingHelper::IsDotNetFramework4Point5Installed())
    {
        if (theApp.m_show_dot_net_notinstalled_tip)
        {
            if (AfxMessageBox(CCommon::LoadText(IDS_DOTNET_NOT_INSTALLED_TIP), MB_OKCANCEL | MB_ICONWARNING) == IDCANCEL)       //Nhấn “Hủy” thì không nhắc lại
            {
                theApp.m_show_dot_net_notinstalled_tip = false;
                SaveConfig();
            }
        }
    }
    else
    {
        //Nếu không bật giám sát phần cứng nào thì không khởi tạo OpenHardwareMonitor
        if (theApp.m_general_data.IsHardwareEnable(HI_CPU) || theApp.m_general_data.IsHardwareEnable(HI_GPU)
            || theApp.m_general_data.IsHardwareEnable(HI_HDD) || theApp.m_general_data.IsHardwareEnable(HI_MBD))
        {
            //Khởi động luồng khởi tạo OpenHardwareMonitor. Vì việc khởi tạo OpenHardwareMonitor mất một khoảng thời gian, để tránh chương trình bị đứng khi khởi động nên đưa vào luồng nền xử lý
            InitOpenHardwareLibInThread();
        }
    }
#endif

    //Chạy mã thử nghiệm
#ifdef _DEBUG
    CTest::Test();
#endif

    SendSettingsToPlugin();

    CTsuTramonDlg dlg;
    m_pMainWnd = &dlg;
    INT_PTR nResponse = dlg.DoModal();
    if (nResponse == IDOK)
    {
        // TODO: Đặt mã xử lý khi dùng
        //  mã đóng hộp thoại bằng nút “OK”
    }
    else if (nResponse == IDCANCEL)
    {
        // TODO: Đặt mã xử lý khi dùng
        //  mã đóng hộp thoại bằng nút “Hủy”
    }
    else if (nResponse == -1)
    {
        TRACE(traceAppMsg, 0, L"Cảnh báo: tạo hộp thoại thất bại, ứng dụng sẽ kết thúc bất thường.\n");
        TRACE(traceAppMsg, 0, L"Cảnh báo: nếu bạn dùng điều khiển MFC trên hộp thoại thì không thể #define _AFX_NO_MFC_CONTROLS_IN_DIALOGS.\n");
    }

    // Xóa shell manager đã tạo ở trên.
    if (pShellManager != NULL)
    {
        delete pShellManager;
    }

#ifndef _AFXDLL
    ControlBarCleanUp();
#endif

    // Vì hộp thoại đã đóng nên sẽ trả về FALSE để thoát ứng dụng,
    //  thay vì khởi động vòng lặp thông điệp (message pump) của ứng dụng.
    return FALSE;
}

void CTsuTramonApp::InitOpenHardwareLibInThread()
{
#ifndef WITHOUT_TEMPERATURE
    AfxBeginThread(InitOpenHardwareMonitorLibThreadFunc, NULL);
#endif
}


void CTsuTramonApp::UpdateOpenHardwareMonitorEnableState()
{
#ifndef WITHOUT_TEMPERATURE
    if (m_pMonitor != nullptr)
    {
        CSingleLock sync(&theApp.m_minitor_lib_critical, TRUE);
        m_pMonitor->SetCpuEnable(m_general_data.IsHardwareEnable(HI_CPU));
        m_pMonitor->SetGpuEnable(m_general_data.IsHardwareEnable(HI_GPU));
        m_pMonitor->SetHddEnable(m_general_data.IsHardwareEnable(HI_HDD));
        m_pMonitor->SetMainboardEnable(m_general_data.IsHardwareEnable(HI_MBD));
    }
#endif
}

//void CTsuTramonApp::UpdateTaskbarWndMenu()
//{
//    //Lấy menu con “Thiết lập hiển thị”
//    CMenu* pMenu = m_taskbar_menu.GetSubMenu(0)->GetSubMenu(5);
//    ASSERT(pMenu != nullptr);
//    if (pMenu != nullptr)
//    {
//        //Xóa tất cả mục menu phía sau ID_SHOW_MEMORY_USAGE
//        if (pMenu->GetMenuItemCount() > 4)
//        {
//            int start_pos = CCommon::GetMenuItemPosition(pMenu, ID_SHOW_MEMORY_USAGE) + 1;
//            while (pMenu->GetMenuItemCount() > start_pos)
//            {
//                pMenu->DeleteMenu(start_pos, MF_BYPOSITION);
//            }
//        }
//
//        //Thêm các mục menu liên quan đến nhiệt độ
//#ifndef WITHOUT_TEMPERATURE
//        if (m_general_data.IsHardwareEnable(HI_GPU))
//            pMenu->AppendMenu(MF_STRING | MF_ENABLED, ID_SHOW_GPU, CCommon::LoadText(IDS_GPU_USAGE));
//        if (m_general_data.IsHardwareEnable(HI_CPU))
//            pMenu->AppendMenu(MF_STRING | MF_ENABLED, ID_SHOW_CPU_TEMPERATURE, CCommon::LoadText(IDS_CPU_TEMPERATURE));
//        if (m_general_data.IsHardwareEnable(HI_GPU))
//            pMenu->AppendMenu(MF_STRING | MF_ENABLED, ID_SHOW_GPU_TEMPERATURE, CCommon::LoadText(IDS_GPU_TEMPERATURE));
//        if (m_general_data.IsHardwareEnable(HI_HDD))
//            pMenu->AppendMenu(MF_STRING | MF_ENABLED, ID_SHOW_HDD_TEMPERATURE, CCommon::LoadText(IDS_HDD_TEMPERATURE));
//        if (m_general_data.IsHardwareEnable(HI_MBD))
//            pMenu->AppendMenu(MF_STRING | MF_ENABLED, ID_SHOW_MAIN_BOARD_TEMPERATURE, CCommon::LoadText(IDS_MAINBOARD_TEMPERATURE));
//        if (m_general_data.IsHardwareEnable(HI_HDD))
//            pMenu->AppendMenu(MF_STRING | MF_ENABLED, ID_SHOW_HDD, CCommon::LoadText(IDS_HDD_USAGE));
//#endif
//
//        pMenu->AppendMenu(MF_STRING | MF_ENABLED, ID_SHOW_TOTAL_SPEED, CCommon::LoadText(IDS_TOTAL_NET_SPEED));
//
//        //Thêm mục menu plugin
//        if (!m_plugins.GetPluginItems().empty())
//            pMenu->AppendMenu(MF_SEPARATOR);
//        int plugin_index = 0;
//        for (const auto& plugin_item : m_plugins.GetPluginItems())
//        {
//            pMenu->AppendMenu(MF_STRING | MF_ENABLED, ID_SHOW_PLUGIN_ITEM_START + plugin_index, plugin_item->GetItemName());
//            plugin_index++;
//        }
//    }
//}

bool CTsuTramonApp::IsForceShowNotifyIcon()
{
    return ((!m_cfg_data.m_show_task_bar_wnd /*|| m_win_version.IsWindows11OrLater()*/)
        && (m_cfg_data.m_hide_main_window || m_main_wnd_data.m_mouse_penetrate));    //Nếu không hiển thị cửa sổ thanh tác vụ, đồng thời đã ẩn cửa sổ chính hoặc bật cho chuột xuyên qua, thì vô hiệu hóa mục menu “Hiển thị biểu tượng vùng thông báo”
}

std::wstring CTsuTramonApp::GetPlauginTooltipInfo() const
{
    std::wstring tip_info;
    for (const auto& item : m_plugins.GetPlugins())
    {
        if (item.plugin != nullptr && item.plugin->GetAPIVersion() >= 2)
        {
            std::wstring plugin_tooltip = item.plugin->GetTooltipInfo();
            CCommon::StringNormalize(plugin_tooltip);
            if (!plugin_tooltip.empty())
            {
                tip_info += L"\r\n";
                tip_info += plugin_tooltip.c_str();
            }
        }
    }
    return tip_info;
}

bool CTsuTramonApp::IsTaksbarItemDisplayed(CommonDisplayItem item) const
{
    if (item.IsPlugin())
    {
        if (item.PluginItem() != nullptr)
            return m_taskbar_data.plugin_display_item.Contains(item.PluginItem()->GetItemId());
    }
    else
    {
        return m_taskbar_data.display_item.Contains(item.ItemType());
    }
    return false;
}

void CTsuTramonApp::SendSettingsToPlugin()
{
    for (const auto& plugin_info : m_plugins.GetPlugins())
    {
        if (plugin_info.plugin != nullptr && plugin_info.plugin->GetAPIVersion() >= 2)
        {
            plugin_info.plugin->OnExtenedInfo(ITMPlugin::EI_NAIN_WND_NET_SPEED_SHORT_MODE, std::to_wstring(m_main_wnd_data.speed_short_mode).c_str());
            plugin_info.plugin->OnExtenedInfo(ITMPlugin::EI_MAIN_WND_SPERATE_WITH_SPACE, std::to_wstring(m_main_wnd_data.separate_value_unit_with_space).c_str());
            plugin_info.plugin->OnExtenedInfo(ITMPlugin::EI_MAIN_WND_UNIT_BYTE, std::to_wstring(m_main_wnd_data.unit_byte).c_str());
            plugin_info.plugin->OnExtenedInfo(ITMPlugin::EI_MAIN_WND_UNIT_SELECT, std::to_wstring(static_cast<int>(m_main_wnd_data.speed_unit)).c_str());
            plugin_info.plugin->OnExtenedInfo(ITMPlugin::EI_MAIN_WND_NOT_SHOW_UNIT, std::to_wstring(m_main_wnd_data.hide_unit).c_str());
            plugin_info.plugin->OnExtenedInfo(ITMPlugin::EI_MAIN_WND_NOT_SHOW_PERCENT, std::to_wstring(m_main_wnd_data.hide_percent).c_str());

            plugin_info.plugin->OnExtenedInfo(ITMPlugin::EI_TASKBAR_WND_NET_SPEED_SHORT_MODE, std::to_wstring(m_taskbar_data.speed_short_mode).c_str());
            plugin_info.plugin->OnExtenedInfo(ITMPlugin::EI_TASKBAR_WND_SPERATE_WITH_SPACE, std::to_wstring(m_taskbar_data.separate_value_unit_with_space).c_str());
            plugin_info.plugin->OnExtenedInfo(ITMPlugin::EI_TASKBAR_WND_VALUE_RIGHT_ALIGN, std::to_wstring(m_taskbar_data.value_right_align).c_str());
            plugin_info.plugin->OnExtenedInfo(ITMPlugin::EI_TASKBAR_WND_NET_SPEED_WIDTH, std::to_wstring(m_taskbar_data.digits_number).c_str());
            plugin_info.plugin->OnExtenedInfo(ITMPlugin::EI_TASKBAR_WND_UNIT_BYTE, std::to_wstring(m_taskbar_data.unit_byte).c_str());
            plugin_info.plugin->OnExtenedInfo(ITMPlugin::EI_TASKBAR_WND_UNIT_SELECT, std::to_wstring(static_cast<int>(m_taskbar_data.speed_unit)).c_str());
            plugin_info.plugin->OnExtenedInfo(ITMPlugin::EI_TASKBAR_WND_NOT_SHOW_UNIT, std::to_wstring(m_taskbar_data.hide_unit).c_str());
            plugin_info.plugin->OnExtenedInfo(ITMPlugin::EI_TASKBAR_WND_NOT_SHOW_PERCENT, std::to_wstring(m_taskbar_data.hide_percent).c_str());
        }
    }
}

void CTsuTramonApp::UpdatePluginMenu(CMenu* pMenu, ITMPlugin* plugin, int plugin_cmd_start_index)
{
    if (pMenu != nullptr)
    {
        //Xóa các lệnh plugin đã có trong menu
        while (pMenu->GetMenuItemCount() > plugin_cmd_start_index)
        {
            if (!pMenu->DeleteMenu(pMenu->GetMenuItemCount() - 1, MF_BYPOSITION))
                break;
        }
        //Thêm lệnh plugin
        if (plugin != nullptr && plugin->GetAPIVersion() >= 5)
        {
            int plugin_cmd_count = plugin->GetCommandCount();
            //Thêm dấu phân cách
            if (plugin_cmd_count > 0)
                pMenu->AppendMenu(MF_SEPARATOR);
            for (int i = 0; i < plugin_cmd_count; i++)
            {
                const wchar_t* cmd_name = plugin->GetCommandName(i);
                if (cmd_name != nullptr)
                {
                    pMenu->AppendMenu(MF_STRING | MF_ENABLED, ID_PLUGIN_COMMAND_START + i, cmd_name);
                    //Thêm biểu tượng lệnh
                    HICON cmd_icon = (HICON)plugin->GetCommandIcon(i);
                    CMenuIcon::AddIconToMenuItem(pMenu->GetSafeHmenu(), ID_PLUGIN_COMMAND_START + i, FALSE, cmd_icon);
                }
            }
        }
    }
}

void CTsuTramonApp::CheckWindows11Taskbar()
{
    // Nếu tìm thấy cửa sổ có tên lớp “Windows.UI.Composition.DesktopWindowContentBridge” trong các cửa sổ con của “Shell_TrayWnd” thì coi là thanh tác vụ của Windows 11
    if (m_win_version.IsWindows11OrLater())
    {
        HWND hTaskbar = ::FindWindow(L"Shell_TrayWnd", NULL);
        m_is_windows11_taskbar = (::FindWindowExW(hTaskbar, 0, L"Windows.UI.Composition.DesktopWindowContentBridge", NULL) != NULL);
    }
    else
    {
        m_is_windows11_taskbar = false;
    }
}

bool CTsuTramonApp::DPIFromRect(const RECT& rect, UINT* out_dpi_x, UINT* out_dpi_y)
{
    HMONITOR h_current_monitor = ::MonitorFromRect(&rect, MONITOR_DEFAULTTONEAREST);
    HRESULT hr = m_dll_functions.GetDpiForMonitor(h_current_monitor, MDT_EFFECTIVE_DPI, out_dpi_x, out_dpi_y);
    return hr == S_OK;
}

unsigned int CTsuTramonApp::GetThemeColor() const
{
    return m_theme_color;
}

void CTsuTramonApp::SetThemeColor(COLORREF color)
{
    m_theme_color = color;
}

void CTsuTramonApp::OnHelp()
{
    CCommon::OpenExternal(FORK_WIKI_URL);
}


void CTsuTramonApp::OnFrequentyAskedQuestions()
{
    CCommon::OpenExternal(FORK_HELP_URL);
}


void CTsuTramonApp::OnUpdateLog()
{
    CCommon::OpenExternal(FORK_UPDATE_LOG_URL);
}


int CTsuTramonApp::ExitInstance()
{
    // Giải phóng GDI+
    Gdiplus::GdiplusShutdown(m_gdiplusToken);

    return CWinApp::ExitInstance();
}

int CTsuTramonApp::GetAPIVersion()
{
    return 1;
}

const wchar_t* CTsuTramonApp::GetVersion()
{
    return VERSION;
}

double CTsuTramonApp::GetMonitorValue(MonitorItem item)
{
    switch (item)
    {
    case MI_UP: return static_cast<double>(m_out_speed);
    case MI_DOWN: return static_cast<double>(m_in_speed);
    case MI_CPU: return m_cpu_usage;
    case MI_MEMORY: return m_memory_usage;
    case MI_GPU_USAGE: return m_gpu_usage;
    case MI_CPU_TEMP: return m_cpu_temperature;
    case MI_GPU_TEMP: return m_gpu_temperature;
    case MI_HDD_TEMP: return m_hdd_temperature;
    case MI_MAIN_BOARD_TEMP: return m_main_board_temperature;
    case MI_HDD_USAGE: return m_hdd_usage;
    case MI_CPU_FREQ: return m_cpu_freq;
    case MI_TODAY_UP_TRAFFIC: return static_cast<double>(m_today_up_traffic);
    case MI_TODAY_DOWN_TRAFFIC: return static_cast<double>(m_today_down_traffic);
    }
    return 0.0;
}

const wchar_t* CTsuTramonApp::GetMonitorValueString(MonitorItem item, int is_main_window)
{
    static CString str_value;
    if (item == MI_TODAY_UP_TRAFFIC)
    {
        str_value = CCommon::KBytesToString(theApp.m_today_up_traffic / 1024u);
    }
    else if (item == MI_TODAY_DOWN_TRAFFIC)
    {
        str_value = CCommon::KBytesToString(theApp.m_today_down_traffic / 1024u);
    }
    else
    {
        DisplayItem display_item{};
        switch (item)
        {
        case MI_UP: display_item = DisplayItem::TDI_UP; break;
        case MI_DOWN: display_item = DisplayItem::TDI_DOWN; break;
        case MI_CPU: display_item = DisplayItem::TDI_CPU; break;
        case MI_MEMORY: display_item = DisplayItem::TDI_MEMORY; break;
        case MI_GPU_USAGE: display_item = DisplayItem::TDI_GPU_USAGE; break;
        case MI_CPU_TEMP: display_item = DisplayItem::TDI_CPU_TEMP; break;
        case MI_GPU_TEMP: display_item = DisplayItem::TDI_GPU_TEMP; break;
        case MI_HDD_TEMP: display_item = DisplayItem::TDI_HDD_TEMP; break;
        case MI_MAIN_BOARD_TEMP: display_item = DisplayItem::TDI_MAIN_BOARD_TEMP; break;
        case MI_HDD_USAGE: display_item = DisplayItem::TDI_HDD_USAGE; break;
        case MI_CPU_FREQ: display_item = DisplayItem::TDI_CPU_FREQ; break;
        }
        str_value = CommonDisplayItem(display_item).GetItemValueText(is_main_window);
    }
    return str_value.GetString();
}

void CTsuTramonApp::ShowNotifyMessage(const wchar_t* strMsg)
{
    CTsuTramonDlg* pMainWnd = dynamic_cast<CTsuTramonDlg*>(m_pMainWnd);
    if (pMainWnd != nullptr)
    {
        pMainWnd->ShowNotifyTip(CCommon::LoadText(IDS_TSUTRAMON_PLUGIN_NITIFICATION), strMsg);
    }
}

unsigned short CTsuTramonApp::GetLanguageId() const
{
    return m_general_data.language.language_id;
}

const wchar_t* CTsuTramonApp::GetPluginConfigDir() const
{
    static std::wstring config_dir;
    config_dir = m_config_dir;
    config_dir += L"plugins\\";
    return config_dir.c_str();
}

int CTsuTramonApp::GetDPI(DPIType type) const
{
    CTsuTramonDlg* pMainWnd = CTsuTramonDlg::Instance();
    switch (type)
    {
    case DPI_MAIN_WND:
        return m_dpi;
    case DPI_TASKBAR:
        if (pMainWnd != nullptr)
        {
            if (pMainWnd->IsTaskbarWndValid())
                return pMainWnd->GetTaskbarWindow()->GetDPI();
        }
        return m_dpi;
    }
    return 0;
}

void* CTsuTramonApp::GetMainWindowHwnd()
{
    return m_pMainWnd->GetSafeHwnd();
}

void* CTsuTramonApp::GetTaskbarWindowHwnd()
{
    return CTsuTramonDlg::Instance()->GetTaskbarWindow()->GetSafeHwnd();
}

const wchar_t* CTsuTramonApp::GetStringRes(const wchar_t* key, const wchar_t* section)
{
    return m_str_table.LoadText(key, section).c_str();
}
