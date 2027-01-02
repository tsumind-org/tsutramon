; Bộ cài Windows theo người dùng của TsuTramon (Inno Setup 6; INSTALL_LOCATIONS.md mục 3, ADR-0005).
; Chương trình: %LOCALAPPDATA%\Programs\TsuMIND\TsuTramon, không cần quyền quản trị. Cấu hình và lịch sử ở %APPDATA%\TsuMIND\TsuTramon do
; ứng dụng tự tạo: bộ cài và trình gỡ KHÔNG đụng tới.
; Dựng: ISCC /DAppVersion=26.12.0101 /DSourceDir=<thư mục TsuTramon của make_package.ps1> /DOutDir=<thư mục ra> packaging\windows\tsutramon.iss
#ifndef AppVersion
  #error Thiếu /DAppVersion
#endif
#ifndef SourceDir
  #error Thiếu /DSourceDir
#endif
#ifndef OutDir
  #error Thiếu /DOutDir
#endif

[Setup]
; AppId KHÔNG đổi: đổi là bản mới không nhận ra bản đã cài. UpdateInstall.h (UNINSTALL_KEY) dùng cùng mã này.
AppId={{A3D7C1E4-52B8-4F0E-9B6D-1C8E47F2A905}
AppName=TsuTramon
AppVersion={#AppVersion}
AppVerName=TsuTramon {#AppVersion}
AppPublisher=TsuMIND
AppPublisherURL=https://tsumind.com
AppSupportURL=https://tramon.tsumind.com/feedback/
AppUpdatesURL=https://tramon.tsumind.com/download/
AppCopyright=Copyright (c) 2026 TsuMIND
VersionInfoVersion={#AppVersion}
VersionInfoDescription=Bộ cài TsuTramon
PrivilegesRequired=lowest
DefaultDirName={userpf}\TsuMIND\TsuTramon
DefaultGroupName=TsuMIND
DisableProgramGroupPage=yes
; Bỏ trang "Sẵn sàng cài đặt" (LO-0143): còn giấy phép, biểu tượng, tiến độ, màn cuối.
DisableReadyPage=yes
; Bỏ màn chọn thư mục: bản cài lại giữ thư mục cũ, muốn đổi chỗ thì chạy bộ cài kèm /DIR="..." (PACKAGING.md mục 3.3).
DisableDirPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
; BOCAI-MAY: LicenseFile - giấy phép Anti 996 điều 1 đòi kèm nguyên văn giấy phép
LicenseFile=..\..\LICENSE
SetupIconFile=..\..\tsutramon\res\tsutramon.ico
; Ảnh trình thuật sĩ lấy từ bộ logo, sinh bởi tools/brand/sinh_anh_bo_cai.py (nhiều cỡ cho HiDPI, Setup tự chọn cỡ khớp nhất)
WizardImageFile=..\..\assets\brand\app\wizard-large-164x314.bmp,..\..\assets\brand\app\wizard-large-202x386.bmp,..\..\assets\brand\app\wizard-large-269x515.bmp,..\..\assets\brand\app\wizard-large-336x643.bmp,..\..\assets\brand\app\wizard-large-430x824.bmp
WizardSmallImageFile=..\..\assets\brand\app\wizard-small-58x58.bmp,..\..\assets\brand\app\wizard-small-77x77.bmp,..\..\assets\brand\app\wizard-small-97x97.bmp,..\..\assets\brand\app\wizard-small-124x124.bmp
UninstallDisplayIcon={app}\TsuTramon.exe
UninstallDisplayName=TsuTramon
OutputDir={#OutDir}
OutputBaseFilename=tsutramon_{#AppVersion}_windows-x64-setup
; Không nén solid: tsucontact đo VirusTotal 22/11/2026, solid làm tăng báo nhầm
Compression=lzma2/max
SolidCompression=no
WizardStyle=modern
CloseApplications=yes
RestartApplications=no

[Languages]
; Default.isl trước để chuỗi mới của Inno chưa có trong bản dịch vẫn đủ
Name: "vi"; MessagesFile: "compiler:Default.isl,Vietnamese.isl"

[Messages]
; Giấy phép Anti 996 giữ nguyên văn tiếng Anh và vẫn hiện đầy đủ (giấy phép đòi hiển thị); câu giải thích tiếng Việt ở phía trên.
LicenseLabel3=TsuTramon dùng giấy phép Anti 996 (văn bản gốc tiếng Anh, hiển thị nguyên văn bên dưới): được dùng, sao chép, sửa đổi và phân phối với điều kiện tuân thủ pháp luật lao động. Vui lòng đọc và chọn đồng ý để tiếp tục cài đặt.

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[INI]
; Bản cài không phải bản di động: cấu hình vào %APPDATA%, không nằm trong thư mục chương trình
Filename: "{app}\global_cfg.ini"; Section: "config"; Key: "portable_mode"; String: "false"; Flags: createkeyifdoesntexist

[Icons]
Name: "{autoprograms}\TsuMIND\TsuTramon"; Filename: "{app}\TsuTramon.exe"; WorkingDir: "{app}"
Name: "{autodesktop}\TsuTramon"; Filename: "{app}\TsuTramon.exe"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\TsuTramon.exe"; Description: "{cm:LaunchProgram,TsuTramon}"; WorkingDir: "{app}"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
Type: files; Name: "{app}\global_cfg.ini"
Type: filesandordirs; Name: "{app}\.tsutramon-cap-nhat"

[Code]
const
  WindowClass = 'TsuTramon_r7XZaS4p';          // APP_CLASS_NAME trong stdafx.h
  RunningMutex = 'TsuTramon-1419J3XLKL1w8OZc'; // LegacyNames::kCurrent.mutex_release
  RunKey = 'Software\Microsoft\Windows\CurrentVersion\Run';
  WM_COMMAND = $0111;
  ID_APP_EXIT = $E141;

// Thoát ứng dụng theo đúng đường "Thoát" ở khay để cấu hình và lịch sử được lưu
function CloseRunningApp(): Boolean;
var
  Wnd: HWND;
  I: Integer;
begin
  if CheckForMutexes(RunningMutex) then
  begin
    Wnd := FindWindowByClassName(WindowClass);
    if Wnd <> 0 then
      PostMessage(Wnd, WM_COMMAND, ID_APP_EXIT, 0);
    for I := 1 to 100 do
    begin
      if not CheckForMutexes(RunningMutex) then
        break;
      Sleep(200);
    end;
  end;
  Result := not CheckForMutexes(RunningMutex);
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  Result := '';
  if not CloseRunningApp() then
    Result := FmtMessage(SetupMessage(msgSetupAppRunningError), ['TsuTramon']);
end;

function InitializeUninstall(): Boolean;
begin
  Result := CloseRunningApp();
  if not Result then
    SuppressibleMsgBox(FmtMessage(SetupMessage(msgUninstallAppRunningError), ['TsuTramon']), mbError, MB_OK, IDOK);
end;

function PointsToThisCopy(const Command: String): Boolean;
begin
  Result := Pos(Lowercase(ExpandConstant('{app}\TsuTramon.exe')), Lowercase(Command)) > 0;
end;

// Gỡ mục tự khởi động, chỉ khi nó trỏ tới đúng bản đang gỡ
procedure RemoveAutoStart();
var
  Command: String;
  Service, Folder, Tasks, Task: Variant;
  I: Integer;
begin
  if RegQueryStringValue(HKEY_CURRENT_USER, RunKey, 'TsuTramon', Command) and PointsToThisCopy(Command) then
    RegDeleteValue(HKEY_CURRENT_USER, RunKey, 'TsuTramon');
  try
    Service := CreateOleObject('Schedule.Service');
    Service.Connect();
    Folder := Service.GetFolder('\TsuTramon');
    Tasks := Folder.GetTasks(0);
    for I := Tasks.Count downto 1 do
    begin
      Task := Tasks.Item(I);
      if PointsToThisCopy(Task.Definition.Actions.Item(1).Path) then
        Folder.DeleteTask(Task.Name, 0);
    end;
  except
    // Không có thư mục tác vụ: chưa từng bật tự khởi động bằng Task Scheduler
    Log('Task Scheduler: ' + GetExceptionMessage);
  end;
end;

// Có thư mục cha nào trong {app} là liên kết (junction, symlink) không: xoá xuyên qua đó là xoá tệp ở chỗ khác
function InsideLink(const Name: String): Boolean;
var
  Dir: String;
  Rec: TFindRec;
begin
  Result := False;
  Dir := ExtractFileDir(Name);
  while (Dir <> '') and not Result do
  begin
    if FindFirst(ExpandConstant('{app}\') + Dir, Rec) then
    begin
      Result := (Rec.Attributes and $400) <> 0;   // FILE_ATTRIBUTE_REPARSE_POINT
      FindClose(Rec);
    end;
    Dir := ExtractFileDir(Dir);
  end;
end;

// Trình gỡ của Inno chỉ biết tệp do bộ cài chép. Tệp do cập nhật tại chỗ thêm nằm trong danh-sach-tep.txt của gói: xoá đúng tệp có
// tên, rồi thư mục đã rỗng. Giao diện và plugin người dùng tự chép vào không có tên nên còn nguyên.
procedure RemovePackageFiles();
var
  Files: TArrayOfString;
  Name, Dir: String;
  I: Integer;
begin
  if not LoadStringsFromFile(ExpandConstant('{app}\danh-sach-tep.txt'), Files) then
    exit;
  for I := 0 to GetArrayLength(Files) - 1 do
  begin
    Name := Trim(Files[I]);
    if (Name = '') or (Name[1] = '\') or (Pos('..', Name) > 0) or (Pos(':', Name) > 0) or (Pos('/', Name) > 0) or InsideLink(Name) then
      continue;
    DeleteFile(ExpandConstant('{app}\') + Name);
    Dir := ExtractFileDir(Name);
    while (Dir <> '') and RemoveDir(ExpandConstant('{app}\') + Dir) do
      Dir := ExtractFileDir(Dir);
  end;
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
  if CurUninstallStep = usUninstall then
  begin
    RemoveAutoStart();
    RemovePackageFiles();
  end;
end;

// Đã tắt màn xác nhận thì Inno vẫn ghi "Tiếp theo" trên màn cuối trước khi cài: đổi thành "Cài đặt" cho đúng việc nút làm.
procedure CurPageChanged(CurPageID: Integer);
begin
  if CurPageID = wpSelectTasks then
    WizardForm.NextButton.Caption := SetupMessage(msgButtonInstall);
end;
