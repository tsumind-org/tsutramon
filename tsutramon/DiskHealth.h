#pragma once
////////////////////////////////////////////////////////////////////////////////////////////////////
// DiskHealth.h - Khi nào cảnh báo về ổ đĩa (phiếu WR1, DISK_AND_WSL_SAFETY D1-D3). Logic thuần, chỉ dùng thư viện chuẩn;
// kiểm thử ở tests/DiskHealthTests.cpp với bộ đọc giả lập. Phần đọc Windows ở DiskMonitor.cpp.
////////////////////////////////////////////////////////////////////////////////////////////////////
#include <algorithm>
#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace DiskHealth
{
    //Giá trị MSFT_PhysicalDisk.HealthStatus; số khác là không rõ
    enum class Health { Healthy = 0, Warning = 1, Unhealthy = 2, Unknown = 5 };

    inline Health HealthFromCode(int code)
    {
        return code >= 0 && code <= 2 ? static_cast<Health>(code) : Health::Unknown;
    }

    struct Disk
    {
        std::wstring name;
        Health health{ Health::Unknown };
        std::wstring id;        //phân biệt hai ổ cùng mẫu; rỗng thì dùng tên
    };

    struct Vhdx
    {
        std::wstring path;
        uint64_t size{};
    };

    //Một lần đọc. total_bytes == 0: không đọc được dung lượng; disks rỗng: không đọc được tình trạng.
    struct Sample
    {
        uint64_t free_bytes{};
        uint64_t total_bytes{};
        std::vector<Disk> disks;
        std::vector<Vhdx> vhdx;
    };

    struct Settings
    {
        bool enable{ true };
        int free_percent{ 15 };
        int vhdx_growth_gb{ 10 };       //tăng từng này trong 24 giờ là nhanh
    };

    inline constexpr uint64_t kGiB = 1024ull * 1024 * 1024;
    inline constexpr int64_t kGrowthWindowSeconds = 24 * 60 * 60;

    //Phần trăm còn trống, làm tròn xuống; -1 nếu không biết
    inline int FreePercent(const Sample& sample)
    {
        if (sample.total_bytes == 0)
            return -1;
        return static_cast<int>(static_cast<double>((std::min)(sample.free_bytes, sample.total_bytes)) * 100.0 / static_cast<double>(sample.total_bytes));
    }

    inline Settings Clamp(Settings settings)
    {
        settings.free_percent = (std::min)((std::max)(settings.free_percent, 1), 50);
        settings.vhdx_growth_gb = (std::min)((std::max)(settings.vhdx_growth_gb, 1), 1024);
        return settings;
    }

    //Tình trạng xấu nhất trong các ổ đọc được; Unknown nếu không có ổ nào
    inline Health WorstHealth(const Sample& sample)
    {
        Health worst = Health::Unknown;
        for (const Disk& disk : sample.disks)
        {
            if (disk.health != Health::Unknown && (worst == Health::Unknown || static_cast<int>(disk.health) > static_cast<int>(worst)))
                worst = disk.health;
        }
        return worst;
    }

    enum class AlertKind { LowSpace, DiskHealth, VhdxGrowth };

    struct Alert
    {
        AlertKind kind{};
        std::wstring name;      //tên ổ hoặc đường dẫn VHDX
        int value{};            //phần trăm còn trống, hoặc số GiB đã tăng
        Health health{ Health::Unknown };
    };

    //Nhớ những gì đã báo để không lặp lại mỗi lần đọc
    class Tracker
    {
    public:
        std::vector<Alert> Evaluate(const Sample& sample, int64_t now_seconds, const Settings& raw_settings)
        {
            std::vector<Alert> alerts;
            const Settings settings = Clamp(raw_settings);
            if (!settings.enable)
                return alerts;

            const int free_percent = FreePercent(sample);
            if (free_percent >= 0)
            {
                if (free_percent < settings.free_percent && !m_low_space)
                {
                    m_low_space = true;
                    alerts.push_back({ AlertKind::LowSpace, L"", free_percent, Health::Unknown });
                }
                else if (free_percent >= settings.free_percent + 2)     //nới 2% để không báo đi báo lại quanh ngưỡng
                {
                    m_low_space = false;
                }
            }

            for (const Disk& disk : sample.disks)
            {
                if (disk.health == Health::Unknown)
                    continue;
                const std::wstring& key = disk.id.empty() ? disk.name : disk.id;
                auto known = m_health.find(key);
                const Health before = known == m_health.end() ? Health::Healthy : known->second;
                if (static_cast<int>(disk.health) > static_cast<int>(before))
                    alerts.push_back({ AlertKind::DiskHealth, disk.name, 0, disk.health });
                m_health[key] = disk.health;
            }

            for (const Vhdx& file : sample.vhdx)
            {
                auto& history = m_vhdx[file.path];
                history.erase(std::remove_if(history.begin(), history.end(),
                    [&](const std::pair<int64_t, uint64_t>& item) { return item.first > now_seconds || now_seconds - item.first > kGrowthWindowSeconds; }), history.end());
                history.push_back({ now_seconds, file.size });
                uint64_t smallest = file.size;
                for (const auto& item : history)
                    smallest = (std::min)(smallest, item.second);
                const uint64_t growth = file.size - smallest;
                if (growth >= static_cast<uint64_t>(settings.vhdx_growth_gb) * kGiB)
                {
                    alerts.push_back({ AlertKind::VhdxGrowth, file.path, static_cast<int>(growth / kGiB), Health::Unknown });
                    history.assign(1, { now_seconds, file.size });      //đo lại từ mức hiện tại
                }
            }
            return alerts;
        }

    private:
        bool m_low_space{ false };
        std::map<std::wstring, Health> m_health;
        std::map<std::wstring, std::vector<std::pair<int64_t, uint64_t>>> m_vhdx;
    };
}
