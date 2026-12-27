; The setup program: one file, for the user who runs it, with nothing to ask an
; administrator for. Made by make_installer.ps1, which gathers the folder.

#ifndef Folder
  #error Run make_installer.ps1, which says where the application is
#endif

#define Program "lyricsbackdrop.exe"
#define Version GetVersionNumbersString(Folder + "\" + Program)
; Three numbers, as the application says it itself.
#define Version Copy(Version, 1, RPos(".", Version) - 1)
#define Home "https://github.com/SMutaf/LyricsBackdrop"

; What the application calls its folders. See docs/packaging.md.
#ifndef DataName
  #define DataName "LyricsBackdrop"
#endif

[Setup]
; Never to change: it is how a newer version knows the older one.
AppId={{E83634D9-7920-41E6-863A-D1B7DD62BE3F}
AppName=LyricsBackdrop
AppVersion={#Version}
AppVerName=LyricsBackdrop {#Version}
AppPublisher=SMutaf
AppPublisherURL={#Home}
AppSupportURL={#Home}/issues
AppUpdatesURL={#Home}/releases
VersionInfoVersion={#Version}
VersionInfoCopyright=Copyright (c) 2026 Mutaf
VersionInfoDescription=LyricsBackdrop Setup
OutputBaseFilename=LyricsBackdrop-Setup

PrivilegesRequired=lowest
DefaultDirName={autopf}\LyricsBackdrop
DisableProgramGroupPage=yes
DisableReadyPage=yes
UsePreviousTasks=yes

; What Qt 6.8 runs on, and what Windows can say of the song playing.
MinVersion=10.0.17763
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible

WizardStyle=modern dynamic
SetupIconFile=..\..\src\app\icon\lyricsbackdrop.ico
WizardImageFile=wizard.png
WizardImageFileDynamicDark=wizard.png
WizardSmallImageFile=..\..\src\app\icon\lyricsbackdrop.png
WizardSmallImageFileDynamicDark=..\..\src\app\icon\lyricsbackdrop.png
UninstallDisplayIcon={app}\{#Program}
UninstallDisplayName=LyricsBackdrop

Compression=lzma2/ultra64
SolidCompression=yes

[Messages]
FinishedLabel=LyricsBackdrop is installed. It lives beside the clock: click its icon there to choose how the lyrics look.

[Tasks]
Name: "desktopicon"; Description: "Put a shortcut on the desktop"

[InstallDelete]
; What an older version brought and this one may not. The user's own themes are
; not in here but with their settings.
Type: filesandordirs; Name: "{app}\qml"
Type: filesandordirs; Name: "{app}\themes"
Type: filesandordirs; Name: "{app}\licenses"
Type: files; Name: "{app}\Qt6*.dll"

[Files]
Source: "{#Folder}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\LyricsBackdrop"; Filename: "{app}\{#Program}"
Name: "{autodesktop}\LyricsBackdrop"; Filename: "{app}\{#Program}"; Tasks: desktopicon

[Registry]
; Starting with Windows is the application's own business, and it is not added
; here. What it may have written is taken away with it.
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: none; ValueName: "LyricsBackdrop"; Flags: dontcreatekey uninsdeletevalue

[Run]
Filename: "{app}\{#Program}"; Description: "Start LyricsBackdrop"; Flags: nowait postinstall skipifsilent

[Code]
// Closing its window leaves the application running, so it is asked to quit in
// its own way, and its files are waited for.
function IsInUse(const Path: String): Boolean;
var
  Stream: TFileStream;
begin
  Result := False;
  if FileExists(Path) then
  begin
    try
      Stream := TFileStream.Create(Path, fmOpenReadWrite);
      Stream.Free;
    except
      Result := True;
    end;
  end;
end;

procedure AskToQuit;
var
  Path: String;
  Code, Tries: Integer;
begin
  Path := ExpandConstant('{app}\{#Program}');
  if IsInUse(Path) then
  begin
    Exec(Path, '--quit', '', SW_HIDE, ewWaitUntilTerminated, Code);
    for Tries := 1 to 50 do
    begin
      if not IsInUse(Path) then
        Break;
      Sleep(100);
    end;
  end;
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  AskToQuit;
  Result := '';
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
  if CurUninstallStep = usUninstall then
    AskToQuit;

  // Kept unless the user says otherwise: somebody taking it off to put it
  // back on would not expect to begin again.
  if (CurUninstallStep = usPostUninstall) and not UninstallSilent then
  begin
    if MsgBox('Delete your settings, your own themes and the saved lyrics as well?',
              mbConfirmation, MB_YESNO or MB_DEFBUTTON2) = IDYES then
    begin
      DelTree(ExpandConstant('{localappdata}\{#DataName}'), True, True, True);
      DelTree(ExpandConstant('{userappdata}\{#DataName}'), True, True, True);
    end;
  end;
end;
