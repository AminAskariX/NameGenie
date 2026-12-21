#define MyAppName "RenameX"
#ifndef MyAppVersion
#define MyAppVersion "0.4.0"
#endif
[Setup]
; Keep the original AppId to upgrade existing installations in place.
AppId=NameGenie.AminAskariX
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher=AminAskariX
AppPublisherURL=https://AminAskariX.ir
AppSupportURL=https://github.com/AminAskariX/RenameX/issues
AppUpdatesURL=https://github.com/AminAskariX/RenameX/releases/latest
AppCopyright=Copyright M. Amin Askari
DefaultDirName={localappdata}\Programs\RenameX
DefaultGroupName=RenameX
UsePreviousGroup=no
CloseApplications=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\out
OutputBaseFilename=RenameX-Setup-x64
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
SetupIconFile=..\resources\renamex.ico
DisableWelcomePage=no
ShowLanguageDialog=yes
UninstallDisplayIcon={app}\RenameX.exe
VersionInfoCompany=AminAskariX
VersionInfoDescription=RenameX - Batch file renamer
VersionInfoProductName=RenameX
VersionInfoVersion={#MyAppVersion}

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"; LicenseFile: "legal\license-en.txt"; InfoBeforeFile: "legal\information-en.txt"; InfoAfterFile: "legal\after-en.txt"
Name: "farsi"; MessagesFile: "languages\Farsi.isl"; LicenseFile: "legal\license-fa.txt"; InfoBeforeFile: "legal\information-fa.txt"; InfoAfterFile: "legal\after-fa.txt"

[InstallDelete]
; Delete only known legacy application files and shortcuts during an in-place upgrade.
Type: files; Name: "{usersendto}\NameGenie.lnk"; Check: IsLegacyUpgrade
Type: files; Name: "{userdesktop}\NameGenie.lnk"; Check: IsLegacyUpgrade
Type: files; Name: "{userprograms}\NameGenie\NameGenie.lnk"; Check: IsLegacyUpgrade
Type: files; Name: "{app}\NameGenie.exe"; Check: IsLegacyUpgrade

[Files]
Source: "..\out\RenameX-windows-x64\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[INI]
Filename: "{app}\installer-language.ini"; Section: "General"; Key: "language"; String: "en"; Languages: english; Flags: uninsdeletesection
Filename: "{app}\installer-language.ini"; Section: "General"; Key: "language"; String: "fa"; Languages: farsi; Flags: uninsdeletesection

[Icons]
Name: "{usersendto}\RenameX"; Filename: "{app}\RenameX.exe"; WorkingDir: "{app}"; Comment: "{cm:SendToHint}"; Tasks: sendtoicon
Name: "{group}\RenameX"; Filename: "{app}\RenameX.exe"
Name: "{userdesktop}\RenameX"; Filename: "{app}\RenameX.exe"; Tasks: desktopicon
[Tasks]
Name: sendtoicon; Description: "{cm:AddSendTo}"
Name: desktopicon; Description: "{cm:CreateDesktopIcon}"; Flags: unchecked
[Run]
Filename: "{app}\RenameX.exe"; Description: "{cm:LaunchProgram,RenameX}"; Flags: nowait postinstall skipifsilent

[CustomMessages]
english.AddSendTo=Add RenameX to Explorer's Send to menu
farsi.AddSendTo=افزودن RenameX به منوی ارسال به در کلیک راست فایل‌ها
english.SendToHint=Rename selected files with preview
farsi.SendToHint=تغییر نام فایل‌های انتخاب‌شده با پیش‌نمایش

[Code]
var
  LegacyUpgrade: Boolean;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  LegacyUpgrade := FileExists(ExpandConstant('{app}\NameGenie.exe')) and
    FileExists(ExpandConstant('{app}\installer-language.ini'));
  Result := '';
end;

function IsLegacyUpgrade: Boolean;
begin
  Result := LegacyUpgrade;
end;
