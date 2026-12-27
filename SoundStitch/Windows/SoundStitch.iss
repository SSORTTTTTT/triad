; Sound Stitch's Windows installer (Inno Setup 6). The build passes:
;   /DAppName=... /DAppVersion=... /DBundleDir=<built .vst3 folder> /DBundleName=<installed .vst3 name> /DOutBase=<installer file name>
; The plug-in goes to the standard VST3 folder, C:\Program Files\Common Files\VST3. Every V is its own plug-in, so earlier ones stay.

[Setup]
AppId=ThomasRoss.{#AppName}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} ({#AppVersion})
AppPublisher=Thomas Ross
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DirExistsWarning=no
DisableProgramGroupPage=yes
DisableReadyPage=no
DisableWelcomePage=no
UninstallDisplayName={#AppName} (VST3)
UninstallFilesDir={commonpf64}\Thomas Ross\{#AppName}
OutputDir=Installer
OutputBaseFilename={#OutBase}
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
PrivilegesRequired=admin
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
SetupLogging=yes

[Messages]
WelcomeLabel2=This installs [name/ver] as a VST3 instrument in C:\Program Files\Common Files\VST3, where FL Studio, Ableton Live and other DAWs find it.%n%nClose your DAW before continuing, then rescan plug-ins after installing.
FinishedLabelNoIcons=[name] is installed. Open your DAW and rescan plug-ins; it is an instrument.

[InstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\{#BundleName}"

[Files]
Source: "{#BundleDir}\*"; DestDir: "{commoncf64}\VST3\{#BundleName}"; Flags: ignoreversion recursesubdirs createallsubdirs

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\{#BundleName}"
