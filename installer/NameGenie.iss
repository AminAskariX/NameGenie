#define MyAppName "NameGenie"
#ifndef MyAppVersion
#define MyAppVersion "0.3.0"
#endif
[Setup]
AppId=NameGenie.AminAskariX
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher=AminAskariX
AppPublisherURL=https://AminAskariX.ir
AppSupportURL=https://github.com/AminAskariX/NameGenie/issues
AppUpdatesURL=https://github.com/AminAskariX/NameGenie/releases/latest
AppCopyright=Copyright M. Amin Askari
DefaultDirName={localappdata}\Programs\NameGenie
DefaultGroupName=NameGenie
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\out
OutputBaseFilename=NameGenie-Setup-x64
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
DisableWelcomePage=no
ShowLanguageDialog=yes
UninstallDisplayIcon={app}\NameGenie.exe
VersionInfoCompany=AminAskariX
VersionInfoDescription=NameGenie - Batch file renamer
VersionInfoProductName=NameGenie
VersionInfoVersion={#MyAppVersion}

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"; LicenseFile: "legal\license-en.txt"; InfoBeforeFile: "legal\information-en.txt"; InfoAfterFile: "legal\after-en.txt"
Name: "farsi"; MessagesFile: "languages\Farsi.isl"; LicenseFile: "legal\license-fa.txt"; InfoBeforeFile: "legal\information-fa.txt"; InfoAfterFile: "legal\after-fa.txt"

[Files]
Source: "..\out\NameGenie-windows-x64\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[INI]
Filename: "{app}\installer-language.ini"; Section: "General"; Key: "language"; String: "en"; Languages: english; Flags: uninsdeletesection
Filename: "{app}\installer-language.ini"; Section: "General"; Key: "language"; String: "fa"; Languages: farsi; Flags: uninsdeletesection

[Icons]
Name: "{group}\NameGenie"; Filename: "{app}\NameGenie.exe"
Name: "{userdesktop}\NameGenie"; Filename: "{app}\NameGenie.exe"; Tasks: desktopicon
[Tasks]
Name: desktopicon; Description: "{cm:CreateDesktopIcon}"; Flags: unchecked
[Run]
Filename: "{app}\NameGenie.exe"; Description: "{cm:LaunchProgram,NameGenie}"; Flags: nowait postinstall skipifsilent
