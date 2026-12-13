; Instalator Mateo Tape Pro (Inno Setup 6)
; Instaluje wtyczkę VST3 do C:\Program Files\Common Files\VST3

#define AppName "Mateo Tape Pro"
#define AppVersion "1.0.0"

[Setup]
AppId={{77C18C24-1F35-4A26-9E5D-2D33FC06FD18}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher=Mateo
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableReadyPage=no
OutputDir=..\dist
OutputBaseFilename=Mateo-Tape-Pro-Setup
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin
Compression=lzma2
SolidCompression=yes
UninstallDisplayName={#AppName}
WizardStyle=modern

[Languages]
Name: "polish"; MessagesFile: "compiler:Languages\Polish.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "..\build\MateoTapePro_artefacts\Release\VST3\Mateo Tape Pro.vst3\*"; \
    DestDir: "{commoncf64}\VST3\Mateo Tape Pro.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Mateo Tape Pro.vst3"
