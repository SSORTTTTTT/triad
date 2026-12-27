#!/usr/bin/env python3
"""Makes latest.json, the one small file Triad's updater reads (Source/Updater.h), from the installers themselves.

  python3 latest.py <version> <"a few words, 34 letters at most"> <out folder> <installer> ... [--presets <id> <count> <"name"> <needs version> <zip>] ...

Which computer an installer is for comes from its name: ...AppleSilicon.pkg, ...Intel-and-AppleSilicon.pkg, ...Windows-x64-Setup.exe. The installers and latest.json
are copied into the out folder; that folder is what goes onto the branch "incoming" of the downloads page, whose own workflow (publish.yml here) makes the release."""
import hashlib, json, os, shutil, sys
HOME = "https://github.com/SSORTTTTTT/triad-downloads/releases/download/"


def about(path, url):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for piece in iter(lambda: f.read(1 << 20), b""):
            h.update(piece)
    return {"url": url, "sha256": h.hexdigest(), "size": os.path.getsize(path)}


def platform_of(name):
    if name.endswith("-macOS-Intel-and-AppleSilicon.pkg"): return "mac-both"
    if name.endswith("-macOS-AppleSilicon.pkg"): return "mac-arm"
    if name.endswith("-Windows-x64-Setup.exe"): return "windows"
    sys.exit("Which computer is this for? " + name)


def main(a):
    if len(a) < 4: sys.exit(__doc__)
    version, words, out, rest = a[0], a[1], a[2], a[3:]
    tag = "v" + version
    if len(words) > 34: sys.exit("At most 34 letters: " + words)
    if len(version.split(".")) != 3 or not version.replace(".", "").isdigit(): sys.exit("A version like 0.27.0")
    os.makedirs(out, exist_ok=True)
    files, packs = {}, []
    while rest:
        if rest[0] == "--presets":
            pid, count, name, needs, path = rest[1:6]
            rest = rest[6:]
            if not all(c.islower() or c.isdigit() or c == "-" for c in pid): sys.exit("Small letters, digits and - only: " + pid)
            file = pid + ".zip"
            shutil.copyfile(path, os.path.join(out, file))
            packs.append({"id": pid, "name": name, "count": int(count), "needs": needs, "inside": "", "file": about(path, HOME + tag + "/" + file)})
            continue
        path = rest.pop(0)
        name = os.path.basename(path)
        where = platform_of(name)
        if version not in name: sys.exit(f"{name} is not {version}")
        if where in files: sys.exit("Two for " + where)
        shutil.copyfile(path, os.path.join(out, name))
        files[where] = about(path, HOME + tag + "/" + name)
    missing = {"mac-arm", "mac-both", "windows"} - set(files)
    if missing: print("No installer for:", ", ".join(sorted(missing)), "(nobody there is offered this version)")
    latest = {"triad": {"version": version, "name": "Triad v" + version.split(".")[1], "words": words, "files": files}, "presets": packs}
    with open(os.path.join(out, "latest.json"), "w") as f:
        json.dump(latest, f, indent=1)
    print(json.dumps(latest, indent=1))


if __name__ == "__main__":
    main(sys.argv[1:])
