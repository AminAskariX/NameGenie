#define MyAppName "NameGenie"
#ifndef MyAppVersion
#define MyAppVersion "0.1.0"
#endif
[Setup]
AppId=NameGenie.AminAskariX
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher=AminAskariX
AppPublisherURL=https://AminAskariX.ir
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
UninstallDisplayIcon={app}\NameGenie.exe
[Files]
Source: "..\out\NameGenie-windows-x64\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
[Icons]
Name: "{group}\NameGenie"; Filename: "{app}\NameGenie.exe"
Name: "{userdesktop}\NameGenie"; Filename: "{app}\NameGenie.exe"; Tasks: desktopicon
[Tasks]
Name: desktopicon; Description: "Create a desktop shortcut"; Flags: unchecked
[Run]
Filename: "{app}\NameGenie.exe"; Description: "Launch NameGenie"; Flags: nowait postinstall skipifsilent
