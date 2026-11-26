; Inno Setup script - builds LUXXETUNE_Setup.exe
#define AppName "LUXXETUNE"
#define AppVersion "1.0.0"
#define VstSource "..\build\LUXXETUNE_artefacts\Release\VST3\LUXXETUNE.vst3"

[Setup]
AppId={{8B1E5A52-6C3D-4F0B-9A55-2C7D1E4F9A10}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher=LUXXE
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableReadyPage=no
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=Output
OutputBaseFilename=LUXXETUNE_Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
InfoAfterFile=AfterInstall.txt
UninstallDisplayName={#AppName} VST3

[Files]
Source: "{#VstSource}\*"; DestDir: "{app}\LUXXETUNE.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[Messages]
FinishedLabel=LUXXETUNE has been installed to the system VST3 folder.%n%nOpen FL Studio and rescan plugins (see the next page).
