#pragma once
#include "DiskHealth.h"

//Đọc ổ hệ thống, tình trạng ổ vật lý và tệp ext4.vhdx của WSL (phiếu WR1). Chỉ đọc, không cần quyền quản trị, không gọi mạng,
//không gọi PowerShell. Có thể mất vài giây nên gọi ở luồng nền; tự khởi tạo COM cho luồng đó.
namespace DiskMonitor
{
    DiskHealth::Sample Read();
}
