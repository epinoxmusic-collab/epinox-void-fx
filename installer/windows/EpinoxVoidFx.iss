; EPINOX VOID FX - instalador Windows (Inno Setup 6)
; Uso (o CI faz isso): ISCC /DAppVersion=1.0.0 /DVst3Dir=<pasta com "EPINOX VOID FX.vst3"> /DClapDir=<pasta com "EPINOX VOID FX.clap"> EpinoxVoidFx.iss

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef Vst3Dir
  #define Vst3Dir "..\..\build\EpinoxVoidFx_artefacts\Release\VST3"
#endif
#ifndef ClapDir
  #define ClapDir "..\..\build\EpinoxVoidFx_artefacts\Release\CLAP"
#endif

[Setup]
AppId={{3F433170-3981-4DB4-93C7-893CE9BDDE81}
AppName=EPINOX VOID FX
AppVersion={#AppVersion}
AppVerName=EPINOX VOID FX {#AppVersion}
AppPublisher=EPINOX MUSIC
AppPublisherURL=https://epinoxmusic.com
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
Uninstallable=yes
UninstallDisplayName=EPINOX VOID FX (VST3 + CLAP)
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
; Windows 10 (1607) ou mais novo: minimo do JUCE usado no build
MinVersion=10.0.14393
PrivilegesRequired=admin
OutputDir=..\..\installer-out
OutputBaseFilename=EPINOX-VOID-FX-v{#AppVersion}-Windows-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
; tela com a marca EPINOX (gerada por tools/make_installer_art.py a partir do logo original)
WizardImageFile=..\branding\wizard-100.bmp,..\branding\wizard-125.bmp,..\branding\wizard-150.bmp,..\branding\wizard-175.bmp,..\branding\wizard-200.bmp,..\branding\wizard-250.bmp
WizardSmallImageFile=..\branding\wizard-small-100.bmp,..\branding\wizard-small-125.bmp,..\branding\wizard-small-150.bmp,..\branding\wizard-small-175.bmp,..\branding\wizard-small-200.bmp,..\branding\wizard-small-250.bmp
WizardImageStretch=no
WizardImageBackColor=$080505

[Languages]
Name: "pt"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"

[Types]
Name: "full"; Description: "VST3 + CLAP (recomendado)"
Name: "custom"; Description: "Escolher"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 (Ableton Live, FL Studio, Cubase, Studio One...)"; Types: full custom
Name: "clap"; Description: "CLAP (Bitwig, Reaper, FL Studio 2024+...)"; Types: full

[InstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\EPINOX VOID FX.vst3"
Type: files; Name: "{commoncf64}\CLAP\EPINOX VOID FX.clap"

[Files]
Source: "{#Vst3Dir}\EPINOX VOID FX.vst3\*"; DestDir: "{commoncf64}\VST3\EPINOX VOID FX.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#ClapDir}\EPINOX VOID FX.clap"; DestDir: "{commoncf64}\CLAP"; Components: clap; Flags: ignoreversion

[Messages]
pt.WelcomeLabel1=EPINOX VOID FX {#AppVersion}
pt.WelcomeLabel2=Atmospheric Reverb Engine da EPINOX MUSIC.%n%nBeyond the Space: reverberacao atmosferica, freeze, shimmer, gravity e texturas para os seus sets e producoes.%n%nVai instalar o efeito EPINOX VOID FX em VST3 e CLAP. Feche a DAW antes de continuar.
en.WelcomeLabel1=EPINOX VOID FX {#AppVersion}
en.WelcomeLabel2=Atmospheric Reverb Engine by EPINOX MUSIC.%n%nBeyond the Space.%n%nThis will install the EPINOX VOID FX effect (VST3 and CLAP). Close your DAW before continuing.
pt.FinishedLabel=Instalacao concluida. Abra o Ableton Live, va em Preferencias > Plug-ins e clique em Rescan. O EPINOX VOID FX aparece em Plug-ins > VST3 > EPINOX MUSIC (efeito de audio). Bitwig/Reaper: formato CLAP.
en.FinishedLabel=Done. Open Ableton Live, go to Settings > Plug-ins and click Rescan.
