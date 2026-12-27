#!/bin/bash
# Triad v26's presets as an update installer: into the Music folder of whoever installs it (Triad > Presets), no password.
set -euo pipefail
cd "$(dirname "$0")"
W="$(mktemp -d)"; OUT="$PWD/Installer"; mkdir -p "$OUT" "$W/root" "$W/parts" "$W/resources"
ditto --norsrc --noextattr --noacl Presets "$W/root"; find "$W/root" -name '.DS_Store' -delete; chmod -R u=rwX,go=rX "$W/root"
N="$(find "$W/root" -name '*.triadpreset' | wc -l | tr -d ' ')"; C="$(find "$W/root" -mindepth 1 -maxdepth 1 -type d | wc -l | tr -d ' ')"
pkgbuild --quiet --root "$W/root" --identifier audio.thomasross.triad.presets --version 26.1 --install-location /Music/Triad/Presets "$W/parts/Presets.pkg"
page() { printf '<html><body style="font-family: -apple-system, Helvetica; font-size: 13px;"><h2>%s</h2>%s</body></html>' "$1" "$2"; }
page "Presets for Triad v26" "<p>This update adds $N presets in $C categories to the Triad v26 you already have.</p><p>They go into your Music folder, under Triad and Presets. Presets you saved yourself stay as they are, under Mine.</p><p>Works on every Mac with Triad v26.</p>" > "$W/resources/welcome.html"
page "The presets are in" "<p>Open Triad v26 and click the preset name at the top. The categories are on the left, the presets and their effects on the right.</p>" > "$W/resources/conclusion.html"
cat > "$W/distribution.xml" <<X
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
    <title>Triad v26 Presets</title>
    <welcome file="welcome.html" mime-type="text/html"/>
    <conclusion file="conclusion.html" mime-type="text/html"/>
    <options customize="never" require-scripts="false" hostArchitectures="arm64,x86_64"/>
    <domains enable_anywhere="false" enable_currentUserHome="true" enable_localSystem="false"/>
    <choices-outline><line choice="presets"/></choices-outline>
    <choice id="presets" title="Presets" visible="false"><pkg-ref id="audio.thomasross.triad.presets"/></choice>
    <pkg-ref id="audio.thomasross.triad.presets" version="26.1" onConclusion="none">Presets.pkg</pkg-ref>
</installer-gui-script>
X
productbuild --quiet --distribution "$W/distribution.xml" --package-path "$W/parts" --resources "$W/resources" "$OUT/Triad-v26-Presets-macOS.pkg"
ls -la "$OUT"
