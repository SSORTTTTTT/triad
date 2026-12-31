#!/bin/bash
# Triad — build the AU and VST3 for Apple Silicon and wrap them in an installer package.
# Double-click in Finder, or run:  bash Build-Mac.command
# For Macs with an Intel chip too (Thomas, 27 December 2026: "Can we also make a version for Mac Intel chips?"):
#   TRIAD_ARCHS="arm64;x86_64" bash Build-Mac.command   makes one that runs on both, from macOS 10.15 (as Sound Stitch's)
#
# Output: Installer/Triad-v32-<version>-macOS-AppleSilicon.pkg (or -macOS-Intel-and-AppleSilicon.pkg): one installer for Triad, Triad Time and Triad Split
# (Thomas, 27 December 2026: "just triad, one installer, and it installs triad time as well, and it installs triad split")
# A full log is written to build-mac.log next to this script.
set -euo pipefail
cd "$(dirname "$0")"
ROOT="$PWD"

VERSION="$(sed -n 's/^project(Triad VERSION \([0-9.]*\).*/\1/p' "$ROOT/CMakeLists.txt")"   # (the one place it stands)
PRODUCT="Triad v32"                 # bundle and display name (plug-in IDs unchanged from Triad 0.1)
JUCE_COMMIT="29396c22c93392d6738e021b83196283d6e4d850"   # JUCE 8.0.12
CMAKE_FALLBACK_VERSION="3.31.9"
CMAKE_FALLBACK_SHA256="eb9d0b2b6a5b900e2f5811326a86ea393a146e4cb2384d15512c226e9c98f8bf"
BUILD_DIR="$ROOT/build-mac"
DEPS_DIR="$ROOT/deps"
OUT_DIR="$ROOT/Installer"
ARCHS="${TRIAD_ARCHS:-arm64}"
case "$ARCHS" in
    arm64)          CHIPS="AppleSilicon"; MIN_MACOS="12.0"
                    BUILT_FOR="For Apple Silicon, macOS 12 or later." ;;
    "arm64;x86_64") CHIPS="Intel-and-AppleSilicon"; MIN_MACOS="10.15"   # (many Intel Macs stay on an older macOS; the Apple Silicon half starts at 11 by itself)
                    BUILT_FOR="For Macs with an Intel or an Apple chip, macOS 10.15 (Catalina) or later." ;;
    *) echo "TRIAD_ARCHS is \"arm64\" or \"arm64;x86_64\""; exit 1 ;;
esac
PKG_NAME="Triad-v32-$VERSION-macOS-$CHIPS.pkg"
TIME_PRODUCT="Triad Time"            # Triad's time / volume gate as a plug-in of its own
SPLIT_PRODUCT="Triad Split"          # split mode: one band per track or mixer insert
PKG_PATH="$OUT_DIR/$PKG_NAME"
LOG="$ROOT/build-mac.log"
STATUS="$ROOT/build-mac.status"

export PATH="/opt/homebrew/bin:/usr/local/bin:/Applications/CMake.app/Contents/bin:/usr/bin:/bin:/usr/sbin:/sbin:$PATH"

echo "RUNNING $(date '+%Y-%m-%d %H:%M:%S')" > "$STATUS"
exec > >(tee "$LOG") 2>&1

finish()
{
    local code=$?
    if [ "$code" -eq 0 ]; then
        echo "SUCCESS $PKG_PATH" > "$STATUS"
    else
        echo "FAILED ($code)" > "$STATUS"
        echo
        echo "Build stopped. The full log is in build-mac.log. Copy the error above into our chat."
    fi
    if [ -t 0 ]; then read -r -p "Press Return to close..." _ || true; fi
}
trap finish EXIT

step() { echo; echo "==> $*"; }
fail() { echo "ERROR: $*"; exit 1; }

version_at_least_3_22()
{
    local major minor
    IFS=. read -r major minor _ <<< "$1"
    [[ "$major" =~ ^[0-9]+$ && "$minor" =~ ^[0-9]+$ ]] || return 1
    [ "$major" -gt 3 ] || { [ "$major" -eq 3 ] && [ "$minor" -ge 22 ]; }
}

# ---------------------------------------------------------------------------
step "Checking dependencies"
echo "macOS $(sw_vers -productVersion) ($(sw_vers -buildVersion)), $(sysctl -n machdep.cpu.brand_string 2>/dev/null || uname -m)"
echo "Building for:    $ARCHS"

if ! xcode-select -p >/dev/null 2>&1 || ! xcrun --find clang >/dev/null 2>&1; then
    echo "Apple's Command Line Tools are required. A macOS window will offer to install them:"
    echo "click Install, wait for it to finish, then open Build-Mac.command again."
    xcode-select --install >/dev/null 2>&1 || true
    exit 1
fi
echo "Developer tools: $(xcode-select -p)"
echo "Compiler:        $(xcrun clang --version | head -n 1)"
echo "macOS SDK:       $(xcrun --show-sdk-version)"

for tool in git pkgbuild productbuild pkgutil codesign lipo ditto plutil shasum curl; do
    command -v "$tool" >/dev/null 2>&1 || fail "Required tool '$tool' was not found."
done
echo "Git:             $(git --version)"

CMAKE=""
if command -v cmake >/dev/null 2>&1; then
    found_version=$(cmake --version | head -n 1 | awk '{print $3}')
    if version_at_least_3_22 "$found_version"; then
        CMAKE="$(command -v cmake)"
    else
        echo "Found CMake $found_version, but 3.22 or newer is needed."
    fi
fi
if [ -z "$CMAKE" ]; then
    local_cmake="$DEPS_DIR/cmake-$CMAKE_FALLBACK_VERSION-macos-universal/CMake.app/Contents/bin/cmake"
    if [ ! -x "$local_cmake" ]; then
        echo "Downloading CMake $CMAKE_FALLBACK_VERSION from github.com/Kitware/CMake (used only for this build)..."
        mkdir -p "$DEPS_DIR"
        tarball="$DEPS_DIR/cmake-$CMAKE_FALLBACK_VERSION-macos-universal.tar.gz"
        curl -fL --retry 3 -o "$tarball.part" \
            "https://github.com/Kitware/CMake/releases/download/v$CMAKE_FALLBACK_VERSION/cmake-$CMAKE_FALLBACK_VERSION-macos-universal.tar.gz"
        echo "$CMAKE_FALLBACK_SHA256  $tarball.part" | shasum -a 256 -c - || fail "CMake download checksum mismatch."
        mv "$tarball.part" "$tarball"
        tar -xzf "$tarball" -C "$DEPS_DIR"
        rm -f "$tarball"
    fi
    CMAKE="$local_cmake"
fi
echo "CMake:           $("$CMAKE" --version | head -n 1) ($CMAKE)"

# JUCE: a shallow checkout of the pinned commit (the commit hash verifies the content).
JUCE_DIR="$DEPS_DIR/JUCE"
JUCE_ARGS=()
if [ "$(git -C "$JUCE_DIR" rev-parse HEAD 2>/dev/null || true)" = "$JUCE_COMMIT" ]; then
    JUCE_ARGS=(-DJUCE_SOURCE_DIR="$JUCE_DIR")
else
    echo "Downloading JUCE 8.0.12 (commit ${JUCE_COMMIT:0:12})..."
    rm -rf "$JUCE_DIR"
    mkdir -p "$JUCE_DIR"
    if git -C "$JUCE_DIR" init -q \
        && git -C "$JUCE_DIR" remote add origin https://github.com/juce-framework/JUCE.git \
        && git -C "$JUCE_DIR" fetch -q --depth 1 origin "$JUCE_COMMIT" \
        && git -C "$JUCE_DIR" -c advice.detachedHead=false checkout -q FETCH_HEAD; then
        JUCE_ARGS=(-DJUCE_SOURCE_DIR="$JUCE_DIR")
    else
        echo "Shallow JUCE download failed; letting CMake fetch it instead."
        rm -rf "$JUCE_DIR"
    fi
fi
[ ${#JUCE_ARGS[@]} -gt 0 ] && echo "JUCE:            $JUCE_DIR"

# ---------------------------------------------------------------------------
step "Configuring (Release, $ARCHS, macOS $MIN_MACOS+)"
"$CMAKE" -S "$ROOT" -B "$BUILD_DIR" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_OSX_ARCHITECTURES="$ARCHS" \
    -DCMAKE_OSX_DEPLOYMENT_TARGET="$MIN_MACOS" \
    -DTRIAD_BUILD_TESTS=OFF \
    "${JUCE_ARGS[@]+"${JUCE_ARGS[@]}"}"

step "Building Triad, Triad Time and Triad Split (AU and VST3)"
"$CMAKE" --build "$BUILD_DIR" --config Release --target Triad_VST3 Triad_AU TriadTime_VST3 TriadTime_AU TriadSplit_VST3 TriadSplit_AU \
    --parallel "$(sysctl -n hw.ncpu)"

# ---------------------------------------------------------------------------
step "Preparing the plugin bundles"
VST3_BUNDLE="$BUILD_DIR/Triad_artefacts/Release/VST3/$PRODUCT.vst3"
AU_BUNDLE="$BUILD_DIR/Triad_artefacts/Release/AU/$PRODUCT.component"
PKG_WORK="$BUILD_DIR/pkg"
rm -rf "$PKG_WORK"
VST3_ROOT="$PKG_WORK/vst3-root"
AU_ROOT="$PKG_WORK/au-root"
mkdir -p "$VST3_ROOT/Library/Audio/Plug-Ins/VST3" "$AU_ROOT/Library/Audio/Plug-Ins/Components" \
         "$PKG_WORK/components" "$PKG_WORK/scripts-au" "$PKG_WORK/resources" "$OUT_DIR"

has_every_chip() { local a; for a in ${ARCHS//;/ }; do [[ " $(lipo -archs "$1") " == *" $a "* ]] || return 1; done; }   # binary
stage_bundle()   # source destination
{
    [ -d "$1" ] || fail "Expected build output is missing: $1"
    ditto --norsrc --noextattr --noqtn --noacl "$1" "$2"
    xattr -cr "$2" 2>/dev/null || true
    local binary="$2/Contents/MacOS/$PRODUCT"
    [ -f "$binary" ] || fail "Plugin binary missing: $binary"
    local archs; archs=$(lipo -archs "$binary")
    has_every_chip "$binary" || fail "$binary is not for $ARCHS (found: $archs)"
    # Remove local debug symbols from the shipped copy only (the build folder keeps the original).
    local before; before=$(stat -f %z "$binary")
    xcrun strip -x "$binary"
    echo "  $(basename "$2") binary: $((before / 1024)) KB -> $(( $(stat -f %z "$binary") / 1024 )) KB after strip"
    # The plug-in scanner helper (checks plug-ins in its own process, so a bad plug-in cannot crash the DAW).
    local helper="$2/Contents/Helpers/Triad Scanner"
    [ -x "$helper" ] || fail "Plug-in scanner helper missing: $helper"
    has_every_chip "$helper" || fail "$helper is not for $ARCHS"
    xcrun strip -x "$helper"
    echo "  Triad Scanner helper: $(( $(stat -f %z "$helper") / 1024 )) KB"
    # Local ad-hoc signature (no Developer ID). Apple Silicon requires every binary to be signed.
    codesign --force --deep --sign - "$2"
    codesign --verify --deep --strict "$2"
    echo "  $(basename "$2"): $archs, $(du -sh "$2" | awk '{print $1}'), ad-hoc signed, id $(/usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' "$2/Contents/Info.plist")"
}
stage_bundle "$VST3_BUNDLE" "$VST3_ROOT/Library/Audio/Plug-Ins/VST3/$PRODUCT.vst3"
stage_bundle "$AU_BUNDLE"   "$AU_ROOT/Library/Audio/Plug-Ins/Components/$PRODUCT.component"

# ---------------------------------------------------------------------------
step "Building the installer package"

# Never let Installer "relocate" the plugins to a copy it finds elsewhere (e.g. this build folder).
component_plist()   # root plist
{
    pkgbuild --analyze --root "$1" "$2" >/dev/null
    local i=0
    while /usr/libexec/PlistBuddy -c "Print :$i" "$2" >/dev/null 2>&1; do
        # Newer pkgbuild versions omit the key entirely, so (re)add it rather than edit it.
        /usr/libexec/PlistBuddy -c "Delete :$i:BundleIsRelocatable" "$2" >/dev/null 2>&1 || true
        /usr/libexec/PlistBuddy -c "Add :$i:BundleIsRelocatable bool false" "$2"
        i=$((i + 1))
    done
    [ "$i" -gt 0 ] || fail "pkgbuild found no bundle to describe in $1"
}
component_plist "$VST3_ROOT" "$PKG_WORK/vst3-components.plist"
component_plist "$AU_ROOT"   "$PKG_WORK/au-components.plist"

# Triad v32 replaces the earlier "Triad", "Triad v2" ... "Triad v31" bundles (same plug-in IDs): remove them first
# so a host never finds two copies of the same plug-in. Only bundles with Triad's identifier are touched.
mkdir -p "$PKG_WORK/scripts-vst3"
write_preinstall()   # script-dir old-bundle-paths-relative-to-volume...
{
    local dir="$1"; shift
    {
        echo '#!/bin/sh'
        for old in "$@"; do
            cat <<EOF
old="\${3%/}/$old"
id=\$(/usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' "\$old/Contents/Info.plist" 2>/dev/null)
if [ -d "\$old" ] && [ "\$id" = "audio.thomasross.triad" ]; then
    /bin/rm -rf "\$old"
fi
EOF
        done
        echo 'exit 0'
    } > "$dir/preinstall"
    chmod 755 "$dir/preinstall"
}
write_preinstall "$PKG_WORK/scripts-vst3" "Library/Audio/Plug-Ins/VST3/Triad.vst3" "Library/Audio/Plug-Ins/VST3/Triad v2.vst3" "Library/Audio/Plug-Ins/VST3/Triad v3.vst3" "Library/Audio/Plug-Ins/VST3/Triad v4.vst3" "Library/Audio/Plug-Ins/VST3/Triad v5.vst3" "Library/Audio/Plug-Ins/VST3/Triad v6.vst3" "Library/Audio/Plug-Ins/VST3/Triad v7.vst3" "Library/Audio/Plug-Ins/VST3/Triad v8.vst3" "Library/Audio/Plug-Ins/VST3/Triad v9.vst3" "Library/Audio/Plug-Ins/VST3/Triad v10.vst3" "Library/Audio/Plug-Ins/VST3/Triad v11.vst3" "Library/Audio/Plug-Ins/VST3/Triad v12.vst3" "Library/Audio/Plug-Ins/VST3/Triad v13.vst3" "Library/Audio/Plug-Ins/VST3/Triad v14.vst3" "Library/Audio/Plug-Ins/VST3/Triad v15.vst3" "Library/Audio/Plug-Ins/VST3/Triad v16.vst3" "Library/Audio/Plug-Ins/VST3/Triad v17.vst3" "Library/Audio/Plug-Ins/VST3/Triad v18.vst3" "Library/Audio/Plug-Ins/VST3/Triad v19.vst3" "Library/Audio/Plug-Ins/VST3/Triad v20.vst3" "Library/Audio/Plug-Ins/VST3/Triad v21.vst3" "Library/Audio/Plug-Ins/VST3/Triad v22.vst3" "Library/Audio/Plug-Ins/VST3/Triad v23.vst3" "Library/Audio/Plug-Ins/VST3/Triad v24.vst3" "Library/Audio/Plug-Ins/VST3/Triad v25.vst3" "Library/Audio/Plug-Ins/VST3/Triad v26.vst3" "Library/Audio/Plug-Ins/VST3/Triad v27.vst3" "Library/Audio/Plug-Ins/VST3/Triad v28.vst3" "Library/Audio/Plug-Ins/VST3/Triad v29.vst3" "Library/Audio/Plug-Ins/VST3/Triad v30.vst3" "Library/Audio/Plug-Ins/VST3/Triad v31.vst3"
write_preinstall "$PKG_WORK/scripts-au" "Library/Audio/Plug-Ins/Components/Triad.component" "Library/Audio/Plug-Ins/Components/Triad v2.component" "Library/Audio/Plug-Ins/Components/Triad v3.component" "Library/Audio/Plug-Ins/Components/Triad v4.component" "Library/Audio/Plug-Ins/Components/Triad v5.component" "Library/Audio/Plug-Ins/Components/Triad v6.component" "Library/Audio/Plug-Ins/Components/Triad v7.component" "Library/Audio/Plug-Ins/Components/Triad v8.component" "Library/Audio/Plug-Ins/Components/Triad v9.component" "Library/Audio/Plug-Ins/Components/Triad v10.component" "Library/Audio/Plug-Ins/Components/Triad v11.component" "Library/Audio/Plug-Ins/Components/Triad v12.component" "Library/Audio/Plug-Ins/Components/Triad v13.component" "Library/Audio/Plug-Ins/Components/Triad v14.component" "Library/Audio/Plug-Ins/Components/Triad v15.component" "Library/Audio/Plug-Ins/Components/Triad v16.component" "Library/Audio/Plug-Ins/Components/Triad v17.component" "Library/Audio/Plug-Ins/Components/Triad v18.component" "Library/Audio/Plug-Ins/Components/Triad v19.component" "Library/Audio/Plug-Ins/Components/Triad v20.component" "Library/Audio/Plug-Ins/Components/Triad v21.component" "Library/Audio/Plug-Ins/Components/Triad v22.component" "Library/Audio/Plug-Ins/Components/Triad v23.component" "Library/Audio/Plug-Ins/Components/Triad v24.component" "Library/Audio/Plug-Ins/Components/Triad v25.component" "Library/Audio/Plug-Ins/Components/Triad v26.component" "Library/Audio/Plug-Ins/Components/Triad v27.component" "Library/Audio/Plug-Ins/Components/Triad v28.component" "Library/Audio/Plug-Ins/Components/Triad v29.component" "Library/Audio/Plug-Ins/Components/Triad v30.component" "Library/Audio/Plug-Ins/Components/Triad v31.component"
cat > "$PKG_WORK/scripts-au/postinstall" <<'EOF'
#!/bin/sh
# Ask macOS to refresh its Audio Unit registry so hosts see Triad on their next scan.
/usr/bin/killall -9 AudioComponentRegistrar >/dev/null 2>&1 || true
exit 0
EOF
chmod 755 "$PKG_WORK/scripts-au/postinstall"

pkgbuild --quiet --root "$VST3_ROOT" --component-plist "$PKG_WORK/vst3-components.plist" \
    --scripts "$PKG_WORK/scripts-vst3" \
    --identifier audio.thomasross.triad.vst3 --version "$VERSION" --install-location / \
    "$PKG_WORK/components/Triad-VST3.pkg"
pkgbuild --quiet --root "$AU_ROOT" --component-plist "$PKG_WORK/au-components.plist" \
    --scripts "$PKG_WORK/scripts-au" \
    --identifier audio.thomasross.triad.au --version "$VERSION" --install-location / \
    "$PKG_WORK/components/Triad-AU.pkg"

# Triad Time and Triad Split (AU + VST3), in the same installer:
#   add_plugin <product> <cmake target> <bundle id>
add_plugin()
{
    local product="$1" target="$2" id="$3"
    local work="$BUILD_DIR/pkg-$target"
    rm -rf "$work"
    local vst3_root="$work/vst3-root" au_root="$work/au-root"
    mkdir -p "$vst3_root/Library/Audio/Plug-Ins/VST3" "$au_root/Library/Audio/Plug-Ins/Components" "$work/scripts-au"
    local source destination binary archs
    for pair in "VST3/$product.vst3:$vst3_root/Library/Audio/Plug-Ins/VST3/$product.vst3" \
                "AU/$product.component:$au_root/Library/Audio/Plug-Ins/Components/$product.component"; do
        source="$BUILD_DIR/${target}_artefacts/Release/${pair%%:*}"; destination="${pair#*:}"
        [ -d "$source" ] || fail "Expected build output is missing: $source"
        ditto --norsrc --noextattr --noqtn --noacl "$source" "$destination"
        xattr -cr "$destination" 2>/dev/null || true
        binary="$destination/Contents/MacOS/$product"
        [ -f "$binary" ] || fail "Plugin binary missing: $binary"
        archs=$(lipo -archs "$binary")
        has_every_chip "$binary" || fail "$binary is not for $ARCHS (found: $archs)"
        xcrun strip -x "$binary"
        codesign --force --deep --sign - "$destination"
        codesign --verify --deep --strict "$destination"
        echo "  $(basename "$destination"): $archs, $(du -sh "$destination" | awk '{print $1}'), ad-hoc signed, id $(/usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' "$destination/Contents/Info.plist")"
    done
    component_plist "$vst3_root" "$work/vst3-components.plist"
    component_plist "$au_root"   "$work/au-components.plist"
    cp "$PKG_WORK/scripts-au/postinstall" "$work/scripts-au/postinstall"
    pkgbuild --quiet --root "$vst3_root" --component-plist "$work/vst3-components.plist" \
        --identifier "$id.vst3" --version "$VERSION" --install-location / "$PKG_WORK/components/$target-VST3.pkg"
    pkgbuild --quiet --root "$au_root" --component-plist "$work/au-components.plist" --scripts "$work/scripts-au" \
        --identifier "$id.au" --version "$VERSION" --install-location / "$PKG_WORK/components/$target-AU.pkg"
}
add_plugin "$TIME_PRODUCT" TriadTime audio.thomasross.triadtime
add_plugin "$SPLIT_PRODUCT" TriadSplit audio.thomasross.triadsplit

cat > "$PKG_WORK/resources/welcome.html" <<EOF
<html><body style="font-family: -apple-system, Helvetica; font-size: 13px;">
<h2>$PRODUCT ($VERSION) by Thomas Ross</h2>
<p>This installs all three plug-ins, as Audio Unit and VST3:</p>
<ul>
<li><b>$PRODUCT</b>: split your sound into up to 10 bands, with a chain of effects on each</li>
<li><b>$TIME_PRODUCT</b>: a time and volume gate, for any track</li>
<li><b>$SPLIT_PRODUCT</b>: one band for each track or mixer insert</li>
</ul>
<p>Earlier versions are replaced; your projects, presets and settings stay.</p>
<p>$BUILT_FOR Quit your DAWs before installing.</p>
</body></html>
EOF
cat > "$PKG_WORK/resources/conclusion.html" <<EOF
<html><body style="font-family: -apple-system, Helvetica; font-size: 13px;">
<h2>$PRODUCT, $TIME_PRODUCT and $SPLIT_PRODUCT are installed</h2>
<p><b>Quit your DAW completely</b> if it is still open, then open it again: it keeps the old $TIME_PRODUCT and $SPLIT_PRODUCT in memory until then, and a rescan alone does not change that. $PRODUCT has a new name, so rescan plug-ins if you do not see it.</p>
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
    <volume-check>
        <allowed-os-versions><os-version min="$MIN_MACOS"/></allowed-os-versions>
    </volume-check>
    <choices-outline>
        <line choice="triad"/>
        <line choice="time"/>
        <line choice="split"/>
    </choices-outline>
    <choice id="triad" title="$PRODUCT" description="The multiband effects host (Audio Unit and VST3).">
        <pkg-ref id="audio.thomasross.triad.au"/>
        <pkg-ref id="audio.thomasross.triad.vst3"/>
    </choice>
    <choice id="time" title="$TIME_PRODUCT" description="The time and volume gate as a plug-in of its own (Audio Unit and VST3).">
        <pkg-ref id="audio.thomasross.triadtime.au"/>
        <pkg-ref id="audio.thomasross.triadtime.vst3"/>
    </choice>
    <choice id="split" title="$SPLIT_PRODUCT" description="One band for each track or mixer insert (Audio Unit and VST3).">
        <pkg-ref id="audio.thomasross.triadsplit.au"/>
        <pkg-ref id="audio.thomasross.triadsplit.vst3"/>
    </choice>
    <pkg-ref id="audio.thomasross.triad.au" version="$VERSION" onConclusion="none">Triad-AU.pkg</pkg-ref>
    <pkg-ref id="audio.thomasross.triad.vst3" version="$VERSION" onConclusion="none">Triad-VST3.pkg</pkg-ref>
    <pkg-ref id="audio.thomasross.triadtime.au" version="$VERSION" onConclusion="none">TriadTime-AU.pkg</pkg-ref>
    <pkg-ref id="audio.thomasross.triadtime.vst3" version="$VERSION" onConclusion="none">TriadTime-VST3.pkg</pkg-ref>
    <pkg-ref id="audio.thomasross.triadsplit.au" version="$VERSION" onConclusion="none">TriadSplit-AU.pkg</pkg-ref>
    <pkg-ref id="audio.thomasross.triadsplit.vst3" version="$VERSION" onConclusion="none">TriadSplit-VST3.pkg</pkg-ref>
</installer-gui-script>
EOF

rm -f "$PKG_PATH"
productbuild --quiet --distribution "$PKG_WORK/distribution.xml" \
    --package-path "$PKG_WORK/components" --resources "$PKG_WORK/resources" "$PKG_PATH"

# ---------------------------------------------------------------------------
step "Verifying the installer contents"
VERIFY="$PKG_WORK/verify"
rm -rf "$VERIFY"
pkgutil --expand-full "$PKG_PATH" "$VERIFY"
for entry in "Triad-VST3.pkg:Library/Audio/Plug-Ins/VST3/$PRODUCT.vst3" \
             "Triad-AU.pkg:Library/Audio/Plug-Ins/Components/$PRODUCT.component" \
             "TriadTime-VST3.pkg:Library/Audio/Plug-Ins/VST3/$TIME_PRODUCT.vst3" \
             "TriadTime-AU.pkg:Library/Audio/Plug-Ins/Components/$TIME_PRODUCT.component" \
             "TriadSplit-VST3.pkg:Library/Audio/Plug-Ins/VST3/$SPLIT_PRODUCT.vst3" \
             "TriadSplit-AU.pkg:Library/Audio/Plug-Ins/Components/$SPLIT_PRODUCT.component"; do
    component="${entry%%:*}"; relative="${entry#*:}"
    bundle="$VERIFY/$component/Payload/$relative"
    name="$(basename "${relative%.*}")"
    [ -f "$bundle/Contents/MacOS/$name" ] || fail "$component does not contain $relative"
    if [ "$name" = "$PRODUCT" ]; then
        [ -x "$bundle/Contents/Helpers/Triad Scanner" ] || fail "$component is missing the Triad Scanner helper"
        [ -x "$VERIFY/$component/Scripts/preinstall" ] || fail "$component is missing the step that removes the old Triad"
    fi
    codesign --verify --deep --strict "$bundle" || fail "Signature check failed inside $component"
    if grep -q "<relocate>" "$VERIFY/$component/PackageInfo" 2>/dev/null; then
        fail "$component is relocatable; Installer could put the plugin somewhere other than /Library"
    fi
    echo "  $component -> /$relative ($(lipo -archs "$bundle/Contents/MacOS/$name"), signature OK)"
done
{ installer -pkginfo -pkg "$PKG_PATH" 2>/dev/null || true; } | sed 's/^/  package: /'
pkg_bytes=$(stat -f %z "$PKG_PATH")
echo "  size: $((pkg_bytes / 1024)) KB   sha256: $(shasum -a 256 "$PKG_PATH" | awk '{print $1}')"
rm -rf "$VERIFY"

echo
echo "Installer ready:"
echo "  $PKG_PATH"
echo
echo "Double-click it to install Triad, Triad Time and Triad Split (AU and VST3) for all users (asks for your Mac password)."
echo "It is signed only locally, so share it with other Macs only for testing (see README)."
[ -n "${CI:-}" ] || open -R "$PKG_PATH" 2>/dev/null || true
