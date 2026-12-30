; Windows installer for Triad, Triad Time and Triad Split together (Inno Setup 6). One installer for all three since 0.26.0
; (Thomas, 2026-12-27: "just triad, one installer, and it installs triad time as well, and it installs triad split at the same time").
; The CI passes: /DProduct="Triad v31" /DAppVersion=0.31.0 /DBuildDir=<the build folder> /DOutBase=<installer file name>
; The plug-ins go to the standard VST3 folder, C:\Program Files\Common Files\VST3.

#define Vst3 "{commoncf64}\VST3"
#define Ours "{commonpf64}\Thomas Ross"

[Setup]
; Triad's own id since 0.22.0, so this replaces the earlier Triad in Windows' list of apps.
AppId={{416A03D1-AA27-4822-B7C8-864958C961FC}
AppName={#Product}
AppVersion={#AppVersion}
AppVerName={#Product} ({#AppVersion})
AppPublisher=Thomas Ross
DefaultDirName={commoncf64}\VST3
UsePreviousAppDir=no
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableReadyPage=no
UninstallDisplayName={#Product}, Triad Time and Triad Split (VST3)
UninstallFilesDir={commonpf64}\Thomas Ross\Triad
OutputDir=Installer
OutputBaseFilename={#OutBase}
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
SetupLogging=yes

[Messages]
WelcomeLabel2=This installs {#Product}, Triad Time and Triad Split as VST3 plug-ins in C:\Program Files\Common Files\VST3, where FL Studio, Ableton Live and other hosts find them.%n%nClose your DAW before continuing, then rescan plug-ins after installing.

[InstallDelete]
; Earlier Triad releases ("Triad v22.vst3" ...): the plug-in IDs are the same, so projects open with this one.
Type: filesandordirs; Name: "{#Vst3}\Triad v*.vst3"
Type: filesandordirs; Name: "{#Vst3}\Triad Time.vst3"
Type: filesandordirs; Name: "{#Vst3}\Triad Split.vst3"
; The uninstallers of 0.22.0's three separate installers: this one's takes their place.
Type: filesandordirs; Name: "{#Ours}\Triad v*"
Type: filesandordirs; Name: "{#Ours}\Triad Time"
Type: filesandordirs; Name: "{#Ours}\Triad Split"

[Registry]
; Triad Time's and Triad Split's own entries in Windows' list of apps (0.22.0): removing one would otherwise take away this one's plug-in.
Root: HKLM64; Subkey: "Software\Microsoft\Windows\CurrentVersion\Uninstall\{{A483B147-7513-4FDE-AA98-D44D4AB751C8}_is1"; Flags: deletekey dontcreatekey
Root: HKLM64; Subkey: "Software\Microsoft\Windows\CurrentVersion\Uninstall\{{59659C74-1238-44B1-9053-1D91B9F0262B}_is1"; Flags: deletekey dontcreatekey

[Files]
Source: "{#BuildDir}\Triad_artefacts\Release\VST3\{#Product}.vst3\*"; DestDir: "{#Vst3}\{#Product}.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#BuildDir}\TriadTime_artefacts\Release\VST3\Triad Time.vst3\*"; DestDir: "{#Vst3}\Triad Time.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#BuildDir}\TriadSplit_artefacts\Release\VST3\Triad Split.vst3\*"; DestDir: "{#Vst3}\Triad Split.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[UninstallDelete]
Type: filesandordirs; Name: "{#Vst3}\{#Product}.vst3"
Type: filesandordirs; Name: "{#Vst3}\Triad Time.vst3"
Type: filesandordirs; Name: "{#Vst3}\Triad Split.vst3"
