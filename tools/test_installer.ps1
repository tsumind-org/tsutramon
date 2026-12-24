# Dựng và kiểm bộ cài Windows trên máy chạy CI (dùng chung cho build.yml và release.yml): cài im lặng, mở app thật, cài đè khi app
# đang chạy, gỡ. Ảnh chụp màn hình để ở <OutDir>\anh. KHÔNG chạy trên máy đang dùng TsuTramon: script cài rồi gỡ bản theo người dùng.
param(
    [Parameter(Mandatory)] [string]$SourceDir,  # thư mục TsuTramon do make_package.ps1 dựng
    [Parameter(Mandatory)] [string]$Version,
    [Parameter(Mandatory)] [string]$OutDir
)
$ErrorActionPreference = 'Stop'
if (-not $env:GITHUB_ACTIONS) { throw 'Chỉ chạy trên GitHub Actions' }
$SourceDir = (Resolve-Path $SourceDir).Path
New-Item -ItemType Directory -Force -Path "$OutDir\anh" | Out-Null
$OutDir = (Resolve-Path $OutDir).Path

$iscc = "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe"
if (-not (Test-Path $iscc)) { throw "Không thấy Inno Setup 6 ở $iscc" }
& $iscc /Qp "/DAppVersion=$Version" "/DSourceDir=$SourceDir" "/DOutDir=$OutDir" packaging\windows\tsutramon.iss
if ($LASTEXITCODE -ne 0) { throw 'Dựng bộ cài thất bại' }
$setup = "$OutDir\tsutramon_${Version}_windows-x64-setup.exe"

$app = "$env:LOCALAPPDATA\Programs\TsuMIND\TsuTramon"
$exe = "$app\TsuTramon.exe"
$lnk = "$env:APPDATA\Microsoft\Windows\Start Menu\Programs\TsuMIND\TsuTramon.lnk"
$goKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\{A3D7C1E4-52B8-4F0E-9B6D-1C8E47F2A905}_is1'
$runKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'
$data = "$env:APPDATA\TsuMIND\TsuTramon"
$im = '/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART'

function Kiem([string]$ten, [bool]$dat) { if (-not $dat) { throw "TRƯỢT: $ten" }; "ĐẠT  $ten" }
function Chay([string]$tep, [string[]]$thamSo) {
    $p = Start-Process $tep -ArgumentList $thamSo -PassThru
    if (-not $p.WaitForExit(120000)) { $p.Kill(); throw "Quá 120 giây: $tep" }
    $p.ExitCode
}
function MoApp([string]$ten) {
    $p = Start-Process $exe -WorkingDirectory $app -PassThru
    Start-Sleep 8
    Add-Type -AssemblyName System.Windows.Forms, System.Drawing
    $b = [System.Windows.Forms.SystemInformation]::VirtualScreen
    $anh = New-Object System.Drawing.Bitmap $b.Width, $b.Height
    $g = [System.Drawing.Graphics]::FromImage($anh)
    try { $g.CopyFromScreen($b.Location, [System.Drawing.Point]::Empty, $b.Size); $anh.Save("$OutDir\anh\$ten.png") }
    catch { Write-Warning "Không chụp được màn hình: $_" }
    $p.Refresh()
    if ($p.HasExited) { throw "TRƯỢT: app thoát ngay, mã $($p.ExitCode)" }
    $p
}

# 1. Gói tự đủ DLL: mọi DLL của MFC/CRT mà exe và các DLL kèm theo cần đều nằm trong gói (máy Windows mới tinh không có sẵn)
$dumpbin = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -find "VC\Tools\MSVC\**\bin\Hostx64\x64\dumpbin.exe" | Select-Object -First 1
$can = Get-ChildItem "$SourceDir\*" -Include *.exe, *.dll | ForEach-Object { & $dumpbin /nologo /dependents $_.FullName } |
    Select-String '^\s+((mfc|msvcp|vcruntime|concrt)\w*\.dll)\s*$' | ForEach-Object { $_.Matches[0].Groups[1].Value.ToLower() } | Sort-Object -Unique
Kiem 'exe có cần MFC (phép kiểm không rỗng)' ($can -contains 'mfc140u.dll')
foreach ($d in $can) { Kiem "gói có $d" (Test-Path "$SourceDir\$d") }

# 2. Cài im lặng, không quyền quản trị
Kiem 'cài: mã thoát 0' ((Chay $setup ($im + "/LOG=$OutDir\cai.log")) -eq 0)
Kiem 'exe ở thư mục theo người dùng' (Test-Path $exe)
Kiem 'đúng exe của gói' ((Get-FileHash $exe).Hash -eq (Get-FileHash "$SourceDir\TsuTramon.exe").Hash)
Kiem 'kèm giấy phép' ((Test-Path "$app\LICENSE") -and (Test-Path "$app\LICENSE_CN") -and (Test-Path "$app\NOTICE.md"))
Kiem 'lối tắt trong nhóm TsuMIND' (Test-Path $lnk)
Kiem 'phiên bản trong danh sách ứng dụng' ((Get-ItemProperty $goKey).DisplayVersion -eq $Version)

# 3. Mở app thật
$p = MoApp 'sau-khi-cai'
'ĐẠT  app đang chạy sau 8 giây'    # MoApp ném lỗi nếu app đã thoát

# 4. Cài đè khi app đang chạy: app phải tự thoát theo đường bình thường và lưu cấu hình vào %APPDATA%
Set-ItemProperty $goKey -Name DisplayVersion -Value '0.0'
Kiem 'cài đè: mã thoát 0' ((Chay $setup ($im + "/LOG=$OutDir\cai-de.log")) -eq 0)
Kiem 'app cũ đã thoát' ($p.WaitForExit(5000))
Kiem 'cấu hình ở %APPDATA%' (Test-Path "$data\config.ini")
Kiem 'không ghi cấu hình cạnh chương trình' (-not (Test-Path "$app\config.ini"))
Kiem 'phiên bản được ghi lại' ((Get-ItemProperty $goKey).DisplayVersion -eq $Version)

# 5. Mở app khi số phiên bản trong danh sách ứng dụng còn cũ (như sau khi tự cập nhật tại chỗ): app tự sửa cho đúng
Set-ItemProperty $goKey -Name DisplayVersion -Value '0.0'
$p = MoApp 'sau-khi-cai-de'
$trongMa = [regex]::Match((Get-Content tsutramon\stdafx.h -Raw), '#define VERSION L"([^"]+)"').Groups[1].Value
Kiem 'app sửa số phiên bản trong danh sách ứng dụng' ((Get-ItemProperty $goKey).DisplayVersion -eq $trongMa)

# 6. Gỡ khi app đang chạy: sạch chương trình, lối tắt, tự khởi động; giữ dữ liệu người dùng
Set-ItemProperty $runKey -Name TsuTramon -Value "`"$exe`""
$tacVu = @{ TaskPath = '\TsuTramon\'; Trigger = (New-ScheduledTaskTrigger -AtLogOn) }
Register-ScheduledTask @tacVu -TaskName 'Autorun for thu' -Action (New-ScheduledTaskAction -Execute $exe) | Out-Null
Register-ScheduledTask @tacVu -TaskName 'Autorun for khac' -Action (New-ScheduledTaskAction -Execute 'C:\Cho khac\TsuTramon.exe') | Out-Null
#    Tệp do bản cập nhật tại chỗ thêm (có tên trong danh sách) và giao diện người dùng tự chép (không có tên)
New-Item -ItemType Directory -Force "$app\skins\99_BanSau", "$app\skins\cua-toi" | Out-Null
'<skin/>' | Set-Content "$app\skins\99_BanSau\skin.xml"
'<skin/>' | Set-Content "$app\skins\cua-toi\skin.xml"
Kiem 'gói có danh sách tệp' (Test-Path "$app\danh-sach-tep.txt")
Add-Content "$app\danh-sach-tep.txt" "skins\99_BanSau\skin.xml"
#    Thư mục người dùng tự trỏ sang chỗ khác: tệp ở đích phải còn
$dich = Join-Path $env:RUNNER_TEMP 'dich-lien-ket'
New-Item -ItemType Directory -Force $dich | Out-Null
'<skin/>' | Set-Content "$dich\skin.xml"
New-Item -ItemType Junction -Path "$app\skins\98_LienKet" -Target $dich | Out-Null
Add-Content "$app\danh-sach-tep.txt" "skins\98_LienKet\skin.xml"
$go = (Get-ItemProperty $goKey).UninstallString.Trim('"')
Kiem 'gỡ: mã thoát 0' ((Chay $go $im) -eq 0)
for ($i = 0; $i -lt 50 -and (Test-Path $go); $i++) { Start-Sleep -Milliseconds 200 }    # trình gỡ tự xoá mình sau khi thoát
Kiem 'không xoá xuyên liên kết' (Test-Path "$dich\skin.xml")
$con = @(Get-ChildItem $app -Recurse -Force -File | ForEach-Object FullName)
$con
Kiem 'chỉ còn giao diện người dùng tự chép' ($con.Count -eq 1 -and $con[0] -eq "$app\skins\cua-toi\skin.xml")
Kiem 'thư mục của bản sau đã xoá' (-not (Test-Path "$app\skins\99_BanSau"))
Kiem 'tác vụ tự khởi động đã xoá, tác vụ của bản khác còn' ((@(Get-ScheduledTask -TaskPath '\TsuTramon\').TaskName -join ',') -eq 'Autorun for khac')
Kiem 'lối tắt đã xoá' (-not (Test-Path $lnk))
Kiem 'mục ứng dụng đã xoá' (-not (Test-Path $goKey))
Kiem 'tự khởi động đã xoá' ($null -eq (Get-ItemProperty $runKey -Name TsuTramon -ErrorAction SilentlyContinue))
Kiem 'dữ liệu người dùng còn nguyên' (Test-Path "$data\config.ini")
"Bộ cài: $([IO.Path]::GetFileName($setup)), $((Get-Item $setup).Length) byte"
