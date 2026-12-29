; Instalador de PosCuba (Inno Setup 6.3 o superior).
; Lo compila scripts\deploy.ps1 a partir de dist\PosCuba:
;   ISCC.exe /DAppVersion=1.2.0 /DSourceDir=..\dist\PosCuba /DOutputDir=..\dist installer\PosCuba.iss
; No toca los datos: la base de datos (%APPDATA%\PosCuba) y los respaldos (Documentos\PosCuba)
; se conservan al actualizar y al desinstalar.

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef SourceDir
  #define SourceDir "..\dist\PosCuba"
#endif
#ifndef OutputDir
  #define OutputDir "..\dist"
#endif

[Setup]
AppId={{6E0C6B4A-3F1D-4C2B-9D57-5A9A1C2E7B11}
AppName=PosCuba
AppVersion={#AppVersion}
AppVerName=PosCuba {#AppVersion}
AppPublisher=PosCuba
VersionInfoVersion={#AppVersion}
DefaultDirName={autopf}\PosCuba
DefaultGroupName=PosCuba
DisableProgramGroupPage=yes
; Sin permisos de administrador por defecto (instala para el usuario); se puede elegir "todos los usuarios".
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
SetupIconFile=..\resources\icons\poscuba.ico
UninstallDisplayIcon={app}\poscuba.ico
OutputDir={#OutputDir}
OutputBaseFilename=PosCuba-{#AppVersion}-Setup
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
CloseApplications=yes
RestartApplications=no

[Languages]
Name: "es"; MessagesFile: "compiler:Languages\Spanish.isl"

; Un solo instalador con las dos ediciones. Comparten la base de datos, asi que solo se puede
; tener una abierta a la vez. Al actualizar se propone lo que se eligio antes (la primera vez, las dos).
[Types]
Name: "ambas"; Description: "Las dos: PosCuba Mercado y PosCuba Tienda"
Name: "mercado"; Description: "Solo PosCuba Mercado (productos cerrados y elaboración)"
Name: "custom"; Description: "Personalizada"; Flags: iscustom

[Components]
Name: "mercado"; Description: "PosCuba Mercado (productos cerrados y elaboración)"; Types: ambas mercado custom
Name: "tienda"; Description: "PosCuba Tienda (solo productos cerrados)"; Types: ambas custom

[Tasks]
Name: "desktopicon"; Description: "Crear un acceso directo en el escritorio"; GroupDescription: "Accesos directos:"

[InstallDelete]
; Al reinstalar sin un componente se quitan su programa y sus accesos directos.
Type: files; Name: "{app}\PosCuba.exe"; Components: not tienda
Type: files; Name: "{app}\PosCuba (modo compatible).bat"; Components: not tienda
Type: files; Name: "{group}\PosCuba.lnk"; Components: not tienda
Type: files; Name: "{group}\PosCuba (modo compatible).lnk"; Components: not tienda
Type: files; Name: "{autodesktop}\PosCuba.lnk"; Components: not tienda
Type: files; Name: "{app}\PosCubaMercado.exe"; Components: not mercado
Type: files; Name: "{app}\PosCuba Mercado (modo compatible).bat"; Components: not mercado
Type: files; Name: "{group}\PosCuba Mercado.lnk"; Components: not mercado
Type: files; Name: "{group}\PosCuba Mercado (modo compatible).lnk"; Components: not mercado
Type: files; Name: "{autodesktop}\PosCuba Mercado.lnk"; Components: not mercado

[Files]
; Lo comun (DLL, plugins, QML) se instala siempre; cada programa, con su componente.
Source: "{#SourceDir}\*"; DestDir: "{app}"; \
    Excludes: "\PosCuba.exe,\PosCubaMercado.exe,\PosCuba (modo compatible).bat,\PosCuba Mercado (modo compatible).bat"; \
    Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\resources\icons\poscuba.ico"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#SourceDir}\PosCubaMercado.exe"; DestDir: "{app}"; Components: mercado; Flags: ignoreversion
Source: "{#SourceDir}\PosCuba Mercado (modo compatible).bat"; DestDir: "{app}"; Components: mercado; Flags: ignoreversion
Source: "{#SourceDir}\PosCuba.exe"; DestDir: "{app}"; Components: tienda; Flags: ignoreversion
Source: "{#SourceDir}\PosCuba (modo compatible).bat"; DestDir: "{app}"; Components: tienda; Flags: ignoreversion

[Icons]
Name: "{group}\PosCuba Mercado"; Filename: "{app}\PosCubaMercado.exe"; Components: mercado
Name: "{group}\PosCuba Mercado (modo compatible)"; Filename: "{app}\PosCubaMercado.exe"; Parameters: "--software"; \
    Comment: "Usar si la ventana sale en negro o parpadea"; Components: mercado
Name: "{group}\PosCuba"; Filename: "{app}\PosCuba.exe"; Components: tienda
Name: "{group}\PosCuba (modo compatible)"; Filename: "{app}\PosCuba.exe"; Parameters: "--software"; \
    Comment: "Usar si la ventana sale en negro o parpadea"; Components: tienda
Name: "{group}\Desinstalar PosCuba"; Filename: "{uninstallexe}"
Name: "{autodesktop}\PosCuba Mercado"; Filename: "{app}\PosCubaMercado.exe"; Components: mercado; Tasks: desktopicon
Name: "{autodesktop}\PosCuba"; Filename: "{app}\PosCuba.exe"; Components: tienda; Tasks: desktopicon

[Run]
; Una sola casilla: abre Mercado si se instalo; si no, la Tienda.
Filename: "{app}\PosCubaMercado.exe"; Description: "Abrir PosCuba Mercado ahora"; Components: mercado; \
    Flags: nowait postinstall skipifsilent
Filename: "{app}\PosCuba.exe"; Description: "Abrir PosCuba ahora"; Components: tienda and not mercado; \
    Flags: nowait postinstall skipifsilent

[Code]
// No se puede continuar sin elegir al menos uno de los dos programas.
function NextButtonClick(CurPageID: Integer): Boolean;
begin
  Result := True;
  if (CurPageID = wpSelectComponents) and (WizardSelectedComponents(False) = '') then
  begin
    SuppressibleMsgBox('Marca al menos un programa: PosCuba Mercado o PosCuba Tienda.', mbError, MB_OK, IDOK);
    Result := False;
  end;
end;
