; Instalador do Snake Game (Inno Setup 6.3 ou mais novo)
;
; 1. Compile o projeto no Visual Studio em Release | x64.
; 2. Abra este arquivo no Inno Setup e use Build > Compile (Ctrl+F9).
; 3. O instalador sai em instalador\Output\.

#define AppName      "Snake Game"
#define AppVersion   "1.0.0"
#define AppPublisher "JelsonJr"
#define AppURL       "https://github.com/JelsonJr"
#define AppExe       "SnakeGame.exe"
#define BuildDir     "..\x64\Release"

[Setup]
; Nunca mude o AppId: e ele que identifica o jogo em atualizacoes e na desinstalacao.
AppId={{D5307A3B-BD1A-494D-9E1C-02102CDD3F96}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#AppPublisher}
AppPublisherURL={#AppURL}
SetupIconFile=..\assets\sprites\icon.ico
; Instala por usuario, sem pedir administrador (em %LOCALAPPDATA%\Programs).
; Assim o jogo consegue gravar o settings.cfg na propria pasta.
PrivilegesRequired=lowest
DefaultDirName={autopf}\{#AppName}
DefaultGroupName={#AppName}
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=Output
OutputBaseFilename=SnakeGame-Setup-{#AppVersion}
UninstallDisplayIcon={app}\{#AppExe}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Languages]
Name: "brazilianportuguese"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
; Executavel, DLLs do SFML e runtime do Visual C++ (copiados pelo pos-build do Release)
Source: "{#BuildDir}\{#AppExe}"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#BuildDir}\*.dll"; DestDir: "{app}"; Flags: ignoreversion
; Fontes, sons, musicas e sprites (os .aseprite ficam de fora)
Source: "{#BuildDir}\assets\*"; DestDir: "{app}\assets"; Excludes: "*.aseprite"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\{#AppName}"; Filename: "{app}\{#AppExe}"; WorkingDir: "{app}"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppExe}"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#AppExe}"; WorkingDir: "{app}"; Description: "{cm:LaunchProgram,{#AppName}}"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
; O settings.cfg e criado pelo jogo, entao o desinstalador precisa apagar a parte
Type: files; Name: "{app}\settings.cfg"
