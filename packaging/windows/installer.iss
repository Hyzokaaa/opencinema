; SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
; SPDX-License-Identifier: GPL-3.0-or-later
;
; Windows setup (Inno Setup 6). Per-user install, no administrator rights,
; so the app can update itself: it downloads the next setup and runs it with
;   /VERYSILENT /SUPPRESSMSGBOXES /NORESTART /CLOSEAPPLICATIONS /RELAUNCH=1
; Built by CI: ISCC /DAppVersion=<version> /DDistDir=<folder> installer.iss

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef DistDir
  #define DistDir "..\..\dist\OpenLumiere"
#endif

[Setup]
AppId={{6B0E2D51-7F4A-4C1E-9E58-0F3C9A2B7D41}
AppName=OpenLumière
AppVersion={#AppVersion}
AppVerName=OpenLumière {#AppVersion}
AppPublisher=OpenLumière
AppPublisherURL=https://hyzokaaa.github.io/openlumiere
AppSupportURL=https://github.com/Hyzokaaa/openlumiere/issues
DefaultDirName={localappdata}\Programs\OpenLumiere
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableReadyPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\..\dist
OutputBaseFilename=OpenLumiere-windows-x64-setup
SetupIconFile=..\icons\openlumiere.ico
UninstallDisplayIcon={app}\openlumiere.exe
UninstallDisplayName=OpenLumière
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
CloseApplications=yes
RestartApplications=no
LicenseFile=..\..\LICENSE

[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "es"; MessagesFile: "compiler:Languages\Spanish.isl"

[CustomMessages]
en.OpenWithVideos=Offer OpenLumière in "Open with" for videos
es.OpenWithVideos=Ofrecer OpenLumière en «Abrir con» para los vídeos
en.LaunchNow=Open OpenLumière
es.LaunchNow=Abrir OpenLumière

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked
Name: "openwith"; Description: "{cm:OpenWithVideos}"

[InstallDelete]
; A clean copy each time: nothing left over from the previous version.
Type: filesandordirs; Name: "{app}\*"

[Files]
Source: "{#DistDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
; Tells the app it was installed by this setup, so it may update itself.
Source: "installed-by-setup"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\OpenLumière"; Filename: "{app}\openlumiere.exe"
Name: "{autodesktop}\OpenLumière"; Filename: "{app}\openlumiere.exe"; Tasks: desktopicon

[Registry]
; "Open with" (per user): never takes over the default player.
Root: HKCU; Subkey: "Software\Classes\OpenLumiere.Video"; ValueType: string; ValueData: "Video"; Flags: uninsdeletekey; Tasks: openwith
Root: HKCU; Subkey: "Software\Classes\OpenLumiere.Video\DefaultIcon"; ValueType: string; ValueData: "{app}\openlumiere.exe,0"; Tasks: openwith
Root: HKCU; Subkey: "Software\Classes\OpenLumiere.Video\shell\open\command"; ValueType: string; ValueData: """{app}\openlumiere.exe"" ""%1"""; Tasks: openwith
Root: HKCU; Subkey: "Software\Classes\Applications\openlumiere.exe"; ValueType: string; ValueName: "FriendlyAppName"; ValueData: "OpenLumière"; Flags: uninsdeletekey; Tasks: openwith
Root: HKCU; Subkey: "Software\Classes\Applications\openlumiere.exe\shell\open\command"; ValueType: string; ValueData: """{app}\openlumiere.exe"" ""%1"""; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\.mkv\\OpenWithProgids"; ValueType: string; ValueName: "OpenLumiere.Video"; ValueData: ""; Flags: uninsdeletevalue; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\Applications\\openlumiere.exe\\SupportedTypes"; ValueType: string; ValueName: ".mkv"; ValueData: ""; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\.mp4\\OpenWithProgids"; ValueType: string; ValueName: "OpenLumiere.Video"; ValueData: ""; Flags: uninsdeletevalue; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\Applications\\openlumiere.exe\\SupportedTypes"; ValueType: string; ValueName: ".mp4"; ValueData: ""; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\.m4v\\OpenWithProgids"; ValueType: string; ValueName: "OpenLumiere.Video"; ValueData: ""; Flags: uninsdeletevalue; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\Applications\\openlumiere.exe\\SupportedTypes"; ValueType: string; ValueName: ".m4v"; ValueData: ""; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\.webm\\OpenWithProgids"; ValueType: string; ValueName: "OpenLumiere.Video"; ValueData: ""; Flags: uninsdeletevalue; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\Applications\\openlumiere.exe\\SupportedTypes"; ValueType: string; ValueName: ".webm"; ValueData: ""; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\.avi\\OpenWithProgids"; ValueType: string; ValueName: "OpenLumiere.Video"; ValueData: ""; Flags: uninsdeletevalue; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\Applications\\openlumiere.exe\\SupportedTypes"; ValueType: string; ValueName: ".avi"; ValueData: ""; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\.mov\\OpenWithProgids"; ValueType: string; ValueName: "OpenLumiere.Video"; ValueData: ""; Flags: uninsdeletevalue; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\Applications\\openlumiere.exe\\SupportedTypes"; ValueType: string; ValueName: ".mov"; ValueData: ""; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\.wmv\\OpenWithProgids"; ValueType: string; ValueName: "OpenLumiere.Video"; ValueData: ""; Flags: uninsdeletevalue; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\Applications\\openlumiere.exe\\SupportedTypes"; ValueType: string; ValueName: ".wmv"; ValueData: ""; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\.ts\\OpenWithProgids"; ValueType: string; ValueName: "OpenLumiere.Video"; ValueData: ""; Flags: uninsdeletevalue; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\Applications\\openlumiere.exe\\SupportedTypes"; ValueType: string; ValueName: ".ts"; ValueData: ""; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\.m2ts\\OpenWithProgids"; ValueType: string; ValueName: "OpenLumiere.Video"; ValueData: ""; Flags: uninsdeletevalue; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\Applications\\openlumiere.exe\\SupportedTypes"; ValueType: string; ValueName: ".m2ts"; ValueData: ""; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\.mpg\\OpenWithProgids"; ValueType: string; ValueName: "OpenLumiere.Video"; ValueData: ""; Flags: uninsdeletevalue; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\Applications\\openlumiere.exe\\SupportedTypes"; ValueType: string; ValueName: ".mpg"; ValueData: ""; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\.mpeg\\OpenWithProgids"; ValueType: string; ValueName: "OpenLumiere.Video"; ValueData: ""; Flags: uninsdeletevalue; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\Applications\\openlumiere.exe\\SupportedTypes"; ValueType: string; ValueName: ".mpeg"; ValueData: ""; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\.flv\\OpenWithProgids"; ValueType: string; ValueName: "OpenLumiere.Video"; ValueData: ""; Flags: uninsdeletevalue; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\Applications\\openlumiere.exe\\SupportedTypes"; ValueType: string; ValueName: ".flv"; ValueData: ""; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\.ogv\\OpenWithProgids"; ValueType: string; ValueName: "OpenLumiere.Video"; ValueData: ""; Flags: uninsdeletevalue; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\Applications\\openlumiere.exe\\SupportedTypes"; ValueType: string; ValueName: ".ogv"; ValueData: ""; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\.3gp\\OpenWithProgids"; ValueType: string; ValueName: "OpenLumiere.Video"; ValueData: ""; Flags: uninsdeletevalue; Tasks: openwith
Root: HKCU; Subkey: "Software\\Classes\\Applications\\openlumiere.exe\\SupportedTypes"; ValueType: string; ValueName: ".3gp"; ValueData: ""; Tasks: openwith

[Run]
Filename: "{app}\openlumiere.exe"; Description: "{cm:LaunchNow}"; Flags: nowait postinstall skipifsilent
; After a silent update from inside the app: open it again.
Filename: "{app}\openlumiere.exe"; Flags: nowait; Check: Relaunch

[Code]
function Relaunch: Boolean;
begin
  Result := WizardSilent and (ExpandConstant('{param:RELAUNCH|0}') = '1');
end;
