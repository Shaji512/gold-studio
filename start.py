#!/usr/bin/env python3
"""start.py - run this first, and only this. It checks the computer, installs the two Python packages and says what is left to do.

  python start.py          checks; installs only the Python packages in requirements.txt
  python start.py --all    also installs FFmpeg and the C++ compiler with winget (Windows, about 1 GB; ask the owner of the computer first)
"""
import os, shutil, subprocess, sys
from pathlib import Path

REPO = Path(__file__).resolve().parent
sys.path.insert(0, str(REPO / "tools"))
import engine

WINGET = {"ffmpeg": ("Gyan.FFmpeg", "FFmpeg, writes the video"), "g++": ("BrechtSanders.WinLibs.POSIX.UCRT", "WinLibs GCC, compiles the scenes")}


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
        if not shutil.which(name) and "--all" in sys.argv and shutil.which("winget"):
            print(f"  installing {what} ...", flush=True)
            subprocess.run(["winget", "install", "--id", package, "-e", "--accept-source-agreements", "--accept-package-agreements"])
            engine.more_path()
        if not shutil.which(name):
            todo.append(f"winget install --id {package} -e      ({what})" if os.name == "nt" else f"install {name} with your package manager   ({what})")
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
