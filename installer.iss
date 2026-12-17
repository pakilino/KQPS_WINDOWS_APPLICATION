#define AppName "KQPS"
#define AppVersion "0.8.2"
#define AppPublisher "EDITEK SOLUTIONS"
#define BuildArch GetEnv("KQPS_ARCH")

[Setup]
AppId={{A8C3A93E-5E1C-4D85-9E9B-4A7A2B0D8C31}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#AppPublisher}
DefaultDirName={autopf}\KQPS
DefaultGroupName=KQPS
OutputDir=Output
OutputBaseFilename=KQPS-Windows-{#BuildArch}-Setup
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
SetupIconFile=src\\KQPS.ico
PrivilegesRequired=admin
UninstallDisplayName=KQPS
UninstallDisplayIcon={app}\KQPS.exe

#if BuildArch == "x64"
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
#else
ArchitecturesAllowed=x86 x64
#endif

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional shortcuts:"; Flags: unchecked

[Files]
Source: "package\KQPS.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "package\FixedRuntime\*"; DestDir: "{app}\FixedRuntime"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\KQPS"; Filename: "{app}\KQPS.exe"
Name: "{autodesktop}\KQPS"; Filename: "{app}\KQPS.exe"; Tasks: desktopicon

[Run]
Filename: "{sys}\icacls.exe"; Parameters: """{app}\FixedRuntime"" /grant *S-1-15-2-2:(OI)(CI)(RX) /T /C"; Flags: runhidden waituntilterminated; StatusMsg: "Configuring offline browser permissions..."
Filename: "{sys}\icacls.exe"; Parameters: """{app}\FixedRuntime"" /grant *S-1-15-2-1:(OI)(CI)(RX) /T /C"; Flags: runhidden waituntilterminated; StatusMsg: "Finishing offline browser setup..."
Filename: "{app}\KQPS.exe"; Description: "Launch KQPS"; Flags: postinstall nowait skipifsilent

[UninstallDelete]
Type: filesandordirs; Name: "{app}\FixedRuntime"
