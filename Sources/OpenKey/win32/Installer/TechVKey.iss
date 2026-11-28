; Bản cài đặt TechVKey cho Windows (Inno Setup 6).
; Được build tự động trong .github/workflows/release.yml (và msbuild.yml để kiểm tra), sau bước msbuild x64.
; Build tay:  "C:\Program Files (x86)\Inno Setup 6\ISCC.exe" /DAppVersion=2.0.11 TechVKey.iss
;
; Cài cho riêng người dùng hiện tại (không cần quyền admin) vào %LOCALAPPDATA%\Programs\TechVKey:
; thư mục này ghi được nên nút cập nhật trong app (TechVKeyUpdate.exe) thay file được mà không cần nâng quyền.

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef BinDir
  #define BinDir "..\OpenKey\x64\Release"
#endif
#define AppName "TechVKey"
#define AppExe "TechVKey64.exe"
#define RepoUrl "https://github.com/dangvien-dev/TechVKey"

[Setup]
; AppId cố định: KHÔNG đổi, Windows dựa vào nó để nhận ra bản đã cài khi cài đè / gỡ cài đặt
AppId={{C8D41EDB-856D-4B7C-8751-2417EBE5629C}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher=dangvien-dev
AppPublisherURL={#RepoUrl}
AppSupportURL={#RepoUrl}/issues
AppUpdatesURL={#RepoUrl}/releases
VersionInfoVersion={#AppVersion}
VersionInfoDescription={#AppName} Setup
DefaultDirName={autopf}\{#AppName}
DefaultGroupName={#AppName}
DisableProgramGroupPage=yes
DisableDirPage=auto
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
LicenseFile=..\..\..\..\LICENSE
SetupIconFile=..\OpenKey\OpenKey\icon.ico
UninstallDisplayIcon={app}\{#AppExe}
UninstallDisplayName={#AppName}
OutputDir=Output
OutputBaseFilename={#AppName}{#AppVersion}-Setup
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
CloseApplications=yes
RestartApplications=no

[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"

[CustomMessages]
en.DesktopIcon=Tạo biểu tượng ngoài Desktop
en.ExtraIcons=Biểu tượng:
en.LaunchApp=Chạy TechVKey ngay

[Tasks]
Name: "desktopicon"; Description: "{cm:DesktopIcon}"; GroupDescription: "{cm:ExtraIcons}"

[Files]
Source: "{#BinDir}\TechVKey64.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#BinDir}\TechVKeyUpdate.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\..\..\..\LICENSE"; DestDir: "{app}"; DestName: "LICENSE.txt"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\{#AppName}"; Filename: "{app}\{#AppExe}"; WorkingDir: "{app}"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppExe}"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#AppExe}"; Description: "{cm:LaunchApp}"; WorkingDir: "{app}"; Flags: nowait postinstall skipifsilent

[UninstallRun]
; mục khởi động cùng Windows do chính app tạo (khoá Run hoặc Task Scheduler khi bật "Chạy với quyền admin")
Filename: "{sys}\schtasks.exe"; Parameters: "/delete /tn TechVKey /f"; Flags: runhidden; RunOnceId: "DelTask"

[Registry]
; ValueType none: không tạo gì lúc cài, chỉ xoá giá trị khởi động cùng Windows khi gỡ cài đặt
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: none; ValueName: "TechVKey"; Flags: dontcreatekey uninsdeletevalue

[UninstallDelete]
Type: files; Name: "{app}\TechVKeyUpdate.exe.old"
Type: filesandordirs; Name: "{app}\_TechVKeyUpdate"
Type: files; Name: "{app}\_TechVKeyUpdate.zip"
Type: files; Name: "{app}\_TechVKey.tempf"
Type: files; Name: "{userdesktop}\TechVKey.lnk"

[Code]
// TechVKey chạy ngầm ở khay hệ thống (không có cửa sổ chính) nên Restart Manager không đóng được:
// tắt hẳn trước khi chép file mới / gỡ cài đặt, nếu không Windows không cho thay file .exe đang chạy.
procedure StopTechVKey();
var
  ResultCode: Integer;
begin
  Exec(ExpandConstant('{sys}\taskkill.exe'), '/f /im {#AppExe}', '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
  Exec(ExpandConstant('{sys}\taskkill.exe'), '/f /im TechVKeyUpdate.exe', '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
  Sleep(500);
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  StopTechVKey();
  Result := '';
end;

function InitializeUninstall(): Boolean;
begin
  StopTechVKey();
  Result := True;
end;
