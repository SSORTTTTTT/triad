; Triad v26's presets as an update installer for Windows: into the Music folder of whoever installs it (Triad\Presets). No administrator.
[Setup]
AppId=ThomasRoss.TriadPresets
AppName=Triad v26 Presets
AppVersion=26.1
AppPublisher=Thomas Ross
DefaultDirName={code:PresetFolder}
DisableWelcomePage=no
DisableDirPage=yes
DisableProgramGroupPage=yes
DirExistsWarning=no
PrivilegesRequired=lowest
Uninstallable=no
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
OutputDir=Installer
OutputBaseFilename=Triad-v26-Presets-Windows-Setup
[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"
[Messages]
WelcomeLabel1=Presets for Triad v26
WelcomeLabel2=This update adds 42 presets in 7 categories to the Triad v26 you already have.%n%nThey go into your Music folder, under Triad and Presets. Presets you saved yourself stay as they are, under Mine.
FinishedLabelNoIcons=Open Triad v26 and click the preset name at the top. The categories are on the left, the presets and their effects on the right.
FinishedLabel=Open Triad v26 and click the preset name at the top. The categories are on the left, the presets and their effects on the right.
[Files]
Source: "Presets\*"; DestDir: "{app}"; Flags: recursesubdirs createallsubdirs ignoreversion
[Code]
// The Music folder as Windows has it (it may be moved, to OneDrive for example), where Triad looks.
function PresetFolder (Param: String): String;
var Music: String; Shell, Folder, Item: Variant;
begin
  Music := '';
  try
    Shell := CreateOleObject ('Shell.Application'); Folder := Shell.NameSpace (13); Item := Folder.Self; Music := Item.Path;
  except
  end;
  if Music = '' then Music := GetEnv ('USERPROFILE') + '\Music';
  Result := Music + '\Triad\Presets';
end;
