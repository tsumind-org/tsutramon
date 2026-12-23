# Đóng gói bản phát hành (dùng chung cho release.yml và bước thử trong build.yml).
# Chép exe/dll + skins + giấy phép vào <WorkDir>\<Name>\TsuTramon rồi tạo zip TẤT ĐỊNH bằng tools/make_zip.py
# (thời gian mục = Epoch, thường là thời điểm commit; thứ tự và thuộc tính cố định).
# Giấy phép Anti 996 yêu cầu kèm nguyên văn giấy phép trong mọi bản phân phối.
param(
    [Parameter(Mandatory)] [string]$Name,       # vd tsutramon_26.11.2401_windows-x64
    [Parameter(Mandatory)] [string]$BinDir,     # thư mục chứa TsuTramon.exe
    [Parameter(Mandatory)] [string]$WorkDir,    # thư mục tạm để dựng cấu trúc gói
    [Parameter(Mandatory)] [string]$OutZip,
    [Parameter(Mandatory)] [long]$Epoch
)
$ErrorActionPreference = 'Stop'
$root = Join-Path $WorkDir $Name
$stage = Join-Path $root 'TsuTramon'     # thư mục gốc trong zip (từ 26.11.2401; trước đó tsudev-trafficmonitor)
if (Test-Path $root) { Remove-Item $root -Recurse -Force }
New-Item -ItemType Directory -Force -Path $stage | Out-Null
Copy-Item (Join-Path $BinDir 'TsuTramon.exe') $stage
Get-ChildItem (Join-Path $BinDir '*.dll') -ErrorAction SilentlyContinue | Copy-Item -Destination $stage
# DLL chạy kèm của Visual C++ (được phép phân phối lại): Windows mới cài không có sẵn, thiếu là app không mở được
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
foreach ($dll in 'mfc140u.dll', 'msvcp140.dll', 'vcruntime140.dll', 'vcruntime140_1.dll') {
    $nguon = & $vswhere -latest -products * -find "VC\Redist\MSVC\**\$dll" |
        Where-Object { $_ -match '\\Redist\\MSVC\\([\d.]+)\\x64\\Microsoft\.VC143\.(MFC|CRT)\\' } |
        Sort-Object { [version]([regex]::Match($_, '\\MSVC\\([\d.]+)\\').Groups[1].Value) } | Select-Object -Last 1
    if (-not $nguon) { throw "Không thấy $dll (x64, VC143) trong Visual Studio" }
    Copy-Item $nguon $stage
}
Copy-Item 'tsutramon\skins' $stage -Recurse
Copy-Item LICENSE, LICENSE_CN, LICENSE_VI.md, NOTICE.md, README.md, SECURITY.md $stage
# Danh sách tệp của gói (UTF-8 có BOM): cập nhật tại chỗ thay luôn tệp này, nên trình gỡ biết cả tệp do bản sau thêm vào
$ds = @(Get-ChildItem $stage -Recurse -File | ForEach-Object { [IO.Path]::GetRelativePath($stage, $_.FullName) }) + 'danh-sach-tep.txt'
[Array]::Sort($ds, [StringComparer]::Ordinal)
[IO.File]::WriteAllText((Join-Path $stage 'danh-sach-tep.txt'), ($ds -join "`r`n") + "`r`n", [Text.UTF8Encoding]::new($true))
python -I -X utf8 tools/make_zip.py --root $root --entry TsuTramon --out $OutZip --epoch $Epoch
if ($LASTEXITCODE -ne 0) { throw "make_zip.py thất bại" }
