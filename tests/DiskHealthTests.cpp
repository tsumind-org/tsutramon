// Kiểm thử cảnh báo ổ đĩa (DiskHealth.h, phiếu WR1) với bộ đọc giả lập. Không đọc ổ thật.
//   cl /std:c++17 /EHsc /W4 /WX /utf-8 /I tsutramon tests\DiskHealthTests.cpp
//   g++ -std=c++17 -Wall -Wextra -Werror -I tsutramon tests/DiskHealthTests.cpp
#include <cstdio>
#include "DiskHealth.h"

using namespace DiskHealth;

static int g_checks = 0;
static int g_failed = 0;
#define CHECK(expr) do { ++g_checks; if (!(expr)) { ++g_failed; std::printf("LOI dong %d: %s\n", __LINE__, #expr); } } while (0)

static Sample Space(uint64_t free_gb, uint64_t total_gb)
{
    Sample s;
    s.free_bytes = free_gb * kGiB;
    s.total_bytes = total_gb * kGiB;
    return s;
}

static void TestLowSpace()
{
    Tracker tracker;
    Settings settings;
    CHECK(FreePercent(Space(15, 100)) == 15);
    CHECK(FreePercent(Space(0, 0)) == -1);
    CHECK(FreePercent(Space(200, 100)) == 100);
    CHECK(tracker.Evaluate(Space(15, 100), 0, settings).empty());       //đúng ngưỡng chưa phải "dưới"
    auto alerts = tracker.Evaluate(Space(14, 100), 1, settings);
    CHECK(alerts.size() == 1 && alerts[0].kind == AlertKind::LowSpace && alerts[0].value == 14);
    CHECK(tracker.Evaluate(Space(10, 100), 2, settings).empty());       //không lặp
    CHECK(tracker.Evaluate(Space(16, 100), 3, settings).empty());       //chưa đủ 2%
    CHECK(tracker.Evaluate(Space(14, 100), 4, settings).empty());
    CHECK(tracker.Evaluate(Space(17, 100), 5, settings).empty());       //đã hồi
    CHECK(tracker.Evaluate(Space(14, 100), 6, settings).size() == 1);
    CHECK(tracker.Evaluate(Space(0, 0), 7, settings).empty());          //không đọc được: không báo

    Tracker custom;
    settings.free_percent = 30;
    CHECK(custom.Evaluate(Space(29, 100), 0, settings).size() == 1);
    settings.free_percent = 0;
    CHECK(Clamp(settings).free_percent == 1);
    settings.free_percent = 99;
    CHECK(Clamp(settings).free_percent == 50);
    Tracker off;
    settings.enable = false;
    CHECK(off.Evaluate(Space(1, 100), 0, settings).empty());
}

static void TestHealth()
{
    CHECK(HealthFromCode(0) == Health::Healthy);
    CHECK(HealthFromCode(1) == Health::Warning);
    CHECK(HealthFromCode(2) == Health::Unhealthy);
    CHECK(HealthFromCode(5) == Health::Unknown);
    CHECK(HealthFromCode(-1) == Health::Unknown);

    Tracker tracker;
    const Settings settings;
    Sample s = Space(50, 100);
    CHECK(WorstHealth(s) == Health::Unknown);
    s.disks = { { L"A", Health::Healthy, L"" }, { L"B", Health::Unknown, L"" } };
    CHECK(WorstHealth(s) == Health::Healthy);
    CHECK(tracker.Evaluate(s, 0, settings).empty());
    s.disks[0].health = Health::Warning;
    auto alerts = tracker.Evaluate(s, 1, settings);
    CHECK(alerts.size() == 1 && alerts[0].kind == AlertKind::DiskHealth && alerts[0].name == L"A" && alerts[0].health == Health::Warning);
    CHECK(tracker.Evaluate(s, 2, settings).empty());
    s.disks[0].health = Health::Unhealthy;
    CHECK(tracker.Evaluate(s, 3, settings).size() == 1);                //nặng hơn: báo lại
    CHECK(WorstHealth(s) == Health::Unhealthy);
    s.disks[0].health = Health::Unknown;
    CHECK(tracker.Evaluate(s, 4, settings).empty());
    s.disks[0].health = Health::Unhealthy;
    CHECK(tracker.Evaluate(s, 5, settings).empty());                    //đọc hụt một lần không làm báo lại

    Tracker twins;                                                      //hai ổ cùng mẫu, một lỗi một tốt: chỉ báo một lần
    s.disks = { { L"SSD", Health::Warning, L"1" }, { L"SSD", Health::Healthy, L"2" } };
    CHECK(twins.Evaluate(s, 0, settings).size() == 1);
    CHECK(twins.Evaluate(s, 1, settings).empty());
    CHECK(twins.Evaluate(s, 2, settings).empty());
}

static void TestVhdxGrowth()
{
    Tracker tracker;
    const Settings settings;
    const int64_t hour = 3600;
    auto at = [](uint64_t gb) { Sample s; s.vhdx = { { L"C:\\wsl\\ext4.vhdx", gb * kGiB } }; return s; };
    CHECK(tracker.Evaluate(at(100), 0, settings).empty());              //lần đầu chỉ lấy mốc
    CHECK(tracker.Evaluate(at(109), 5 * hour, settings).empty());
    auto alerts = tracker.Evaluate(at(110), 6 * hour, settings);
    CHECK(alerts.size() == 1 && alerts[0].kind == AlertKind::VhdxGrowth && alerts[0].value == 10);
    CHECK(tracker.Evaluate(at(111), 7 * hour, settings).empty());       //đo lại từ 110
    CHECK(tracker.Evaluate(at(90), 8 * hour, settings).empty());        //nén xong
    CHECK(tracker.Evaluate(at(100), 9 * hour, settings).size() == 1);

    Tracker slow;                                                       //tăng chậm: 9 GiB mỗi 25 giờ
    for (int i = 0; i < 10; ++i)
        CHECK(slow.Evaluate(at(100 + 9 * static_cast<uint64_t>(i)), 25 * hour * i, settings).empty());
    Tracker clock_back;                                                 //đồng hồ bị chỉnh lùi
    CHECK(clock_back.Evaluate(at(100), 100 * hour, settings).empty());
    CHECK(clock_back.Evaluate(at(200), 0, settings).empty());
}

int main()
{
    TestLowSpace();
    TestHealth();
    TestVhdxGrowth();
    std::printf("DiskHealthTests: %d phep kiem, %d loi\n", g_checks, g_failed);
    return g_failed == 0 ? 0 : 1;
}
