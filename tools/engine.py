"""engine.py - the bridge to YOUR copy of the Cartoon Shorts engine (Caffeinated AI Studio). This repository holds no part of it.

It finds the engine, reads which names and features that copy has, writes gold_engine.h for the scene, and runs the engine's own
scripts/short.py at 60 pictures a second. Nothing inside the engine folder is changed, apart from the build folder the engine makes itself.
"""
import json, os, re, sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
SAVED = REPO / "engine-path.json"          # in .gitignore
FACES = {   # names of richer engines -> the nearest face every copy has
    "scheming": "mean", "mindBlown": "shock", "deadInside": "deadpan", "rageMax": "angry", "smugMax": "smug", "crying": "sad", "hyped": "laugh", "facepalmFace": "wince", "berserk": "terror", "zen": "asleep",
    "starStruck": "surprised", "loveStruck": "happy", "knockedOut": "dazed", "dizzySpiral": "dazed", "moneyHungry": "grin", "blushShy": "content", "gloomDepressed": "sad", "veinFury": "angry", "uglyCry": "sad", "evilLaugh": "laugh",
    "shockJawDrop": "shock", "pokerFace": "deadpan", "sideEye": "suspicious", "sarcastic": "smug", "puppyEyes": "sad", "coffeeZombie": "tired", "brainFreeze": "dazed", "smugGrin": "grin", "villainPlot": "mean", "panicSweat": "panic", "chefKiss": "wink", "godAwakened": "stern"}
POSES = {"crossed": "hipsHands", "facepalm": "think", "victory": "armsUp", "typingFury": "holdPhone", "headbang": "wobbly", "laughHard": "wobbly", "levitate": "star", "beg": "slump", "flex": "hipsHands", "mindBlownPose": "armsUp"}
PEOPLE = {"ken": "leo", "ton": "leo", "som": "ivy", "mali": "ivy", "fah": "ivy", "yai": "ivy", "delta": "ivy", "boss": "max", "rock": "max", "dr": "gus", "kong": "gus"}


def more_path():
    """Programs that winget has just installed are on the PATH of new terminals only: add their folders here."""
    base = Path(os.path.expandvars(r"%LOCALAPPDATA%\Microsoft\WinGet"))
    if os.name == "nt" and base.is_dir():
        found = [base / "Links", *base.glob("Packages/BrechtSanders.WinLibs*/mingw64/bin"), *base.glob("Packages/Gyan.FFmpeg*/*/bin")]
        have = os.environ["PATH"].split(os.pathsep)
        os.environ["PATH"] = os.pathsep.join(have + [str(f) for f in found if f.is_dir() and str(f) not in have])


more_path()


def downloads():
    """The Downloads folder, also when the user moved it to another drive."""
    try:
        import winreg
        with winreg.OpenKey(winreg.HKEY_CURRENT_USER, r"Software\Microsoft\Windows\CurrentVersion\Explorer\User Shell Folders") as k:
            return Path(os.path.expandvars(winreg.QueryValueEx(k, "{374DE290-123F-4565-9164-39C4925E467B}")[0]))
    except (ImportError, OSError):
        return Path.home() / "Downloads"


def good(p):
    return p and (Path(p) / "scripts" / "short.py").is_file() and (Path(p) / "engine" / "src" / "kit.h").is_file()


def look():
    saved = json.loads(SAVED.read_text(encoding="utf-8"))["path"] if SAVED.exists() else None
    home, down = Path.home(), downloads()
    for p in (os.environ.get("GOLD_ENGINE"), saved, REPO / "cartoon-shorts", REPO.parent / "cartoon-shorts", home / ".claude" / "skills" / "cartoon-shorts", down / "cartoon-shorts", down / "cartoon-shorts" / "cartoon-shorts", home / "Desktop" / "cartoon-shorts"):
        if good(p):
            return Path(p).resolve()


def find():
    return look() or sys.exit("\nSTOP: the engine is not here yet. Run: python start.py   It says what the user has to do.\n")


def names(root):
    """What this copy can draw, read from its own sources."""
    src = root / "engine" / "src"
    kit = {f: (src / "kit" / f).read_text(encoding="utf-8", errors="replace") for f in ("people_cast.cpp", "people_face.cpp", "people_poses.cpp")}
    scene = (src / "rk" / "scene.h").read_text(encoding="utf-8", errors="replace")
    has = lambda text, n: re.search(rf'"{n}"', text) is not None
    return dict(people={n for n in ["gus", "ivy", "leo", "max", *PEOPLE] if has(kit["people_cast.cpp"], n)}, faces={n for n in FACES if has(kit["people_face.cpp"], n)}, poses={n for n in POSES if has(kit["people_poses.cpp"], n)},
                pool="struct Pool" in scene, cine="struct Cine" in scene)


def header(root):
    k = names(root)
    table = lambda name, m, have: f"  inline std::string {name}(const std::string& n) {{ static const std::map<std::string, std::string> M{{" + ", ".join(f'{{"{a}", "{b}"}}' for a, b in m.items() if a not in have) + "}; auto i = M.find(n); return i == M.end() ? n : i->second; }\n"
    return ("// Written by ep.py. What your copy of the engine can do; a name it does not have is drawn as the nearest one.\n#pragma once\n#include <map>\n#include <string>\n"
            f"#define GOLD_POOL {int(k['pool'])}\n#define GOLD_CINE {int(k['cine'])}\nnamespace gold_engine {{\n" + table("person", PEOPLE, k["people"]) + table("face", FACES, k["faces"]) + table("pose", POSES, k["poses"]) + "}\n")


def main(args):
    """Runs the engine's own short.py in this process, at 60 pictures a second."""
    root = find()
    sys.path.insert(0, str(root / "scripts"))
    sys.dont_write_bytecode = True
    import short
    short.FPS = 60
    if "-static" in short.LIBS and "-Wl,--no-insert-timestamp" not in short.LIBS:
        short.LIBS = short.LIBS + ["-Wl,--no-insert-timestamp"]     # the same scene gives the same program, so unchanged shots are kept
    call = short.Scene.call
    short.Scene.call = lambda self, a, quiet=False: call(self, [*a, "--fps", "60"] if a[0] == "video" and "--fps" not in a else a, quiet)
    sys.argv = ["short.py", *args]
    short.main()


if __name__ == "__main__":
    main(sys.argv[1:])
