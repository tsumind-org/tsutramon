# Dựng gói MSIX CHƯA KÝ để nộp Microsoft Store (Store ký lại; ADR-0006). Danh tính gói ở khoá "msix" của packaging/package.json.
param(
    [Parameter(Mandatory)] [string]$SourceDir,  # thư mục TsuTramon do make_package.ps1 dựng
    [Parameter(Mandatory)] [string]$Version,    # vd 26.12.2401
    [Parameter(Mandatory)] [string]$WorkDir,
    [Parameter(Mandatory)] [string]$OutDir
)
$ErrorActionPreference = 'Stop'
if ($Version -notmatch '^\d{1,5}\.\d{1,5}\.\d{1,5}$') { throw "Phiên bản không hợp lệ: $Version" }
$repo = Split-Path $PSScriptRoot
$m = (Get-Content -Raw -Encoding UTF8 "$repo\packaging\package.json" | ConvertFrom-Json).msix
# Bốn phần, cấm số 0 đầu; phần cuối Store giữ nên phải là 0
$v4 = (($Version -split '\.' | ForEach-Object { [int]$_ }) -join '.') + '.0'

$bin = Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin\10.*\x64\makeappx.exe" |
    Sort-Object { [version]$_.Directory.Parent.Name } | Select-Object -Last 1 -ExpandProperty DirectoryName
if (-not $bin) { throw 'Không thấy makeappx.exe (Windows SDK)' }

$stage = Join-Path $WorkDir 'msix'
if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
New-Item -ItemType Directory -Force -Path $stage, $OutDir | Out-Null
Copy-Item "$SourceDir\*" $stage -Recurse
Copy-Item "$repo\packaging\windows\msix\Assets" $stage -Recurse

$xml = Get-Content -Raw -Encoding UTF8 "$repo\packaging\windows\msix\AppxManifest.xml.in"
$gia = [ordered]@{ IDENTITY = $m.identityName; PUBLISHER = $m.publisher; PUBLISHERDISPLAY = $m.publisherDisplayName; VERSION = $v4
    DISPLAYNAME = $m.displayName; DESCRIPTION = $m.description; MINVERSION = $m.minVersion; MAXVERSION = $m.maxVersionTested }
foreach ($k in $gia.Keys) {
    if (-not $gia[$k]) { throw "Thiếu giá trị $k" }
    $xml = $xml.Replace("@@$k@@", [Security.SecurityElement]::Escape($gia[$k]))
}
if ($xml -cmatch '@@[A-Z]+@@') { throw 'Manifest còn ô chưa thay' }
# Hai giá trị ứng dụng ghi sẵn phải trùng gói: lệch thì app không nhận ra bản Store hoặc không bật được tự khởi động
$h = Get-Content -Raw -Encoding UTF8 "$repo\tsutramon\StoreApp.h"
if ($h -cnotmatch ('PACKAGE_FAMILY\[\] = L"' + [regex]::Escape($m.packageFamilyName) + '"')) { throw 'StoreApp.h: PACKAGE_FAMILY khác packaging/package.json' }
$task = [regex]::Match($h, 'STARTUP_TASK_ID\[\] = L"([^"]+)"').Groups[1].Value
if (-not $task -or -not $xml.Contains("TaskId=`"$task`"")) { throw 'StoreApp.h: STARTUP_TASK_ID khác TaskId trong manifest' }
[IO.File]::WriteAllText("$stage\AppxManifest.xml", $xml, [Text.UTF8Encoding]::new($false))

# Chỉ mục tài nguyên: để Windows chọn đúng cỡ biểu tượng. Bỏ mục <packaging>: mọi biểu tượng nằm trong một gói, không tách gói con.
$cfg = Join-Path $WorkDir 'priconfig.xml'
& "$bin\makepri.exe" createconfig /cf $cfg /dq vi-VN /o | Out-Null
if ($LASTEXITCODE -ne 0) { throw 'makepri createconfig thất bại' }
$c = [xml](Get-Content -Raw $cfg)
$p = $c.SelectSingleNode('/resources/packaging')
if ($p) { [void]$p.ParentNode.RemoveChild($p) }
$c.Save($cfg)
& "$bin\makepri.exe" new /pr $stage /cf $cfg /mn "$stage\AppxManifest.xml" /of "$stage\resources.pri" /o | Out-Null
if ($LASTEXITCODE -ne 0) { throw 'makepri new thất bại' }

$msix = Join-Path (Resolve-Path $OutDir) ($m.file.Replace('{version}', $Version))
& "$bin\makeappx.exe" pack /o /h SHA256 /d $stage /p $msix | Out-Host
if ($LASTEXITCODE -ne 0) { throw 'makeappx thất bại' }
"Gói Store: $([IO.Path]::GetFileName($msix)), phiên bản $v4, $((Get-Item $msix).Length) byte" | Out-Host
$msix
