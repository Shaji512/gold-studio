#!/usr/bin/env python3
"""start.py - run this first, and only this. It checks the computer, installs the two Python packages, finds the engine and says what is left to do.

  python start.py          checks; installs only the Python packages in requirements.txt
  python start.py --all    also installs FFmpeg and the C++ compiler with winget (Windows, about 1 GB; ask the owner of the computer first)
"""
import os, shutil, subprocess, sys, zipfile
from pathlib import Path

REPO = Path(__file__).resolve().parent
sys.path.insert(0, str(REPO / "tools"))
import engine

WINGET = {"ffmpeg": ("Gyan.FFmpeg", "FFmpeg, writes the video"), "g++": ("BrechtSanders.WinLibs.POSIX.UCRT", "WinLibs GCC, compiles the scenes")}


def unpack_download():
    """The engine as the user got it: a zip in Downloads, Desktop or this folder. It is unpacked into this folder, which git ignores."""
    for place in (REPO, engine.downloads(), Path.home() / "Desktop"):
        for z in sorted(place.glob("*cartoon*shorts*.zip")) if place.is_dir() else []:
            try:
                with zipfile.ZipFile(z) as f:
                    root = next((n[:-len("scripts/short.py")] for n in f.namelist() if n.endswith("scripts/short.py")), None)
                    if root is None or root + "engine/src/kit.h" not in f.namelist():
                        continue
                    for n in f.namelist():
                        rest = n[len(root):]
                        if n.startswith(root) and rest and not n.endswith("/") and ".." not in Path(rest).parts and not Path(rest).is_absolute():
                            to = REPO / "cartoon-shorts" / rest
                            to.parent.mkdir(parents=True, exist_ok=True)
                            to.write_bytes(f.read(n))
                    print(f"  unpacked {z}")
                    return
            except (zipfile.BadZipFile, OSError):
                continue


def main():
    todo = []
    if sys.version_info < (3, 9):
        newer = shutil.which("py") and subprocess.run(["py", "-3", "-c", "import sys; sys.exit(sys.version_info < (3, 9))"], capture_output=True).returncode == 0
        sys.exit('"python" is too old here, but a newer one is installed. Write "py -3" instead of "python" in every command of this studio:\n  py -3 start.py' if newer
                 else "Python 3.9 or newer is needed: https://www.python.org/downloads/")
    print("1. Python packages")
    if subprocess.run([sys.executable, "-c", "import numpy, edge_tts"], capture_output=True).returncode:
        r = subprocess.run([sys.executable, "-m", "pip", "install", "-q", "-r", str(REPO / "requirements.txt")])
        if r.returncode:
            todo.append(f"\"{sys.executable}\" -m pip install -r requirements.txt   (it failed, read the message above)")
    print("2. Programs")
    for name, (package, what) in WINGET.items():
        if name == "g++" and shutil.which("clang++"):
            continue
        if not shutil.which(name) and "--all" in sys.argv and shutil.which("winget"):
            print(f"  installing {what} ...", flush=True)
            subprocess.run(["winget", "install", "--id", package, "-e", "--accept-source-agreements", "--accept-package-agreements"])
            engine.more_path()
        if not shutil.which(name):
            todo.append(f"winget install --id {package} -e      ({what})" if os.name == "nt" else f"install {name} with your package manager   ({what})")
    print("3. Engine")
    if not engine.look():
        unpack_download()
    if not engine.look():
        todo.append("THE ENGINE IS MISSING. Only the user can fix this: this repository may not contain it.\n"
                    "       The user gets their own copy of \"Cartoon Shorts\" from Caffeinated AI Studio (Skool) and saves cartoon-shorts.zip in Downloads.\n"
                    "       Then run start.py again, it finds the zip by itself. Elsewhere: python tools/ep.py engine \"<folder>\"\n"
                    "       AI: tell the user exactly this. Do not search for a copy, do not write a replacement.\n"
                    "       Meanwhile you can already write the story: ep.py new, ep.py voice and ep.py check work without the engine.")
    if todo:
        print("\nNOT READY. Still to do, then run start.py again:")
        for i, t in enumerate(todo, 1):
            print(f"  {i}. {t}")
        sys.exit(1)
    if subprocess.run([sys.executable, str(REPO / "tools" / "ep.py"), "doctor"]).returncode:
        sys.exit(1)
    print("\nREADY. AI: read AGENTS.md now, then make the film.")


if __name__ == "__main__":
    main()
