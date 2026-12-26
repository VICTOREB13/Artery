; Artery Windows x64 Installer (Inno Setup 6)
; Per-user install under %LOCALAPPDATA%\Programs\Artery (zero UAC admin prompt).

#ifndef MyAppVersion
  #define MyAppVersion "0.7.0"
#endif
#ifndef MyAppTag
  #define MyAppTag "v0.7.0"
#endif

[Setup]
AppId={{8D6B2A1E-3F4C-4B89-9E71-2A7C5E9F1042}
AppName=Artery
AppVersion={#MyAppVersion}
AppVerName=Artery {#MyAppTag}
AppPublisher=Victor Engineer
AppPublisherURL=https://github.com/VICTOREB13/Artery
AppSupportURL=https://github.com/VICTOREB13/Artery/issues
AppUpdatesURL=https://github.com/VICTOREB13/Artery/releases
DefaultDirName={localappdata}\Programs\Artery
DefaultGroupName=Artery
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputBaseFilename=Artery-Setup-{#MyAppTag}-win-x64
SetupIconFile=..\..\assets\brand\artery.ico
UninstallDisplayIcon={app}\artery.exe
LicenseFile=..\..\LICENSE
Compression=lzma2/fast
SolidCompression=yes
WizardStyle=modern
CloseApplications=yes
RestartApplications=no

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[Files]
Source: "..\..\dist\artery.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\..\dist\WebView2Loader.dll"; DestDir: "{app}"; Flags: ignoreversion skipifsourcedoesntexist
Source: "..\..\dist\cef\*"; DestDir: "{app}\cef"; Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist
Source: "..\..\dist\assets\*"; DestDir: "{app}\assets"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\..\dist\scripts\apply-update.ps1"; DestDir: "{app}\scripts"; Flags: ignoreversion skipifsourcedoesntexist

[Icons]
Name: "{autoprograms}\Artery"; Filename: "{app}\artery.exe"; IconFilename: "{app}\assets\brand\artery.ico"
Name: "{autodesktop}\Artery"; Filename: "{app}\artery.exe"; IconFilename: "{app}\assets\brand\artery.ico"; Tasks: desktopicon

[Run]
Filename: "{app}\artery.exe"; Parameters: "--engine auto"; Description: "{cm:LaunchProgram,Artery}"; Flags: nowait postinstall skipifsilent
