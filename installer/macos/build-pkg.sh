#!/bin/bash
# EPINOX VOID FX - instalador Mac (.pkg com VST3 + AU + CLAP). Uso: build-pkg.sh <versao> <pasta de build> [saida]
set -euo pipefail
VER="${1:?versao}"
BUILD="${2:?pasta de build}"
OUT="${3:-installer-out}"
HERE="$(cd "$(dirname "$0")" && pwd)"

VST3=$(find "$BUILD" -type d -name "EPINOX VOID FX.vst3" -path "*Release*" | head -1)
AU=$(find "$BUILD" -type d -name "EPINOX VOID FX.component" -path "*Release*" | head -1)
CLAP=$(find "$BUILD" -type d -name "EPINOX VOID FX.clap" -path "*Release*" | head -1)
[ -d "$VST3" ] || { echo "VST3 nao encontrado"; exit 1; }
[ -d "$AU" ] || { echo "AU nao encontrado"; exit 1; }
[ -d "$CLAP" ] || { echo "CLAP nao encontrado"; exit 1; }

# assinatura "ad hoc" (sem notarizacao): o Gatekeeper pode pedir botao direito > Abrir; o postinstall tira a quarentena
for B in "$VST3" "$AU" "$CLAP"; do
  codesign --force --deep -s - "$B"
  codesign --verify --deep --strict "$B"
done

WORK=$(mktemp -d)
mkdir -p "$WORK/vst3" "$WORK/au" "$WORK/clap" "$WORK/res" "$OUT"
ditto "$VST3" "$WORK/vst3/EPINOX VOID FX.vst3"
ditto "$AU" "$WORK/au/EPINOX VOID FX.component"
ditto "$CLAP" "$WORK/clap/EPINOX VOID FX.clap"
# tela do instalador com a marca EPINOX
cp "$HERE/../branding/mac-background.png" "$WORK/res/background.png"
cat > "$WORK/res/welcome.html" <<EOF
<html><head><meta charset="utf-8"></head><body style="font-family:-apple-system,Helvetica;font-size:13px">
<h2 style="letter-spacing:4px">EPINOX VOID FX $VER</h2>
<p><b>Atmospheric Reverb Engine</b> da <b>EPINOX MUSIC</b>.</p>
<p><i>Beyond the Space</i>: reverberação atmosférica, freeze, shimmer e texturas para os seus sets e produções.</p>
<p>Instala o efeito EPINOX VOID FX em VST3, Audio Unit e CLAP. Feche a DAW antes de continuar.</p>
</body></html>
EOF

pkgbuild --root "$WORK/vst3" --install-location "/Library/Audio/Plug-Ins/VST3" \
  --identifier com.epinoxmusic.voidfx.vst3 --version "$VER" --min-os-version 10.13 \
  --scripts "$HERE/scripts" "$WORK/vst3.pkg"
pkgbuild --root "$WORK/au" --install-location "/Library/Audio/Plug-Ins/Components" \
  --identifier com.epinoxmusic.voidfx.au --version "$VER" --min-os-version 10.13 \
  --scripts "$HERE/scripts" "$WORK/au.pkg"
pkgbuild --root "$WORK/clap" --install-location "/Library/Audio/Plug-Ins/CLAP" \
  --identifier com.epinoxmusic.voidfx.clap --version "$VER" --min-os-version 10.13 \
  --scripts "$HERE/scripts" "$WORK/clap.pkg"

cat > "$WORK/dist.xml" <<EOF
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
  <title>EPINOX VOID FX $VER</title>
  <options customize="allow" require-scripts="false" hostArchitectures="arm64,x86_64"/>
  <allowed-os-versions><os-version min="10.13"/></allowed-os-versions>
  <background file="background.png" alignment="bottomleft" scaling="none"/>
  <background-darkAqua file="background.png" alignment="bottomleft" scaling="none"/>
  <welcome file="welcome.html" mime-type="text/html"/>
  <choices-outline><line choice="vst3"/><line choice="au"/><line choice="clap"/></choices-outline>
  <choice id="vst3" title="VST3 (Ableton Live, outras DAWs)"><pkg-ref id="com.epinoxmusic.voidfx.vst3"/></choice>
  <choice id="au" title="Audio Unit (Logic, GarageBand, Ableton)"><pkg-ref id="com.epinoxmusic.voidfx.au"/></choice>
  <pkg-ref id="com.epinoxmusic.voidfx.vst3" version="$VER">vst3.pkg</pkg-ref>
  <choice id="clap" title="CLAP (Bitwig, Reaper...)"><pkg-ref id="com.epinoxmusic.voidfx.clap"/></choice>
  <pkg-ref id="com.epinoxmusic.voidfx.au" version="$VER">au.pkg</pkg-ref>
  <pkg-ref id="com.epinoxmusic.voidfx.clap" version="$VER">clap.pkg</pkg-ref>
</installer-gui-script>
EOF
productbuild --distribution "$WORK/dist.xml" --resources "$WORK/res" --package-path "$WORK" "$OUT/EPINOX-VOID-FX-v$VER-Mac.pkg"
ditto -c -k --keepParent "$VST3" "$OUT/EPINOX-VOID-FX-v$VER-Mac-VST3.zip"
pkgutil --check-signature "$OUT/EPINOX-VOID-FX-v$VER-Mac.pkg" || true
echo "Criado $OUT/EPINOX-VOID-FX-v$VER-Mac.pkg"
