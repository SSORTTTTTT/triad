#!/bin/bash
# Sound Stitch: build the AU and VST3 for Apple Silicon and wrap them in an installer package (as Triad's Build-Mac.command).
# Double-click in Finder, or run:  bash Build-Mac.command
#
# Output: Installer/Sound-Stitch-V<n>-macOS-AppleSilicon.pkg  (a full log goes to build-mac.log next to this script)
set -euo pipefail
cd "$(dirname "$0")"
ROOT="$PWD"

GEN="$(sed -n 's/^set(SS_GEN \([0-9]*\)).*/\1/p' "$ROOT/CMakeLists.txt")"
FIX="$(sed -n 's/^set(SS_FIX \([0-9]*\)).*/\1/p' "$ROOT/CMakeLists.txt")"; FIX="${FIX:-0}"   # 1 in V17.0.1: the same plug-in, repaired
VERSION="$GEN.0.$FIX"; SHORT="$GEN"; if [ "$FIX" != 0 ]; then SHORT="$VERSION"; fi
PRODUCT="Sound Stitch V$GEN"
JUCE_COMMIT="29396c22c93392d6738e021b83196283d6e4d850"   # JUCE 8.0.12 (as Triad)
BUILD_DIR="$ROOT/build-mac"
DEPS_DIR="$ROOT/deps"
OUT_DIR="$ROOT/Installer"
LOG="$ROOT/build-mac.log"
ARCHS="${SS_ARCHS:-arm64}"      # SS_ARCHS="arm64;x86_64" makes one that also runs on Intel Macs
MIN_OS="${SS_MIN_OS:-12.0}"     # SS_MIN_OS="10.15": as far back as FL Studio goes (the Apple Silicon half starts at 11.0 by itself)
if [[ "$ARCHS" == *x86_64* && "$MIN_OS" != "12.0" ]]; then
    CHIPS="Intel-and-AppleSilicon"; BUILT_FOR="Runs on Macs with an Intel or an Apple chip (macOS $MIN_OS or later)."
else
    CHIPS="AppleSilicon"; BUILT_FOR="Built natively for Apple Silicon (macOS $MIN_OS or later)."
fi
PKG_PATH="$OUT_DIR/Sound-Stitch-V$SHORT-macOS-$CHIPS.pkg"

export PATH="/opt/homebrew/bin:/usr/local/bin:/Applications/CMake.app/Contents/bin:/usr/bin:/bin:/usr/sbin:/sbin:$PATH"
exec > >(tee "$LOG") 2>&1

finish()
{
    local code=$?
    if [ "$code" -ne 0 ]; then
        echo
        echo "Build stopped. The full log is in build-mac.log. Copy the error above into our chat."
    fi
    if [ -t 0 ]; then read -r -p "Press Return to close..." _ || true; fi
}
trap finish EXIT
step() { echo; echo "==> $*"; }
fail() { echo "ERROR: $*"; exit 1; }

step "Checking dependencies"
echo "macOS $(sw_vers -productVersion), $(uname -m)"
if ! xcode-select -p >/dev/null 2>&1 || ! xcrun --find clang >/dev/null 2>&1; then
    echo "Apple's Command Line Tools are required. A macOS window will offer to install them:"
    echo "click Install, wait for it to finish, then open Build-Mac.command again."
    xcode-select --install >/dev/null 2>&1 || true
    exit 1
fi
for tool in git cmake pkgbuild productbuild pkgutil codesign lipo ditto; do
    command -v "$tool" >/dev/null 2>&1 || fail "Required tool '$tool' was not found (CMake: brew install cmake, or cmake.org)."
done
echo "CMake: $(cmake --version | head -n 1)"

JUCE_DIR="$DEPS_DIR/JUCE"
JUCE_ARGS=()
if [ "$(git -C "$JUCE_DIR" rev-parse HEAD 2>/dev/null || true)" = "$JUCE_COMMIT" ]; then
    JUCE_ARGS=(-DJUCE_SOURCE_DIR="$JUCE_DIR")
else
    echo "Downloading JUCE 8.0.12..."
    rm -rf "$JUCE_DIR"; mkdir -p "$JUCE_DIR"
    if git -C "$JUCE_DIR" init -q && git -C "$JUCE_DIR" remote add origin https://github.com/juce-framework/JUCE.git \
        && git -C "$JUCE_DIR" fetch -q --depth 1 origin "$JUCE_COMMIT" \
        && git -C "$JUCE_DIR" -c advice.detachedHead=false checkout -q FETCH_HEAD; then
        JUCE_ARGS=(-DJUCE_SOURCE_DIR="$JUCE_DIR")
    else
        echo "Shallow JUCE download failed; letting CMake fetch it instead."
        rm -rf "$JUCE_DIR"
    fi
fi

step "Configuring (Release, $ARCHS, macOS $MIN_OS+)"
cmake -S "$ROOT" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="$ARCHS" \
    -DCMAKE_OSX_DEPLOYMENT_TARGET="$MIN_OS" -DSS_BUILD_TESTS=OFF "${JUCE_ARGS[@]+"${JUCE_ARGS[@]}"}"

step "Building Sound Stitch (AU and VST3)"
cmake --build "$BUILD_DIR" --config Release --target SoundStitch_VST3 SoundStitch_AU --parallel "$(sysctl -n hw.ncpu)"

step "Preparing the plug-in bundles"
PKG_WORK="$BUILD_DIR/pkg"
rm -rf "$PKG_WORK"
VST3_ROOT="$PKG_WORK/vst3-root"; AU_ROOT="$PKG_WORK/au-root"
mkdir -p "$VST3_ROOT/Library/Audio/Plug-Ins/VST3" "$AU_ROOT/Library/Audio/Plug-Ins/Components" \
         "$PKG_WORK/components" "$PKG_WORK/scripts-au" "$PKG_WORK/resources" "$OUT_DIR"
stage_bundle()   # source destination
{
    [ -d "$1" ] || fail "Expected build output is missing: $1"
    ditto --norsrc --noextattr --noqtn --noacl "$1" "$2"
    xattr -cr "$2" 2>/dev/null || true
    local binary="$2/Contents/MacOS/$PRODUCT"
    [ -f "$binary" ] || fail "Plug-in binary missing: $binary"
    local archs; archs=$(lipo -archs "$binary")
    [[ " $archs " == *" arm64 "* ]] || fail "$binary is not an Apple Silicon binary (found: $archs)"
    [[ "$ARCHS" != *x86_64* || " $archs " == *" x86_64 "* ]] || fail "$binary has no Intel half (found: $archs)"
    xcrun strip -x "$binary"
    codesign --force --deep --sign - "$2"     # local ad-hoc signature (no Developer ID); Apple Silicon needs one
    codesign --verify --deep --strict "$2"
    echo "  $(basename "$2"): $archs, $(du -sh "$2" | awk '{print $1}'), ad-hoc signed"
}
stage_bundle "$BUILD_DIR/SoundStitch_artefacts/Release/VST3/$PRODUCT.vst3" "$VST3_ROOT/Library/Audio/Plug-Ins/VST3/$PRODUCT.vst3"
stage_bundle "$BUILD_DIR/SoundStitch_artefacts/Release/AU/$PRODUCT.component" "$AU_ROOT/Library/Audio/Plug-Ins/Components/$PRODUCT.component"

step "Building the installer package"
component_plist()   # root plist
{
    pkgbuild --analyze --root "$1" "$2" >/dev/null
    local i=0
    while /usr/libexec/PlistBuddy -c "Print :$i" "$2" >/dev/null 2>&1; do
        /usr/libexec/PlistBuddy -c "Delete :$i:BundleIsRelocatable" "$2" >/dev/null 2>&1 || true
        /usr/libexec/PlistBuddy -c "Add :$i:BundleIsRelocatable bool false" "$2"
        i=$((i + 1))
    done
    [ "$i" -gt 0 ] || fail "pkgbuild found no bundle to describe in $1"
}
component_plist "$VST3_ROOT" "$PKG_WORK/vst3-components.plist"
component_plist "$AU_ROOT"   "$PKG_WORK/au-components.plist"
printf '#!/bin/sh\n/usr/bin/killall -9 AudioComponentRegistrar >/dev/null 2>&1 || true\nexit 0\n' > "$PKG_WORK/scripts-au/postinstall"
chmod 755 "$PKG_WORK/scripts-au/postinstall"
pkgbuild --quiet --root "$VST3_ROOT" --component-plist "$PKG_WORK/vst3-components.plist" \
    --identifier audio.thomasross.soundstitch.v$GEN.vst3 --version "$VERSION" --install-location / "$PKG_WORK/components/SoundStitch-VST3.pkg"
pkgbuild --quiet --root "$AU_ROOT" --component-plist "$PKG_WORK/au-components.plist" --scripts "$PKG_WORK/scripts-au" \
    --identifier audio.thomasross.soundstitch.v$GEN.au --version "$VERSION" --install-location / "$PKG_WORK/components/SoundStitch-AU.pkg"

cat > "$PKG_WORK/resources/welcome.html" <<EOF
<html><body style="font-family: -apple-system, Helvetica; font-size: 13px;">
<h2>$PRODUCT ($VERSION) by Thomas Ross</h2>
<p>The hit from one sound, the body from another, stitched in the middle: drop a kick (or snare, clap, 808) as Sound A
and an 808 as Sound B. It cuts both at their transients on zero crossings, tunes them to the same key, matches their
levels, lines up their phase and crossfades them, with an effects chain on Sound A, Sound B and the result.</p>
<ul>
<li><b>Audio Unit</b> (instrument) &rarr; /Library/Audio/Plug-Ins/Components/$PRODUCT.component</li>
<li><b>VST3</b> (instrument) &rarr; /Library/Audio/Plug-Ins/VST3/$PRODUCT.vst3</li>
</ul>
<p>$BUILT_FOR Quit your DAWs before installing.</p>
</body></html>
EOF
cat > "$PKG_WORK/resources/conclusion.html" <<EOF
<html><body style="font-family: -apple-system, Helvetica; font-size: 13px;">
<h2>$PRODUCT is installed</h2>
<p>Open your DAW, rescan plug-ins if needed, and add <b>$PRODUCT</b> as an instrument (in FL Studio: Plugins &rarr;
Generators). Drop two sounds on it, press play or a MIDI note (C3 / note 60 plays it as rendered), then drag the result
to a track or click Save sound.</p>
</body></html>
EOF
cat > "$PKG_WORK/distribution.xml" <<EOF
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
    <title>$PRODUCT ($VERSION)</title>
    <welcome file="welcome.html" mime-type="text/html"/>
    <conclusion file="conclusion.html" mime-type="text/html"/>
    <options customize="allow" require-scripts="false" hostArchitectures="${ARCHS//;/,}"/>
    <domains enable_anywhere="false" enable_currentUserHome="false" enable_localSystem="true"/>
    <volume-check><allowed-os-versions><os-version min="$MIN_OS"/></allowed-os-versions></volume-check>
    <choices-outline><line choice="au"/><line choice="vst3"/></choices-outline>
    <choice id="au" title="$PRODUCT Audio Unit (AU)" description="Installs $PRODUCT.component in /Library/Audio/Plug-Ins/Components.">
        <pkg-ref id="audio.thomasross.soundstitch.v$GEN.au"/>
    </choice>
    <choice id="vst3" title="$PRODUCT VST3" description="Installs $PRODUCT.vst3 in /Library/Audio/Plug-Ins/VST3.">
        <pkg-ref id="audio.thomasross.soundstitch.v$GEN.vst3"/>
    </choice>
    <pkg-ref id="audio.thomasross.soundstitch.v$GEN.au" version="$VERSION" onConclusion="none">SoundStitch-AU.pkg</pkg-ref>
    <pkg-ref id="audio.thomasross.soundstitch.v$GEN.vst3" version="$VERSION" onConclusion="none">SoundStitch-VST3.pkg</pkg-ref>
</installer-gui-script>
EOF
rm -f "$PKG_PATH"
productbuild --quiet --distribution "$PKG_WORK/distribution.xml" --package-path "$PKG_WORK/components" \
    --resources "$PKG_WORK/resources" "$PKG_PATH"

step "Verifying the installer contents"
VERIFY="$PKG_WORK/verify"; rm -rf "$VERIFY"
pkgutil --expand-full "$PKG_PATH" "$VERIFY"
for entry in "SoundStitch-VST3.pkg:Library/Audio/Plug-Ins/VST3/$PRODUCT.vst3" "SoundStitch-AU.pkg:Library/Audio/Plug-Ins/Components/$PRODUCT.component"; do
    component="${entry%%:*}"; relative="${entry#*:}"
    bundle="$VERIFY/$component/Payload/$relative"
    [ -f "$bundle/Contents/MacOS/$PRODUCT" ] || fail "$component does not contain $relative"
    codesign --verify --deep --strict "$bundle" || fail "Signature check failed inside $component"
    echo "  $component -> /$relative ($(lipo -archs "$bundle/Contents/MacOS/$PRODUCT"), signature OK)"
done
rm -rf "$VERIFY"
echo
echo "Done: $PKG_PATH ($(du -h "$PKG_PATH" | awk '{print $1}'))"
