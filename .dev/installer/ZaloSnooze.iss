#ifndef AppVersion
  #error AppVersion must be supplied by package.ps1
#endif
#define Root SourcePath + "\..\.."
#ifndef InstallerAppId
  #define InstallerAppId "{{D6126722-6785-4DA8-BF04-45427867FF21}"
#endif
; Same identity as InstallerAppId, without the escaping Inno needs in [Setup].
#ifndef InstallerAppKey
  #define InstallerAppKey "{D6126722-6785-4DA8-BF04-45427867FF21}"
#endif
#ifndef InstallerAppName
  #define InstallerAppName "ZaloSnooze"
#endif
#ifndef OutputDirectory
  #define OutputDirectory Root + "\.dev\release"
#endif
[Setup]
AppId={#InstallerAppId}
AppName={#InstallerAppName}
AppVersion={#AppVersion}
AppPublisher=ZaloSnooze contributors
DefaultDirName={autopf}\ZaloSnooze
DefaultGroupName={#InstallerAppName}
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog commandline
MinVersion=10.0
OutputDir={#OutputDirectory}
OutputBaseFilename=ZaloSnooze-{#AppVersion}-Setup
SetupIconFile={#Root}\docs\assets\logo.ico
UninstallDisplayIcon={app}\ZaloSnooze.exe
UninstallDisplayName=ZaloSnooze
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
WizardImageFile=
WizardSmallImageFile={#Root}\docs\assets\logo-transparent.png
CloseApplications=yes
RestartApplications=no
SetupMutex=ZaloSnooze.Setup
VersionInfoVersion={#AppVersion}.0
LicenseFile={#Root}\LICENSE

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Shortcuts:"; Flags: unchecked
Name: "startup"; Description: "Start ZaloSnooze when I sign in"; GroupDescription: "Current user only:"; Flags: unchecked
Name: "taskbar"; Description: "Start Zalo minimized on the taskbar instead of in the tray"; GroupDescription: "How Zalo starts:"; Flags: unchecked
Name: "updates"; Description: "Check for updates automatically"; GroupDescription: "Updates:"

[Files]
Source: "{#Root}\.dev\build\ZaloSnooze.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#Root}\.dev\config\installed.ini"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#Root}\LICENSE"; DestDir: "{app}"; DestName: "LICENSE.txt"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\{#InstallerAppName}\{#InstallerAppName}"; Filename: "{app}\ZaloSnooze.exe"; Parameters: "--settings"; WorkingDir: "{app}"
Name: "{autodesktop}\{#InstallerAppName}"; Filename: "{app}\ZaloSnooze.exe"; Parameters: "--settings"; WorkingDir: "{app}"; Tasks: desktopicon

[InstallDelete]
Type: files; Name: "{autoprograms}\{#InstallerAppName}\Uninstall {#InstallerAppName}.lnk"

[Run]
Filename: "{app}\ZaloSnooze.exe"; Parameters: "--install-options --taskbar={code:TaskValue|taskbar} --updates={code:TaskValue|updates}"; Flags: runasoriginaluser waituntilterminated; Check: FreshInstall
Filename: "{app}\ZaloSnooze.exe"; Parameters: "--enable-startup{code:SilentFlag}"; Description: "Configure startup for my account"; Flags: runasoriginaluser waituntilterminated; Tasks: startup
Filename: "{app}\ZaloSnooze.exe"; Parameters: "--settings"; Description: "Open ZaloSnooze"; Flags: postinstall nowait skipifsilent runasoriginaluser

[Code]
var
  UpdatingExisting: Boolean;

function DetectPreviousInstall: Boolean;
var
  Key: String;
begin
  Key := 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{#InstallerAppKey}_is1';
  Result := RegKeyExists(HKCU, Key) or RegKeyExists(HKLM, Key);
end;

function InitializeSetup(): Boolean;
begin
  UpdatingExisting := DetectPreviousInstall;
  Result := True;
end;

function ShouldSkipPage(PageID: Integer): Boolean;
begin
  { An in-place update keeps the choices that are already in place. }
  Result := UpdatingExisting and (PageID = wpSelectTasks);
end;

function FreshInstall: Boolean;
begin
  { Options are per user, so an all-user install leaves them to each account. }
  Result := (not UpdatingExisting) and (not IsAdminInstallMode);
end;

function TaskValue(Param: String): String;
begin
  if WizardIsTaskSelected(Param) then Result := '1' else Result := '0';
end;

function SilentFlag(Param: String): String;
begin
  if WizardSilent then Result := ' --no-prompt' else Result := '';
end;

function InitializeUninstall(): Boolean;
begin
  Result := True;
  if IsAdminInstallMode then
    MsgBox('Before an all-user uninstall, each user must open ZaloSnooze without administrator rights and disable startup, so the Zalo entries it changed are put back. Settings in AppData are kept.', mbInformation, MB_OK);
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  ResultCode: Integer;
begin
  if (CurUninstallStep = usUninstall) and not IsAdminInstallMode then
  begin
    if not Exec(ExpandConstant('{app}\ZaloSnooze.exe'), '--uninstall-user', ExpandConstant('{app}'), SW_HIDE, ewWaitUntilTerminated, ResultCode) then
      MsgBox('Startup cleanup could not run. Settings remain in AppData and Zalo startup is unchanged.', mbError, MB_OK)
    else if ResultCode <> 0 then
      MsgBox('Startup cleanup did not finish. Run ZaloSnooze again to retry; settings remain in AppData.', mbError, MB_OK);
  end;
end;
