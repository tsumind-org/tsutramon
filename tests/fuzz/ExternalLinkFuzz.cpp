// Fuzz bộ kiểm liên kết ra ngoài (ExternalLink.h): URL đến từ dữ liệu không tin cậy. Bất biến: URL được phép thì
// chuỗi tuần tự hoá lại cũng được phép, không đổi, và bắt đầu bằng "https://<host>/".
//   cl /std:c++17 /EHsc /utf-8 /Zi /fsanitize=address /fsanitize=fuzzer /I tsutramon tests\fuzz\ExternalLinkFuzz.cpp
//   clang++ -std=c++17 -g -fsanitize=address,undefined,fuzzer -I tsutramon tests/fuzz/ExternalLinkFuzz.cpp
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include "ExternalLink.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    const std::wstring in(data, data + size);
    const ExternalLink::Result r = ExternalLink::Check(in);
    if (r.allowed)
    {
        const ExternalLink::Result again = ExternalLink::Check(r.url);
        const std::wstring prefix = L"https://" + r.host + L"/";
        //Chuỗi chuẩn hoá có thể dài hơn chuỗi gốc đúng một dấu '/'
        if (r.url.size() <= ExternalLink::kMaxUrlLength && (!again.allowed || again.url != r.url))
            std::abort();
        if (r.url.compare(0, prefix.size(), prefix) != 0)
            std::abort();
    }
    return 0;
}
