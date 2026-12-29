#!/usr/bin/env python3
"""Makes latest.json for a new Sound Stitch from its three installers, as the plug-in reads it (Source/NewVersion.cpp).

    python3 latest.py <folder with the installers> "What is new" [-o latest.json]

The folder holds Sound-Stitch-V<n>-macOS-AppleSilicon.pkg, ...-macOS-Intel-and-AppleSilicon.pkg and ...-Windows-x64-Setup.exe, all of the same V.
A version he tries out first (V17.0.1, his wish of 29 Dec): --test, and only the installer for Apple chips is needed; it goes to the release "sound-stitch-test", which only a Sound Stitch with "Test versions" on reads.
To publish: push the installers and latest.json to the branch "incoming-sound-stitch" of SSORTTTTTT/triad-downloads (not "incoming": that is Triad's)."""
import argparse, hashlib, json, pathlib, re, sys
PAGE = "https://github.com/SSORTTTTTT/triad-downloads/releases/download/sound-stitch-v{version}/"
KINDS = {"mac-arm": r"Sound-Stitch-V(\d+(?:\.\d+)*)-macOS-AppleSilicon\.pkg", "mac-both": r"Sound-Stitch-V(\d+(?:\.\d+)*)-macOS-Intel-and-AppleSilicon\.pkg", "windows": r"Sound-Stitch-V(\d+(?:\.\d+)*)-Windows-x64-Setup\.exe"}
def make(folder, words, test=False):
    words = words.strip()
    if not 0 < len(words) <= 34: sys.exit(f"What is new: 1 to 34 letters, this is {len(words)}")
    found = {}
    for kind, pattern in KINDS.items():
        if test and kind != "mac-arm": continue
        here = [(f, re.fullmatch(pattern, f.name)) for f in sorted(pathlib.Path(folder).iterdir())]; here = [(f, m[1]) for f, m in here if m]
        if len(here) != 1: sys.exit(f"{kind}: {len(here)} installers in {folder}, not one")
        found[kind] = here[0]
    names = {v for _, v in found.values()}
    if len(names) != 1: sys.exit(f"Installers of different versions: {sorted(names)}")
    short = names.pop(); version = ".".join((short.split(".") + ["0", "0"])[:3]); files = {}
    for kind, (f, _) in found.items():
        data = f.read_bytes(); ok = data[:4] == b"xar!" if f.suffix == ".pkg" else data[:2] == b"MZ"
        if not ok: sys.exit(f"{f.name} is not an installer")
        files[kind] = {"url": PAGE.format(version=version) + f.name, "sha256": hashlib.sha256(data).hexdigest(), "size": len(data)}
    return {"soundstitch": {"version": version, "name": f"Sound Stitch V{short}", "words": words, "files": files}, "presets": [], **({"test": True} if test else {})}
if __name__ == "__main__":
    a = argparse.ArgumentParser(); a.add_argument("folder"); a.add_argument("words"); a.add_argument("-o", "--out", default="latest.json"); a.add_argument("--test", action="store_true"); o = a.parse_args()
    news = make(o.folder, o.words, o.test); pathlib.Path(o.out).write_text(json.dumps(news, indent=1) + "\n"); print(pathlib.Path(o.out).read_text())
