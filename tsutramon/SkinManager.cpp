#include "stdafx.h"
#include "SkinManager.h"
#include "Common.h"
#include "TsuTramon.h"
#include "SettingsHelper.h"

CSkinManager CSkinManager::m_instance;

const std::wstring SKIN_SETTINGS_PREFIX = L"skin_";

//SK1: xoá thư mục skin đi kèm tên cũ còn sót khi giải nén bản mới đè bản cũ (quyết định ở LegacyNames::ShouldRemoveObsoleteSkinFolder).
//Lỗi (thiếu quyền ghi, tệp đang mở) bỏ qua: lần khởi động sau thử lại, danh sách skin chỉ trùng lặp chứ không hỏng.
static void RemoveObsoleteBundledSkinFolders(const std::wstring& skin_path)
{
    const std::wstring selected[] = { theApp.m_cfg_data.m_skin_name, theApp.m_cfg_data.skin_name_dark_mode, theApp.m_cfg_data.skin_name_light_mode };
    std::vector<std::wstring> folders;
    CCommon::GetFiles((skin_path + L"*").c_str(), [&](const wstring& name)
        {
            if (name != L"." && name != L".." && CCommon::IsFolder(skin_path + name))
                folders.push_back(name);
        });
    for (const auto& folder : folders)
    {
        //Thư mục skin là junction/symlink: bỏ qua (xoá tệp bên trong sẽ xoá ở thư mục đích ngoài "skins")
        const DWORD folder_attr = GetFileAttributesW((skin_path + folder).c_str());
        if (folder_attr == INVALID_FILE_ATTRIBUTES || (folder_attr & FILE_ATTRIBUTE_REPARSE_POINT))
            continue;
        const std::wstring dir = skin_path + folder + L"\\";
        std::vector<std::wstring> entries;
        bool has_subfolder = false;
        WIN32_FIND_DATAW fd{};
        HANDLE find = FindFirstFileW((dir + L"*").c_str(), &fd);
        if (find == INVALID_HANDLE_VALUE)
            continue;
        do
        {
            const std::wstring name = fd.cFileName;
            if (name == L"." || name == L"..")
                continue;
            if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
                has_subfolder = true;
            entries.push_back(name);
        } while (FindNextFileW(find, &fd));
        FindClose(find);

        auto exists = [&](const std::wstring& new_name) { return CCommon::IsFolder(skin_path + new_name); };
        if (!LegacyNames::ShouldRemoveObsoleteSkinFolder(folder, entries, has_subfolder, selected, exists))
            continue;
        for (const auto& file : entries)
        {
            const std::wstring file_path = dir + file;
            SetFileAttributesW(file_path.c_str(), FILE_ATTRIBUTE_NORMAL);    //Thumbs.db/desktop.ini thường là tệp ẩn/hệ thống
            DeleteFileW(file_path.c_str());
        }
        RemoveDirectoryW((skin_path + folder).c_str());
    }
}

void CSkinManager::Init()
{
    if (!m_init)    //Tránh tải lặp lại
    {
        RemoveObsoleteBundledSkinFolders(theApp.m_skin_path);

        //Lấy tên của tất cả skin
        CCommon::GetFiles((theApp.m_skin_path + L"*").c_str(), [&](const wstring& file_name)
            {
                if (CCommon::IsFolder(theApp.m_skin_path + file_name))
                    m_skins.push_back(file_name);
            });
        if (m_skins.empty())
            m_skins.push_back(L"");

        //Tải thiết lập riêng của tất cả skin
        CSettingsHelper ini;
        std::vector<std::wstring> skin_data_app_names = ini.GetAllAppName(SKIN_SETTINGS_PREFIX);
        for (const std::wstring& section_skin_name : skin_data_app_names)
        {
            std::wstring app_name = SKIN_SETTINGS_PREFIX + section_skin_name;
            //TM7/SK1: mục [skin_<tên cũ>] của bản cũ nạp vào skin tên mới - chỉ khi chưa có mục tên mới (tên mới thắng) TMNC-EXCEPTION: tên cũ để di trú
            const std::wstring skin_name = LegacyNames::MigrateSkinName(section_skin_name);
            if (skin_name != section_skin_name)
            {
                //Có mục tên mới, hoặc mục của một tên cũ mới hơn cùng trỏ tên mới này (vd. tsumind_Logo thắng tsudev_Logo): bỏ mục này
                const int rank = LegacyNames::SkinRenameRank(section_skin_name);
                const bool superseded = std::any_of(skin_data_app_names.begin(), skin_data_app_names.end(), [&](const std::wstring& other)
                    {
                        return other == skin_name
                            || (LegacyNames::MigrateSkinName(other) == skin_name && LegacyNames::SkinRenameRank(other) > rank);
                    });
                if (superseded)
                    continue;
            }
            //Kiểm tra skin có tồn tại không
            if (std::find(m_skins.begin(), m_skins.end(), skin_name) != m_skins.end())
            {
                CSkinFile skin_file;
                if (!skin_file.Load(skin_name))
                    continue;
                //Lấy tất cả mục hiển thị của skin
                std::set<CommonDisplayItem> skin_all_items;
                skin_file.GetSkinDisplayItems(skin_all_items);

                SkinSettingData data;
                //Màu văn bản
                ini.LoadMainWndColors(app_name.c_str(), L"text_color", skin_all_items, data.text_colors, 16384); //Thiết lập màu chữ mặc định tùy theo skin có tồn tại không; khi tệp skin không tồn tại thì màu chữ mặc định là trắng
                data.specify_each_item_color = ini.GetBool(app_name.c_str(), L"specify_each_item_color", false);
                //Phông chữ
                FontInfo default_font{};
                default_font.name = theApp.m_str_table.GetLanguageInfo().default_font_name.c_str();
                default_font.size = 10;
                ini.LoadFontData(app_name.c_str(), data.font, default_font);
                //Văn bản hiển thị
                ini.LoadDisplayStr(app_name.c_str(), data.disp_str, true);
                ini.LoadPluginDisplayStr(app_name.c_str(), data.disp_str, true);

                m_skin_setting_data_map[skin_name] = data;
            }
        }
        m_init = true;
    }
}

CSkinManager& CSkinManager::Instance()
{
    return m_instance;
}

std::wstring CSkinManager::GetSkinName(int index) const
{
    if (index >= 0 && index < static_cast<int>(m_skins.size()))
        return m_skins[index];
    else
        return std::wstring();
}

int CSkinManager::FindSkinIndex(const std::wstring& skin_name) const
{
    std::wstring _skin_name{ skin_name };
    SkinNameNormalize(_skin_name);
    for (size_t i{}; i < m_skins.size(); i++)
    {
        if (m_skins[i] == _skin_name)
            return static_cast<int>(i);
    }
    return 0;
}

bool CSkinManager::GetSkinSettingDataByIndex(int index, SkinSettingData& skin_data)
{
    std::wstring skin_name = GetSkinName(index);
    if (!skin_name.empty())
    {
        auto iter = m_skin_setting_data_map.find(skin_name);
        if (iter != m_skin_setting_data_map.end())
        {
            skin_data = iter->second;
            return true;
        }
    }
    return false;
}

const vector<wstring>& CSkinManager::GetSkinNames() const
{
    return m_skins;
}

int CSkinManager::Size() const
{
    return static_cast<int>(m_skins.size());
}

void CSkinManager::AddSkinSettingData(const std::wstring& skin_name, const SkinSettingData& data)
{
    m_skin_setting_data_map[skin_name] = data;
}

void CSkinManager::Save()
{
    //Lưu cấu hình riêng của tất cả skin
    CSettingsHelper ini;
    for (const auto& data : m_skin_setting_data_map)
    {
        std::wstring app_name = SKIN_SETTINGS_PREFIX + data.first;
        //Màu văn bản
        ini.SaveMainWndColors(app_name.c_str(), L"text_color", data.second.text_colors);
        ini.WriteBool(app_name.c_str(), L"specify_each_item_color", data.second.specify_each_item_color);
        //Phông chữ
        ini.SaveFontData(app_name.c_str(), data.second.font);
        //Văn bản hiển thị
        ini.SaveDisplayStr(app_name.c_str(), data.second.disp_str);
        ini.SavePluginDisplayStr(app_name.c_str(), data.second.disp_str);
    }

    //Xóa cấu hình của các skin không tồn tại
    //Lấy tất cả section cấu hình skin
    auto all_skin_section = ini.GetAllAppName(SKIN_SETTINGS_PREFIX);
    for (const auto& skin_name : all_skin_section)
    {
        //Kiểm tra cấu hình skin có tồn tại không
        auto iter = m_skin_setting_data_map.find(skin_name);
        //Nếu cấu hình skin không tồn tại thì xóa khỏi tệp ini (giữ mục tên skin cũ trước TM7 tới TM11 để hạ cấp không mất cài đặt)
        if (iter == m_skin_setting_data_map.end() && !LegacyNames::IsRenamedSkin(skin_name))
        {
            ini.RemoveSection(SKIN_SETTINGS_PREFIX + skin_name);
        }
    }

    ini.Save();
}

void CSkinManager::SkinSettingDataFronSkin(SkinSettingData& skin_setting_data, const CSkinFile& skin_file)
{
    //Lấy tất cả mục hiển thị của skin
    std::set<CommonDisplayItem> skin_all_items;
    skin_file.GetSkinDisplayItems(skin_all_items);
    //Lấy màu chữ của skin
    skin_setting_data.specify_each_item_color = skin_file.GetSkinInfo().specify_each_item_color;
    int i{};

    for (const auto& item : skin_all_items)
    {
        skin_setting_data.text_colors[item] = skin_file.GetSkinInfo().TextColor(i);
        i++;
    }
    //Lấy phông chữ của skin
    if (!skin_file.GetSkinInfo().font_info.name.IsEmpty())
    {
        skin_setting_data.font = skin_file.GetSkinInfo().font_info;
    }
    else
    {
        skin_setting_data.font.name = theApp.m_str_table.GetLanguageInfo().default_font_name.c_str();
        skin_setting_data.font.size = 10;
    }
    if (skin_file.GetSkinInfo().font_info.size >= MIN_FONT_SIZE && skin_file.GetSkinInfo().font_info.size <= MAX_FONT_SIZE)
        skin_setting_data.font.size = skin_file.GetSkinInfo().font_info.size;

    //Lấy văn bản hiển thị của mục
    if (!skin_file.GetLayoutInfo().no_label)
    {
        if (!skin_file.GetSkinInfo().display_text.IsInvalid())
        {
            for (const auto& display_item : skin_all_items)
                skin_setting_data.disp_str.Get(display_item) = skin_file.GetSkinInfo().display_text.GetConst(display_item);
        }
        //Lấy văn bản hiển thị mặc định của skin
        else
        {
            //Lấy văn bản hiển thị mặc định của tất cả mục hiển thị
            for (const auto& display_item : skin_all_items)
                skin_setting_data.disp_str.Get(display_item) = display_item.DefaultString(true);
        }
    }
}

void CSkinManager::SkinNameNormalize(std::wstring& skin_name)
{
    //Nếu trước tên có dấu gạch chéo thì bỏ đi
    if (!skin_name.empty() && (skin_name[0] == L'\\' || skin_name[0] == L'/'))
    {
        skin_name = skin_name.substr(1);
    }

}
