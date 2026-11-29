; Inno Setup script for Holyland (docs/port/LAUNCHER.md, "Releases"). Run packaging/windows/build-windows.sh,
; which sets every name below from packaging/package.env and stages the files; never iscc on its own.
;
; The installer does not ask for the disc: the launcher asks at the first start, builds the game into
; %LOCALAPPDATA%\luxantiqua\builds and keeps settings and saves in %APPDATA%\luxantiqua (port/platform/data_dir.c), so the
; install folder stays read-only and an upgrade keeps the builds. Lux Antiqua: an uninstall removes the builds
; ([UninstallDelete]) and leaves settings and saves alone.
#define AppVersion GetEnv("HOLYLAND_VERSION")
#define FileName   GetEnv("HOLYLAND_NAME")
#define AppName    GetEnv("HOLYLAND_DISPLAY_NAME")
#define Exe        GetEnv("HOLYLAND_APP_ID") + ".exe"
#define AppGuid    GetEnv("HOLYLAND_INNO_APP_ID")
#define Stage      GetEnv("HOLYLAND_STAGE")
#define Out        GetEnv("HOLYLAND_OUT")
#define Privileges GetEnv("HOLYLAND_INNO_PRIVILEGES")
#if AppVersion == "" || AppName == "" || FileName == "" || AppGuid == "" || Stage == "" || Out == ""
  #error Run packaging/windows/build-windows.sh rather than iscc directly.
#endif
#if Privileges == ""
  #define Privileges "lowest"
#endif

[Setup]
AppId={{{#AppGuid}}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher=SeventySixx
PrivilegesRequired={#Privileges}
DefaultDirName={autopf}\{#AppName}
DefaultGroupName={#AppName}
UninstallDisplayIcon={app}\{#Exe}
OutputDir={#Out}
OutputBaseFilename={#FileName}-{#AppVersion}-win-x64-setup
Compression=lzma2/max
SolidCompression=yes
; LZMA2 in blocks on 4 threads (the release workflow's runner has 4): a little larger, minutes faster
LZMANumBlockThreads=4
LZMAUseSeparateProcess=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
WizardStyle=modern
LicenseFile={#Stage}\LICENSE.txt
DisableProgramGroupPage=yes
ShowLanguageDialog=no

; Lux Antiqua: as the launcher, Windows' language if it is one of these, with no question; English otherwise (the first)
[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "italian"; MessagesFile: "compiler:Languages\Italian.isl"
Name: "french"; MessagesFile: "compiler:Languages\French.isl"
Name: "german"; MessagesFile: "compiler:Languages\German.isl"
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"

; (the file starts with a byte order mark, so that Inno reads these as UTF-8)
[CustomMessages]
english.LauncherShortcut=disc, rebuild, updates
italian.LauncherShortcut=disco, ricompilazione, aggiornamenti
french.LauncherShortcut=disque, recompilation, mises à jour
german.LauncherShortcut=Disc, Neukompilierung, Updates
spanish.LauncherShortcut=disco, recompilación, actualizaciones

; Lux Antiqua: the last page's text (Inno's two forms of it, with and without shortcuts)
[Messages]
english.FinishedLabel=Setup has finished installing [name].%n%nNext: start [name] from its shortcut on the desktop or in the Start menu and follow the instructions. The first time, it asks for your European (PAL) disc image and builds the game.
english.FinishedLabelNoIcons=Setup has finished installing [name].%n%nNext: start [name] from its shortcut on the desktop or in the Start menu and follow the instructions. The first time, it asks for your European (PAL) disc image and builds the game.
italian.FinishedLabel=L'installazione di [name] è terminata.%n%nProssimi passi: avvia [name] dal collegamento sul desktop o nel menu Start e segui le istruzioni. La prima volta ti chiede l'immagine del tuo disco europeo (PAL) e compila il gioco.
italian.FinishedLabelNoIcons=L'installazione di [name] è terminata.%n%nProssimi passi: avvia [name] dal collegamento sul desktop o nel menu Start e segui le istruzioni. La prima volta ti chiede l'immagine del tuo disco europeo (PAL) e compila il gioco.
french.FinishedLabel=L'installation de [name] est terminée.%n%nEnsuite : lancez [name] depuis son raccourci sur le bureau ou dans le menu Démarrer et suivez les instructions. La première fois, il demande l'image de votre disque européen (PAL) et compile le jeu.
french.FinishedLabelNoIcons=L'installation de [name] est terminée.%n%nEnsuite : lancez [name] depuis son raccourci sur le bureau ou dans le menu Démarrer et suivez les instructions. La première fois, il demande l'image de votre disque européen (PAL) et compile le jeu.
german.FinishedLabel=Die Installation von [name] ist abgeschlossen.%n%nNächste Schritte: Starten Sie [name] über die Verknüpfung auf dem Desktop oder im Startmenü und folgen Sie den Anweisungen. Beim ersten Mal fragt das Programm nach dem Abbild Ihrer europäischen Disc (PAL) und kompiliert das Spiel.
german.FinishedLabelNoIcons=Die Installation von [name] ist abgeschlossen.%n%nNächste Schritte: Starten Sie [name] über die Verknüpfung auf dem Desktop oder im Startmenü und folgen Sie den Anweisungen. Beim ersten Mal fragt das Programm nach dem Abbild Ihrer europäischen Disc (PAL) und kompiliert das Spiel.
spanish.FinishedLabel=La instalación de [name] ha terminado.%n%nSiguientes pasos: inicie [name] desde su acceso directo en el escritorio o en el menú Inicio y siga las instrucciones. La primera vez le pedirá la imagen de su disco europeo (PAL) y compilará el juego.
spanish.FinishedLabelNoIcons=La instalación de [name] ha terminado.%n%nSiguientes pasos: inicie [name] desde su acceso directo en el escritorio o en el menú Inicio y siga las instrucciones. La primera vez le pedirá la imagen de su disco europeo (PAL) y compilará el juego.

[Tasks]
Name: desktopicon; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

; An upgrade installs over the old folder and Inno removes nothing the new release dropped: the old release's
; source and tools go first (never the player's files, which are not here)
[InstallDelete]
Type: filesandordirs; Name: "{app}\content"

; Lux Antiqua: the game the launcher built goes with the program (only its builds: settings and saves, in
; %APPDATA%, stay). An upgrade does not uninstall, so it keeps them.
[UninstallDelete]
Type: filesandordirs; Name: "{localappdata}\{#GetEnv("HOLYLAND_APP_ID")}\builds"
Type: dirifempty; Name: "{localappdata}\{#GetEnv("HOLYLAND_APP_ID")}"

[Files]
Source: "{#Stage}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\{#AppName}"; Filename: "{app}\{#Exe}"
Name: "{group}\{#AppName} ({cm:LauncherShortcut})"; Filename: "{app}\{#Exe}"; Parameters: "--launcher"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#Exe}"; Tasks: desktopicon

[Run]
; Lux Antiqua: setup never offers to start the program (Avira quarantined an installer that did, as a dropper; with
; the program started from its shortcut it did not); the last page says what to do next ([Messages])
; The launcher's own update (launcher/platform/windows.cpp, InstallerInstallation) runs this installer silently with
; /HOLYLANDRELAUNCH: the new launcher starts when it is done
Filename: "{app}\{#Exe}"; Flags: nowait; Check: UpdateRelaunch

[Code]
function UpdateRelaunch: Boolean;
var
  I: Integer;
begin
  Result := False;
  for I := 1 to ParamCount do
    if CompareText(ParamStr(I), '/HOLYLANDRELAUNCH') = 0 then
      Result := True;
end;
