# Cài thử gói MSIX trên máy CI bằng chứng thư tạm (không dùng cho bản phát hành), mở app thật, kiểm chỗ lưu dữ liệu, rồi gỡ.
# Chạy bằng Windows PowerShell 5.1 (mô-đun Appx). KHÔNG chạy trên máy đang dùng TsuTramon.
param(
    [Parameter(Mandatory)] [string]$Msix,
    [Parameter(Mandatory)] [string]$OutDir
)
$ErrorActionPreference = 'Stop'
if (-not $env:GITHUB_ACTIONS) { throw 'Chỉ chạy trên GitHub Actions' }
New-Item -ItemType Directory -Force -Path "$OutDir\anh" | Out-Null
$OutDir = (Resolve-Path $OutDir).Path
$m = (Get-Content -Raw -Encoding UTF8 packaging\package.json | ConvertFrom-Json).msix
function Kiem([string]$ten, [bool]$dat) { if (-not $dat) { throw "TRƯỢT: $ten" }; "ĐẠT  $ten" }

# Ký một BẢN SAO bằng chứng thư tạm; tệp nộp Store giữ nguyên, không ký
$thu = Join-Path $env:RUNNER_TEMP 'thu.msix'
Copy-Item $Msix $thu -Force
$cert = New-SelfSignedCertificate -Type Custom -Subject $m.publisher -KeyUsage DigitalSignature -CertStoreLocation Cert:\CurrentUser\My `
    -FriendlyName 'TsuTramon thu CI' -TextExtension @('2.5.29.37={text}1.3.6.1.5.5.7.3.3', '2.5.29.19={text}')
$cer = Join-Path $env:RUNNER_TEMP 'thu.cer'
Export-Certificate -Cert $cert -FilePath $cer | Out-Null
Import-Certificate -FilePath $cer -CertStoreLocation Cert:\LocalMachine\TrustedPeople | Out-Null
$signtool = Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin\10.*\x64\signtool.exe" | Sort-Object { [version]$_.Directory.Parent.Name } | Select-Object -Last 1
& $signtool.FullName sign /fd SHA256 /sha1 $cert.Thumbprint $thu
if ($LASTEXITCODE -ne 0) { throw 'Ký thử thất bại' }

Add-AppxPackage -Path $thu
$goi = Get-AppxPackage -Name $m.identityName
Kiem 'đã cài gói' ($null -ne $goi)
Kiem 'đúng họ gói do Store cấp' ($goi.PackageFamilyName -eq $m.packageFamilyName)
$du = "$env:LOCALAPPDATA\Packages\$($goi.PackageFamilyName)\LocalState"   # StoreApp::PackageDataDir

$that = "$env:APPDATA\TsuMIND\TsuTramon"
$cu = "$env:APPDATA\tsutramon"   # chỗ dữ liệu tới 26.12.2403
Add-Type -Namespace Win -Name Api -MemberDefinition @'
[DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr FindWindow(string lop, string ten);
[DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint msg, IntPtr w, IntPtr l);
'@
$lop = [regex]::Match((Get-Content -Raw -Encoding UTF8 tsutramon\stdafx.h), '#define APP_CLASS_NAME _T\("([^"]+)"\)').Groups[1].Value

# Mở app từ gói, chụp màn hình, thoát theo đường bình thường (ID_APP_EXIT) để app lưu cấu hình
function Mo-Thoat([string]$ten) {
    Start-Process "shell:AppsFolder\$($goi.PackageFamilyName)!TsuTramon"
    Start-Sleep 10
    $p = @(Get-Process TsuTramon -ErrorAction SilentlyContinue)
    Add-Type -AssemblyName System.Windows.Forms, System.Drawing
    $b = [System.Windows.Forms.SystemInformation]::VirtualScreen
    $anh = New-Object System.Drawing.Bitmap $b.Width, $b.Height
    try { [System.Drawing.Graphics]::FromImage($anh).CopyFromScreen($b.Location, [System.Drawing.Point]::Empty, $b.Size); $anh.Save("$OutDir\anh\$ten.png") }
    catch { Write-Warning "Không chụp được màn hình: $_" }
    Kiem "${ten}: app đang chạy" ($p.Count -eq 1)
    Kiem "${ten}: chạy từ thư mục gói" ($p[0].Path -eq "$($goi.InstallLocation)\TsuTramon.exe")
    $h = [Win.Api]::FindWindow($lop, [NullString]::Value)   # $null thường thành chuỗi rỗng: chỉ khớp cửa sổ không tiêu đề
    Kiem "${ten}: tìm thấy cửa sổ chính" ($h -ne [IntPtr]::Zero)
    [void][Win.Api]::PostMessage($h, 0x111, [IntPtr]0xE141, [IntPtr]::Zero)
    Kiem "${ten}: app tự thoát" ($p[0].WaitForExit(10000))
    Kiem "${ten}: không ghi vào thư mục cài" (-not (Test-Path "$($goi.InstallLocation)\global_cfg.ini"))
}

try {
    # Máy đã dùng bản .exe: bản Store dùng tiếp cấu hình có sẵn
    if (Test-Path "$that\config.ini") { Remove-Item $that -Recurse -Force }
    New-Item -ItemType Directory -Force $that | Out-Null
    Set-Content "$that\config.ini" "[config]`r`nthu_msix = 1" -Encoding Unicode
    $cu_dai = (Get-Item "$that\config.ini").Length
    Mo-Thoat 'ban-store-co-cau-hinh-cu'
    Get-ChildItem $that, $du -Recurse -ErrorAction SilentlyContinue | ForEach-Object { "  $($_.FullName) $($_.Length)" }
    Kiem 'dùng tiếp cấu hình của bản .exe' ((Get-Item "$that\config.ini").Length -gt $cu_dai)

    # Máy chỉ có dữ liệu ở chỗ cũ: chép vào thư mục riêng của gói, chỗ cũ còn nguyên
    foreach ($d in $that, $du) { if (Test-Path $d) { Remove-Item $d -Recurse -Force } }
    New-Item -ItemType Directory -Force $cu | Out-Null
    Set-Content "$cu\config.ini" "[config]`r`nthu_msix = 1" -Encoding Unicode
    $goc = (Get-FileHash "$cu\config.ini").Hash
    Mo-Thoat 'ban-store-cho-cu'
    Get-ChildItem $cu, $that, $du -Recurse -ErrorAction SilentlyContinue | ForEach-Object { "  $($_.FullName) $($_.Length)" }
    Kiem 'chép dữ liệu chỗ cũ vào thư mục riêng của gói' ((Test-Path "$du\config.ini") -and (Get-Item "$du\config.ini").Length -gt $cu_dai)
    Kiem 'chỗ cũ không bị sửa' ((Get-FileHash "$cu\config.ini").Hash -eq $goc)

    # Nâng từ bản Store 26.12.2402: dữ liệu ở chỗ Windows ảo hoá cho %APPDATA%\tsutramon
    foreach ($d in $that, $du, $cu) { if (Test-Path $d) { Remove-Item $d -Recurse -Force } }
    $ao = "$env:LOCALAPPDATA\Packages\$($goi.PackageFamilyName)\LocalCache\Roaming\tsutramon"
    New-Item -ItemType Directory -Force $ao | Out-Null
    Set-Content "$ao\config.ini" "[config]`r`nthu_msix = 1" -Encoding Unicode
    'giu' | Set-Content "$ao\ghi-chu.txt"
    Mo-Thoat 'ban-store-nang-tu-2402'
    Get-ChildItem $cu, $that, $du, $ao -Recurse -ErrorAction SilentlyContinue | ForEach-Object { "  $($_.FullName) $($_.Length)" }
    Kiem 'nâng từ bản Store 26.12.2402: dữ liệu sang đủ' ((Test-Path "$du\ghi-chu.txt") -and (Get-Item "$du\config.ini").Length -gt $cu_dai)
    Remove-Item $ao -Recurse -Force

    # Máy mới: dữ liệu chỉ ở thư mục riêng của gói
    foreach ($d in $that, $du, $cu) { if (Test-Path $d) { Remove-Item $d -Recurse -Force } }
    Mo-Thoat 'ban-store'
    Get-ChildItem $that, $du -Recurse -ErrorAction SilentlyContinue | ForEach-Object { "  $($_.FullName) $($_.Length)" }
    Kiem 'cấu hình ở thư mục riêng của gói' (Test-Path "$du\config.ini")
    Kiem 'không tạo cấu hình ở %APPDATA% thật' (-not (Test-Path "$that\config.ini"))
}
finally {
    Get-Process TsuTramon -ErrorAction SilentlyContinue | Stop-Process -Force
    Get-AppxPackage -Name $m.identityName | Remove-AppxPackage
}
Kiem 'gỡ sạch gói' ($null -eq (Get-AppxPackage -Name $m.identityName))
Kiem 'gỡ xoá dữ liệu của gói' (-not (Test-Path "$du\config.ini"))
