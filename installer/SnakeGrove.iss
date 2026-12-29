#define Repo "https://github.com/lakshitha1992/SnakeGrove"
#define Version GetVersionNumbersString("..\Source\SnakeGrove.exe")
#ifdef Online
  #define Variant "Online"
#else
  #define Variant "Offline"
#endif

[Setup]
AppId=Pulseware.SnakeGrove
AppName=Snake Grove
AppVersion={#Version}
AppPublisher=Pulseware
AppPublisherURL=https://pulseware.online/snake-grove
AppSupportURL=https://pulseware.online/snake-grove
AppUpdatesURL=https://pulseware.online/snake-grove
DefaultDirName={localappdata}\Programs\Snake Grove
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\dist
OutputBaseFilename=SnakeGrove-{#Variant}-Setup
SetupIconFile=..\Source\art\grove.ico
UninstallDisplayIcon={app}\SnakeGrove.exe
WizardStyle=modern
DisableWelcomePage=no
Compression=lzma2
SolidCompression=yes

[Messages]
#ifdef Online
WelcomeLabel2=Setup downloads the latest stable Snake Grove release. An internet connection is required.
#else
WelcomeLabel2=Setup includes Snake Grove {#Version}. You can install and play offline.
#endif

[Tasks]
Name: desktopicon; Description: "Create a desktop shortcut"; Flags: unchecked

[Files]
#ifdef Online
Source: "{tmp}\SnakeGrove.exe"; DestDir: "{app}"; Flags: external
#else
Source: "..\Source\SnakeGrove.exe"; DestDir: "{app}"
#endif

[Icons]
Name: "{userprograms}\Snake Grove"; Filename: "{app}\SnakeGrove.exe"
Name: "{userdesktop}\Snake Grove"; Filename: "{app}\SnakeGrove.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\SnakeGrove.exe"; Description: "Play Snake Grove"; Flags: postinstall nowait skipifsilent

#ifdef Online
[Code]
const
  Assets = '{#Repo}/releases/latest/download/';
var
  Progress: TDownloadWizardPage;

procedure InitializeWizard;
begin
  Progress := CreateDownloadPage('Downloading Snake Grove',
    'Getting the latest stable release...', nil);
end;

function NextButtonClick(CurPageID: Integer): Boolean;
var
  Hash: AnsiString;
begin
  Result := True;
  if CurPageID <> wpReady then Exit;
  Progress.Show;
  try
    try
      Progress.Clear;
      Progress.Add(Assets + 'SnakeGrove.sha256', 'SnakeGrove.sha256', '');
      Progress.Download;
      if not LoadStringFromFile(ExpandConstant('{tmp}\SnakeGrove.sha256'), Hash) then
        RaiseException('Cannot read the release checksum.');
      if Length(Trim(String(Hash))) <> 64 then
        RaiseException('Invalid release checksum.');
      Progress.Clear;
      Progress.Add(Assets + 'SnakeGrove.exe', 'SnakeGrove.exe', Trim(String(Hash)));
      Progress.Download;
    except
      Result := False;
      if not Progress.AbortedByUser then
        SuppressibleMsgBox('Download failed. Check your connection or use the offline installer.'
          + #13#10 + GetExceptionMessage, mbError, MB_OK, IDOK);
    end;
  finally
    Progress.Hide;
  end;
end;
#endif
