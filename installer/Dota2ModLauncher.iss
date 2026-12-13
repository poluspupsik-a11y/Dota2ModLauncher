; Dota2ModLauncher.iss - per-user installer built with Inno Setup 6.
; Compile: ISCC.exe installer\Dota2ModLauncher.iss

#define AppName "Dota 2 Mod Launcher"
#define AppVersion "1.3.0"
#define AppExe "Launcher.exe"
#define ProjectDir ".."

[Setup]
AppId={{590807EE-D0D7-4A6E-8E09-8394C967DB64}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher=Dota 2 Mod Launcher
AppPublisherURL=https://github.com/poluspupsik-a11y/Dota2ModLauncher
AppSupportURL=https://github.com/poluspupsik-a11y/Dota2ModLauncher
AppUpdatesURL=https://github.com/poluspupsik-a11y/Dota2ModLauncher
DefaultDirName={localappdata}\Programs\Dota2ModLauncher
DefaultGroupName={#AppName}
DisableProgramGroupPage=yes
DisableWelcomePage=no
PrivilegesRequired=lowest
UsePreviousAppDir=yes
UsePreviousLanguage=yes
UsePreviousTasks=yes
OutputDir={#ProjectDir}\dist
OutputBaseFilename=Setup-Dota2ModLauncher-{#AppVersion}
SetupIconFile={#ProjectDir}\src\launcher.ico
UninstallDisplayIcon={app}\{#AppExe}
UninstallDisplayName={#AppName}
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
CloseApplications=yes
RestartApplications=no

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "russian"; MessagesFile: "compiler:Languages\Russian.isl"

[CustomMessages]
english.CreateDesktopIcon=Create a &desktop shortcut
russian.CreateDesktopIcon=РЎРѕР·РґР°С‚СЊ СЏСЂР»С‹Рє РЅР° &СЂР°Р±РѕС‡РµРј СЃС‚РѕР»Рµ
english.LaunchApp=Launch {#AppName}
russian.LaunchApp=Р—Р°РїСѓСЃС‚РёС‚СЊ {#AppName}

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[Files]
Source: "{#ProjectDir}\{#AppExe}"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#ProjectDir}\README.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#ProjectDir}\LICENSE"; DestDir: "{app}"; Flags: ignoreversion

[Dirs]
Name: "{app}\mods"

[Icons]
Name: "{group}\{#AppName}"; Filename: "{app}\{#AppExe}"; WorkingDir: "{app}"
Name: "{group}\{cm:UninstallProgram,{#AppName}}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppExe}"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#AppExe}"; Description: "{cm:LaunchApp}"; WorkingDir: "{app}"; Flags: nowait postinstall skipifsilent

[UninstallRun]
; the launcher is closed by Restart Manager before files are removed

