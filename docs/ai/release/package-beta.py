#!/usr/bin/env python3
"""Turn the game archives from `make release-package` into Open Shipyard release archives.

Keeps only the game program (no launcher, Commander or Mail), renames it, and adds
LICENSE and a short read-me. Run from anywhere in the checkout:

    python3 docs/ai/release/package-beta.py [--version 1.0.0-beta]
"""
import argparse
import hashlib
import io
import re
import subprocess
import sys
import tarfile
import time
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]

COMMON = """Open Shipyard {version}
An unofficial OpenShores offline spacecraft designer with AI integration. This is a beta.

It is not made, endorsed or supported by the OpenShores project or Hazeron Freehold LLC.
It is free of charge. See LICENSE for the terms of use and distribution.

Source: https://github.com/dualsingularity/openshores-offline-designer-ai-assist
Built from commit {commit}.

AI help: in the designer, open Help > Using the AI Helper...

Folders and settings use the OpenShores name, so they are shared with an installed
OpenShores. Keep a copy of designs you care about before importing AI changes.
"""

WINDOWS = """
Windows (64-bit)
  Extract the whole folder, then run OpenShipyard.exe.
"""

LINUX = """
Linux (x86-64)
  Built on Ubuntu 22.04. It uses your system libraries. On Ubuntu or Debian:
    sudo apt install libqt5widgets5 libqt5opengl5 libqt5network5 libqt5sql5 \\
        libopenal1 libsdl2-2.0-0 libgl1 libglu1-mesa
  Extract the archive, then run bin/OpenShipyard.
"""


def adapt(files, program, renamed, drop, readme):
    """files maps a path inside the game folder to (data, mode)."""
    if program not in files:
        sys.exit(f"error: {program} is not in the game archive")
    out = {k: v for k, v in files.items() if k not in drop and k != "md5sums"}
    out[renamed] = out.pop(program)
    out["LICENSE"] = ((ROOT / "LICENSE").read_bytes(), 0o644)
    out["READ-ME-FIRST.txt"] = (readme.encode(), 0o644)
    sums = "".join(f"{hashlib.md5(out[k][0]).hexdigest()}  ./{k}\n" for k in sorted(out))
    out["md5sums"] = (sums.encode(), 0o644)
    return out


def windows(source, target, folder, readme):
    with zipfile.ZipFile(source) as z:
        files = {i.filename.split("/", 1)[1]: (z.read(i), 0o644)
                 for i in z.infolist() if not i.is_dir()}
    if "\r" not in readme:
        readme = readme.replace("\n", "\r\n")
    files = adapt(files, "OpenShores.exe", "OpenShipyard.exe",
                  {"OpenShores Commander.exe", "OpenShores Mail.exe"}, readme)
    with zipfile.ZipFile(target, "w", zipfile.ZIP_DEFLATED) as z:
        for name in sorted(files):
            info = zipfile.ZipInfo(f"{folder}/{name}", time.localtime()[:6])
            info.external_attr = 0o100644 << 16
            z.writestr(info, files[name][0], zipfile.ZIP_DEFLATED)


def linux(source, target, folder, readme):
    files, links = {}, []
    with tarfile.open(source) as t:
        for m in t.getmembers():
            if m.isfile():
                files[m.name.split("/", 1)[1]] = (t.extractfile(m).read(), m.mode)
            elif not m.isdir():
                links.append(m.name)
    if links:
        sys.exit(f"error: unexpected links in {source}: {links[:3]}")
    files = adapt(files, "bin/OpenShores", "bin/OpenShipyard",
                  {"bin/OpenShoresCommander", "bin/OpenShoresMail"}, readme)
    with tarfile.open(target, "w:gz") as t:
        for name in sorted(files):
            data, mode = files[name]
            info = tarfile.TarInfo(f"{folder}/{name}")
            info.size, info.mode = len(data), mode
            t.addfile(info, io.BytesIO(data))


def git(*args):
    return subprocess.run(["git", "-C", str(ROOT), *args], check=True,
                          capture_output=True, text=True).stdout.strip()


def main():
    p = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    p.add_argument("--version", default="1.0.0-beta")
    p.add_argument("--packages", type=Path, default=ROOT / "build" / "packages")
    a = p.parse_args()
    if not re.fullmatch(r"[0-9A-Za-z.-]+", a.version):
        sys.exit("error: version may use only letters, digits, dots and hyphens")
    inputs = [(a.packages / "soh-win64.zip", windows, WINDOWS, "win64", "zip"),
              (a.packages / "soh-linux-x64.tar.gz", linux, LINUX, "linux-x64", "tar.gz")]
    for source, *_ in inputs:
        if not source.is_file():
            sys.exit(f"error: {source} is missing; run make release-package first")
    commit = git("rev-parse", "--short", "HEAD")
    if git("status", "--porcelain", "--untracked-files=no"):
        commit += " with local changes"
    out = a.packages / "open-shipyard"
    out.mkdir(exist_ok=True)
    sums = []
    for source, make, notes, platform, ext in inputs:
        folder = f"OpenShipyard-{a.version}-{platform}"
        target = out / f"{folder}.{ext}"
        make(source, target, folder, COMMON.format(version=a.version, commit=commit) + notes)
        sums.append(f"{hashlib.sha256(target.read_bytes()).hexdigest()}  {target.name}\n")
        print(target)
    (out / f"OpenShipyard-{a.version}.sha256").write_text("".join(sums))


if __name__ == "__main__":
    main()
