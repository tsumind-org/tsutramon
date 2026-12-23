# Hướng dẫn phát triển - TsuTramon

## 1. Target phát hành

- Windows: chỉ `x64` (ADR-0005). `x86` và `ARM64EC` chỉ dựng thử bằng tay: workflow "Build", ô `kien_truc_phu`.
- Bộ cài: `packaging/windows/tsutramon.iss`. `tools/test_installer.ps1` dựng và cài thử, chỉ chạy trên GitHub Actions; ảnh chụp màn hình ở artifact
  `tsutramon_bo-cai-thu_*`.

## 2. Vòng lặp nhanh (Debug, tiến trình x64)

Cần Windows 10/11, Visual Studio 2022 với MFC v143:

```bat
msbuild tsutramon_Lite.sln -p:Configuration="Debug (lite)" -p:Platform=x64
```

Test logic thuần (từ "x64 Native Tools Command Prompt"):

```bat
cl /nologo /std:c++17 /EHsc /W4 /WX /utf-8 /I tsutramon tests\DiskHealthTests.cpp && DiskHealthTests.exe
```

`DiskHealthTests`, `ExternalLinkTests` chạy được cả trên Linux bằng `g++ -std=c++17 -I tsutramon <tệp>`. Các test còn lại cần Windows; CI chạy đủ ở job
"Kiểm thử C++".

## 3. Kiểm trước khi đẩy

```bash
python3 tools/check_urls.py && python3 tools/check_i18n.py && python3 tools/check_version.py
bash scripts/check-standards.sh
NAMING_LEGACY=full NAMING_STRICT=1 bash .standards/scripts/check-naming.sh
cd website && npm run build && node scripts/check-dist.mjs
```

## 4. Độ chính xác

Không áp dụng: ứng dụng không chuyển đổi định dạng. Xuất CSV có `tests/HistoryCsvTests.cpp`.
