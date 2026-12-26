"""Build the release zip, laid out so a player unzips it into the game folder. Publishes nothing.

    python tools/make_release.py <version> [<the version the helper says>]

Give the second one when only the package changed and the helper is an earlier release's.
"""
import hashlib
import os
import sys
import zipfile

import vortex_override

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MOD = "End/Binaries/Win64/ue4ss/Mods/OGSummoningMechanics/"


def read(path):
    with open(os.path.join(ROOT, *path.split("/")), "rb") as f:
        return f.read()


def crlf(data):
    return data.replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")


def main(version, helper=None):
    dll = read("build/native/Release/OGSummoningMechanics.dll")
    if (helper or version).encode() + b"\0" not in dll:
        sys.exit("the helper says another version: build it again")
    files = {MOD + "enabled.txt": b"", MOD + "Scripts/OGSummoningMechanics.dll": dll}
    for name in ("OGSummoningMechanics.ini", "reFramework.json", "Scripts/main.lua", "Scripts/settings_window.lua", "Scripts/game_lang.lua"):
        files[MOD + name] = crlf(read("package/" + MOD + name))
    for source, name in (("docs/GUIDE.md", "README.txt"), ("LICENSE", "LICENSE.txt"), ("CHANGELOG.md", "CHANGELOG.txt")):
        files[MOD + name] = b"\xef\xbb\xbf" + crlf(read(source))
    out = os.path.join(ROOT, "build", "release", "OGSummoningMechanicsRemake-v%s.zip" % version)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
        for name, data in files.items():
            z.writestr(zipfile.ZipInfo(name, (2026, 12, 24, 0, 0, 0)), data, zipfile.ZIP_DEFLATED)
        z.writestr(zipfile.ZipInfo(vortex_override.NAME, (2026, 12, 24, 0, 0, 0)), vortex_override.instructions(list(files)), zipfile.ZIP_DEFLATED)
    with open(out, "rb") as f:
        print(out, os.path.getsize(out), hashlib.sha256(f.read()).hexdigest())
    for name, data in files.items():
        print("%8d  %s" % (len(data), name))


if __name__ == "__main__":
    if len(sys.argv) not in (2, 3):
        sys.exit(__doc__)
    main(*sys.argv[1:])
