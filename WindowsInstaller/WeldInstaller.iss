; The Inno Setup script for Weld.  Run this with MakeRelease.sh (it fills in
; the InstallFiles directory and sets RELEASE_VER).

#define MyAppName "Weld"
#define MyAppVersion GetEnv('RELEASE_VER')
#define MyAppPublisher "Paul Hutchinson"
#define MyAppURL "https://www.weldmerge.org/"
#define MyAppExeName "weld.exe"

[Setup]
; NOTE: The value of AppId uniquely identifies this application. Do not use the same AppId value in installers for other applications.
; Never change this or new versions will not upgrade old ones.
AppId={{36E2BDF9-CA87-4DCA-8738-C817734ECA2D}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}
AppUpdatesURL={#MyAppURL}
DefaultDirName={autopf}\{#MyAppName}
; "ArchitecturesAllowed=x64compatible" specifies that Setup cannot run
; on anything but x64 and Windows 11 on Arm.
ArchitecturesAllowed=x64compatible
; "ArchitecturesInstallIn64BitMode=x64compatible" requests that the
; install be done in "64-bit mode" on x64 or Windows 11 on Arm,
; meaning it should use the native 64-bit Program Files directory and
; the 64-bit view of the registry.
ArchitecturesInstallIn64BitMode=x64compatible
DisableProgramGroupPage=yes
; Uncomment the following line to run in non administrative install mode (install for current user only.)
;PrivilegesRequired=lowest
OutputDir=Installer
OutputBaseFilename=WeldSetup_{#MyAppVersion}
SetupIconFile=..\src\UI\QT\Icons\weld\weld.ico
UninstallDisplayIcon={app}\{#MyAppExeName}
Compression=lzma
SolidCompression=yes
WizardStyle=modern

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

; Version 0.1.0.0 was the Qt version.  These are the files that it needed and
; this version doesn't, so remove them when upgrading.
[InstallDelete]
Type: files; Name: "{app}\Qt6Core.dll"
Type: files; Name: "{app}\Qt6Gui.dll"
Type: files; Name: "{app}\Qt6Widgets.dll"
Type: files; Name: "{app}\libstdc++-6.dll"
Type: files; Name: "{app}\libgcc_s_seh-1.dll"
Type: files; Name: "{app}\libwinpthread-1.dll"
Type: files; Name: "{app}\platforms\qwindows.dll"
Type: files; Name: "{app}\styles\qwindowsvistastyle.dll"
Type: files; Name: "{app}\styles\qmodernwindowsstyle.dll"
Type: dirifempty; Name: "{app}\platforms"
Type: dirifempty; Name: "{app}\styles"

[Files]
Source: "InstallFiles\*"; DestDir: "{app}"; Flags: ignoreversion
; NOTE: Don't use "Flags: ignoreversion" on any shared system files

[Icons]
Name: "{autoprograms}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#StringChange(MyAppName, '&', '&&')}}"; Flags: nowait postinstall skipifsilent
