# Thử thật trên Windows của CI (workflow "Thử thật trên Windows"): cài bản có số phiên bản HẠ THẤP, chụp mọi hộp thoại, gây cảnh báo ổ đĩa,
# thoát khi modal cập nhật đang mở, rồi bấm "Cập nhật ngay" để app tự lên bản đang phát hành thật và tự mở lại (APP_INTEGRITY 2.7.2).
# Ảnh và kết quả ở <OutDir>. KHÔNG chạy trên máy đang dùng TsuTramon.
param(
    [Parameter(Mandatory)] [string]$SourceDir,  # thư mục TsuTramon do make_package.ps1 dựng, phiên bản đã hạ
    [Parameter(Mandatory)] [string]$Version,    # phiên bản đã hạ
    [Parameter(Mandatory)] [string]$Latest,     # bản đang phát hành, vd 26.12.2402
    [Parameter(Mandatory)] [string]$LatestZip,  # gói .zip của bản đang phát hành, để so tệp sau cập nhật
    [Parameter(Mandatory)] [string]$OutDir
)
$ErrorActionPreference = 'Stop'
if (-not $env:GITHUB_ACTIONS) { throw 'Chỉ chạy trên GitHub Actions' }
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
$OutDir = (Resolve-Path $OutDir).Path
$app = "$env:LOCALAPPDATA\Programs\TsuMIND\TsuTramon"
$exe = "$app\TsuTramon.exe"
$data = "$env:APPDATA\TsuMIND\TsuTramon"
$cu = "$env:APPDATA\tsutramon"   # chỗ dữ liệu tới 26.12.2403
$ini = "$data\config.ini"
$goKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\{A3D7C1E4-52B8-4F0E-9B6D-1C8E47F2A905}_is1'

Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type @"
using System; using System.Text; using System.Runtime.InteropServices;
public class W {
  public delegate bool EP(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] public static extern bool EnumWindows(EP f, IntPtr l);
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetClassName(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
  [DllImport("user32.dll")] public static extern IntPtr GetDlgItem(IntPtr h, int id);
  [DllImport("kernel32.dll", CharSet=CharSet.Unicode, SetLastError=true)] public static extern bool MoveFileExW(string a, string b, uint f);
  public static int DoiTen(string a, string b) { return MoveFileExW(a, b, 0) ? 0 : Marshal.GetLastWin32Error(); }
  public static IntPtr Tim(uint pid, string cls, string ten, bool hien) {
    IntPtr kq = IntPtr.Zero;
    EnumWindows((h,l)=>{ uint p; GetWindowThreadProcessId(h, out p); if (p!=pid || (hien && !IsWindowVisible(h))) return true;
      var c=new StringBuilder(256); GetClassName(h,c,256); var t=new StringBuilder(256); GetWindowText(h,t,256);
      if (c.ToString()==cls && (String.IsNullOrEmpty(ten) || t.ToString()==ten)) { kq=h; return false; } return true; }, IntPtr.Zero);
    return kq;
  }
}
"@
function Kiem([string]$ten, [bool]$dat) { if (-not $dat) { Chup 'luc-truot'; throw "TRƯỢT: $ten" }; "ĐẠT  $ten" }
function Chup([string]$ten) {
    $b = [System.Windows.Forms.SystemInformation]::VirtualScreen
    $anh = New-Object System.Drawing.Bitmap $b.Width, $b.Height
    $g = [System.Drawing.Graphics]::FromImage($anh)
    $g.CopyFromScreen($b.Location, [System.Drawing.Point]::Empty, $b.Size); $anh.Save("$OutDir\$ten.png")
}
function Cho([int]$giay, [scriptblock]$dk) {
    for ($i = 0; $i -lt $giay * 2; $i++) { if (& $dk) { return $true }; Start-Sleep -Milliseconds 500 }
    $false
}
function MoApp([string]$tep = $exe) { $p = Start-Process $tep -WorkingDirectory (Split-Path $tep) -PassThru; Start-Sleep 5; if ($p.HasExited) { throw "TRƯỢT: app thoát ngay, mã $($p.ExitCode)" }; $p }
function CuaSoChinh($p) { [W]::Tim([uint32]$p.Id, 'TsuTramon_r7XZaS4p', $null, $false) }
function Modal($p) { [W]::Tim([uint32]$p.Id, '#32770', 'TsuTramon', $true) }
function Thoat($p) {
    $h = CuaSoChinh $p
    if ($h -eq [IntPtr]::Zero) { throw 'TRƯỢT: không thấy cửa sổ chính' }
    [void][W]::PostMessage($h, 0x0111, [IntPtr]57665, [IntPtr]::Zero)   # ID_APP_EXIT
    $p.WaitForExit(15000)
}
function DatIni([string]$muc, [string]$khoa, [string]$giaTri) {
    $s = [IO.File]::ReadAllText($ini)
    $moi = [regex]::Replace($s, "(?ms)(^\[$muc\][^\[]*?^$khoa\s*=\s*)[^\r\n]*", "`${1}$giaTri")
    if ($moi -eq $s -and $s -notmatch "(?ms)^\[$muc\][^\[]*?^$khoa\s*=\s*$giaTri\s*$") { throw "Không đặt được [$muc] $khoa" }
    [IO.File]::WriteAllText($ini, $moi, [Text.UTF8Encoding]::new($true))
}

# Hiện mọi biểu tượng khay thay vì ẩn sau mũi tên, để ảnh chụp thấy huy hiệu bản cũ ở khay
Set-ItemProperty 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer' EnableAutoTray 0 -Type DWord
Stop-Process -Name explorer -Force -ErrorAction SilentlyContinue
if (-not (Cho 20 { Get-Process explorer -ErrorAction SilentlyContinue })) { Start-Process explorer }
Start-Sleep 5

# 1. Cài bản đã hạ phiên bản
$iscc = "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe"
& $iscc /Qp "/DAppVersion=$Version" "/DSourceDir=$((Resolve-Path $SourceDir).Path)" "/DOutDir=$env:RUNNER_TEMP\cai" packaging\windows\tsutramon.iss
if ($LASTEXITCODE -ne 0) { throw 'Dựng bộ cài thất bại' }
$c = Start-Process "$env:RUNNER_TEMP\cai\tsutramon_${Version}_windows-x64-setup.exe" -ArgumentList '/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART' -PassThru -Wait
Kiem "cài bản $Version" ($c.ExitCode -eq 0 -and (Get-Item $exe).VersionInfo.FileVersion -eq $Version)

# 2. Không có mạng tới GitHub: chụp mọi hộp thoại; ổ hệ thống sắp đầy thì có cảnh báo
$hosts = "$env:SystemRoot\System32\drivers\etc\hosts"
$hostsGoc = [IO.File]::ReadAllText($hosts)
[IO.File]::WriteAllText($hosts, "$hostsGoc`r`n0.0.0.0 github.com`r`n"); ipconfig /flushdns | Out-Null
# Nâng cấp từ bản đang phát hành thật: chạy gói đó trước để nó tự ghi cấu hình và lịch sử, rồi mới mở bản thử
New-Item -ItemType Directory -Force "$cu\plugins" | Out-Null
'thu' | Set-Content "$cu\plugins\thu.ini"
[IO.File]::WriteAllText("$cu\config.ini", "[general]`r`ncheck_update_when_start = false`r`n[config]`r`nshow_task_bar_wnd = true`r`n[other]`r`ndebug_log = true`r`n", [Text.UTF8Encoding]::new($true))
Expand-Archive $LatestZip "$env:RUNNER_TEMP\truoc" -Force
$truoc = "$env:RUNNER_TEMP\truoc\TsuTramon"
"[config]`r`nportable_mode = false" | Set-Content "$truoc\global_cfg.ini"
$p = MoApp "$truoc\TsuTramon.exe"
Kiem "bản $Latest chạy và thoát" (Thoat $p)
$noi = if (Test-Path $ini) { $data } else { $cu }   # chỗ bản đang phát hành để dữ liệu (tới 26.12.2403: chỗ cũ)
"Bản $Latest để dữ liệu ở $noi"
Kiem "bản $Latest đã ghi lịch sử" (Test-Path "$noi\history_traffic.dat")
$ls = @(Get-Content "$noi\history_traffic.dat")
$moi = @('lines: "2"', $ls[1], '2026/01/02 111/222')
[IO.File]::WriteAllText("$noi\history_traffic.dat", ($moi -join "`r`n") + "`r`n")   # một ngày cũ, để nhận ra lịch sử đã sang đủ
$goc = [IO.File]::ReadAllText("$noi\config.ini"); $gocLs = (Get-FileHash "$noi\history_traffic.dat").Hash
$o = Get-PSDrive $env:SystemDrive.TrimEnd(':')
$chiem = [long]($o.Free - 0.08 * ($o.Free + $o.Used))
$day = "$env:SystemDrive\thu-o-day.bin"
if ($chiem -gt 0) { fsutil file createnew $day $chiem | Out-Null }
$o = Get-PSDrive $env:SystemDrive.TrimEnd(':')
Kiem 'ổ hệ thống còn dưới 15%' ($o.Free / ($o.Free + $o.Used) -lt 0.15)
# Thông báo cảnh báo ổ đĩa và chữ trong hộp thoại: xem ảnh bằng mắt, không có phép kiểm tự động
$p = MoApp
Chup 'app-dang-chay'
Kiem 'chặn GitHub có hiệu lực: chưa có modal cập nhật' (-not (Cho 8 { (Modal $p) -ne [IntPtr]::Zero }))
Kiem 'chép cấu hình sang chỗ mới' ((Test-Path $ini) -and [IO.File]::ReadAllText($ini).Contains('debug_log = true'))
Kiem 'lịch sử sang chỗ mới' ([IO.File]::ReadAllText("$data\history_traffic.dat").Contains('2026/01/02 111/222'))
Kiem 'chép cả thư mục con' (Test-Path "$data\plugins\thu.ini")
Start-Sleep 58
for ($i = 1; $i -le 4; $i++) { Chup "canh-bao-o-dia-$i"; Start-Sleep 3 }
powershell -NoProfile -ExecutionPolicy Bypass -File tools\chup_man_hinh.ps1 -OutDir "$OutDir\hop-thoai" -Mode soat
Remove-Item $day -ErrorAction SilentlyContinue
foreach ($t in 'skin', 'plugin', 'about', 'history') { Kiem "mở được hộp thoại $t" (Test-Path "$OutDir\hop-thoai\${t}_t0_p0.png") }
Kiem 'chụp được hộp thoại Cài đặt' (@(Get-ChildItem "$OutDir\hop-thoai\options_t*.png" -ErrorAction SilentlyContinue).Count -ge 3)
Kiem 'thoát bình thường' (Thoat $p)
if ($noi -eq $cu) { Kiem 'chỗ cũ không bị sửa' ([IO.File]::ReadAllText("$cu\config.ini") -eq $goc -and (Get-FileHash "$cu\history_traffic.dat").Hash -eq $gocLs) }

# 3. Có bản mới: modal hiện, kể cả khi cấu hình cũ đã tắt kiểm bản mới và bật ngoại tuyến; "Thoát" khi modal đang mở phải thoát hẳn
[IO.File]::WriteAllText($hosts, $hostsGoc); ipconfig /flushdns | Out-Null
$s = [IO.File]::ReadAllText($ini) -replace '(?m)^(check_update_when_start|offline_mode)\s*=.*\r?\n', ''
$s = $s -replace '(?m)^\[general\]\r?\n', "[general]`r`ncheck_update_when_start = false`r`noffline_mode = true`r`n"
Kiem 'đặt được cấu hình cũ' ($s.Contains('offline_mode = true'))
[IO.File]::WriteAllText($ini, $s, [Text.UTF8Encoding]::new($true))
DatIni 'notify_tip' 'disk_free_percent' '23'
New-Item -ItemType Directory -Force "$app\skins\cua-toi" | Out-Null
'<skin/>' | Set-Content "$app\skins\cua-toi\skin.xml"
$p = MoApp
Kiem 'modal cập nhật tự hiện' (Cho 60 { (Modal $p) -ne [IntPtr]::Zero })
Start-Sleep 2; Chup 'modal-cap-nhat'
Kiem 'thoát khi modal đang mở' (Thoat $p)

# 4. Bấm "Cập nhật ngay": tự tải, thay tệp, tự mở lại đúng một lần, dữ liệu còn
$p = MoApp
Kiem 'modal cập nhật hiện lại' (Cho 60 { (Modal $p) -ne [IntPtr]::Zero })
[void][W]::PostMessage((Modal $p), 0x0466, [IntPtr]100, [IntPtr]::Zero)   # TDM_CLICK_BUTTON, nút "Cập nhật ngay"
Start-Sleep 1; Chup 'dang-cap-nhat'
$loi = $false
[void](Cho 240 { if ($p.HasExited) { return $true }
    $h = Modal $p; if ($h -ne [IntPtr]::Zero -and [W]::GetDlgItem($h, 6) -ne [IntPtr]::Zero) { Set-Variable loi $true -Scope Script; return $true } })   # hộp "Không cài được bản mới" có nút Yes
if (-not $p.HasExited) {
    Get-Content "$data\error.log", "$app\error.log" -ErrorAction SilentlyContinue
    Get-ChildItem $app -Recurse -Force | ForEach-Object { "$($_.Length)`t$($_.FullName)" }
    foreach ($f in Get-ChildItem $app -Recurse -File -Force) {   # tệp nào không đổi tên được khi app đang chạy
        $m = [W]::DoiTen($f.FullName, "$($f.FullName).thu")
        if ($m) { "BỊ GIỮ  lỗi $m  $($f.FullName)" } else { [void][W]::DoiTen("$($f.FullName).thu", $f.FullName) }
    }
}
Kiem 'bản cũ tự thoát' ($p.HasExited -and -not $loi)
Kiem 'bản mới tự mở lại' (Cho 60 { @(Get-Process TsuTramon -ErrorAction SilentlyContinue).Count -gt 0 })
Start-Sleep 12
$m = @(Get-Process TsuTramon)
Kiem 'chỉ một tiến trình, khác tiến trình cũ' ($m.Count -eq 1 -and $m[0].Id -ne $p.Id)
Kiem 'chạy từ đúng thư mục cài' ($m[0].Path -eq $exe)
Kiem "đúng bản $Latest" ((Get-Item $exe).VersionInfo.FileVersion -eq $Latest)
Chup 'sau-cap-nhat'
Kiem 'không còn modal cập nhật' ((Modal $m[0]) -eq [IntPtr]::Zero)
Expand-Archive $LatestZip "$env:RUNNER_TEMP\goc" -Force
$lech = @(Get-ChildItem "$env:RUNNER_TEMP\goc\TsuTramon" -Recurse -File | Where-Object {
    $d = Join-Path $app ([IO.Path]::GetRelativePath("$env:RUNNER_TEMP\goc\TsuTramon", $_.FullName))
    -not (Test-Path $d) -or (Get-FileHash $d).Hash -ne (Get-FileHash $_.FullName).Hash })
Kiem 'mọi tệp trùng gói phát hành' ($lech.Count -eq 0)
Kiem 'giao diện tự chép còn nguyên' (Test-Path "$app\skins\cua-toi\skin.xml")
Kiem 'phiên bản trong danh sách ứng dụng' ((Get-ItemProperty $goKey).DisplayVersion -eq $Latest)
Kiem 'thư mục tạm đã dọn' (-not (Test-Path "$app\.tsutramon-cap-nhat"))
Kiem 'thoát bản mới bình thường' (Thoat $m[0])
# Bản vừa lên đọc dữ liệu ở $noi
Kiem 'lịch sử còn nguyên' ([IO.File]::ReadAllText("$noi\history_traffic.dat").Contains('2026/01/02 111/222'))
Kiem 'cấu hình của bản vừa lên còn nguyên' ([IO.File]::ReadAllText("$noi\config.ini") -match '(?m)^debug_log\s*=\s*true\s*$')
Kiem 'cấu hình của bản thử còn nguyên' ([IO.File]::ReadAllText($ini) -match '(?m)^disk_free_percent\s*=\s*23\s*$')
Start-Sleep 5
Kiem 'không tự mở lại sau khi người dùng thoát' (@(Get-Process TsuTramon -ErrorAction SilentlyContinue).Count -eq 0)
