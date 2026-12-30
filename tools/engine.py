"""engine.py - compiles the studio's own engine and a scene, and turns the pictures into contact sheets and films.

  engine.names()                    the figures, faces and poses the engine can draw, read from engine/figures.cpp
  engine.sheet(cpp, ...)            stills with their time -> out/<scene>/stills/sheet_<shot or film>.jpg
  engine.film(cpp, half, ...)       every shot -> out/<scene>/<scene>.mp4 (or _preview.mp4). A shot whose words, code and length did not change is kept.
"""
import hashlib, os, re, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
SRC, BUILD = REPO / "engine", REPO / "engine" / "build"          # build/ is in .gitignore
FLAGS = ["-std=c++20", "-O2", "-I", str(SRC)]
LIBS = ["-lopengl32", "-lgdi32", "-luser32", "-static", "-Wl,--no-insert-timestamp"]


def more_path():
    """Programs that winget has just installed are on the PATH of new terminals only: add their folders here."""
    base = Path(os.path.expandvars(r"%LOCALAPPDATA%\Microsoft\WinGet"))
    if os.name == "nt" and base.is_dir():
        found = [base / "Links", *base.glob("Packages/BrechtSanders.WinLibs*/mingw64/bin"), *base.glob("Packages/Gyan.FFmpeg*/*/bin")]
        have = os.environ["PATH"].split(os.pathsep)
        os.environ["PATH"] = os.pathsep.join(have + [str(f) for f in found if f.is_dir() and str(f) not in have])


more_path()


def names():
    text = (SRC / "figures.cpp").read_text(encoding="utf-8")
    part = lambda a: re.findall(r'\{"(\w+)",\s+\{|\{"(\w+)", \{', text[text.index(a):text.index("};\n", text.index(a))])
    return {k: {a or b for a, b in part(start)} for k, start in (("people", " CAST{"), ("faces", " FACES{"), ("poses", " POSES{"))}


def digest(*parts):
    h = hashlib.sha256()
    for p in parts:
        h.update(p.read_bytes() if isinstance(p, Path) else str(p).encode())
        h.update(b"\0")
    return h.hexdigest()[:16]


def compiler():
    return shutil.which("g++") or sys.exit("\nSTOP: there is no C++ compiler. Run: python start.py\n")


def run(cmd, what):
    r = subprocess.run([str(c) for c in cmd], capture_output=True, text=True, encoding="utf-8", errors="replace")
    if r.returncode:
        lines = [l for l in r.stderr.splitlines() if "error" in l or "undefined" in l] or r.stderr.splitlines()[-12:]
        sys.exit(f"\nSTOP: {what} did not work:\n" + "\n".join(lines[:12]) + "\n")


def build(cpp):
    """-> the program of this scene. The engine is compiled once, the scene when it or a header next to it changed."""
    gpp, kit = compiler(), SRC / "kit.h"
    BUILD.mkdir(exist_ok=True)
    jobs, objs = [], []
    for c in sorted(SRC.glob("*.cpp")):
        o = BUILD / f"{c.stem}_{digest(c, kit, SRC / 'shaders.h', *FLAGS)}.o"
        objs.append(o)
        if not o.exists():
            jobs.append((c, o, "the engine"))
    headers = sorted(cpp.parent.glob("*.h"))
    out = cpp.parent / "out" / cpp.stem / "build"
    out.mkdir(parents=True, exist_ok=True)
    scene = out / f"scene_{digest(cpp, kit, *headers)}.o"
    if not scene.exists():
        for old in out.glob("scene_*.o"):
            old.unlink()
        jobs.append((cpp, scene, cpp.name))

    def one(j):
        tmp = j[1].with_suffix(".tmp")
        run([gpp, *FLAGS, *(["-O1"] if j[0] == cpp else []), "-c", j[0], "-o", tmp], j[2])
        tmp.replace(j[1])
    if jobs:
        print(f"  compiling {', '.join(dict.fromkeys(j[2] for j in jobs))} ...", flush=True)
        with ThreadPoolExecutor(4) as pool:
            list(pool.map(one, jobs))
    exe = out / f"{cpp.stem}_{digest(scene.name, *[o.name for o in objs])}.exe"
    if not exe.exists():
        for old in out.glob("*.exe"):
            old.unlink()
        run([gpp, "-o", exe, "-x", "none", scene, *objs, *LIBS], "linking")
    return exe


def env(timing):
    return dict(os.environ, **({"RK_TIMING": str(timing.resolve())} if timing and timing.exists() else {}))


def shots(exe, timing):
    r = subprocess.run([str(exe), "list"], capture_output=True, text=True, env=env(timing))
    if r.returncode:
        sys.exit(r.stderr)
    return [(a, float(b)) for a, b in (l.split() for l in r.stdout.splitlines())]


def pipe(draw, ff, timing, where=None):
    """The scene program draws, ffmpeg writes."""
    p = subprocess.Popen([str(c) for c in draw], stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=env(timing))
    q = subprocess.Popen(["ffmpeg", "-v", "error", "-y", *map(str, ff)], stdin=p.stdout, stderr=subprocess.PIPE, cwd=where)
    p.stdout.close()
    bad = q.communicate()[1].decode(errors="replace")
    said = p.stderr.read().decode(errors="replace")
    if p.wait() or q.returncode:
        raise RuntimeError(said.strip() or bad.strip() or "drawing stopped")


def raw(w, h, fps):
    return ["-f", "rawvideo", "-pix_fmt", "rgba", "-s", f"{w}x{h}", "-r", fps, "-i", "-"]


def sheet(cpp, timing=None, every=0.9, cols=9, width=216, shot=None):
    exe = build(cpp)
    todo = [(i, k * every if k * every < n - 0.05 else n - 0.03) for i, n in shots(exe, timing) if shot in (None, i) for k in range(int((n - 0.05) / every) + 2)]
    todo = list(dict.fromkeys(todo))
    if not todo:
        sys.exit(f"\nSTOP: there is no shot {shot}\n")
    stills = cpp.parent / "out" / cpp.stem / "stills"
    stills.mkdir(parents=True, exist_ok=True)
    out, high = stills / f"sheet_{shot or 'film'}.jpg", width * 16 // 9 // 2 * 2
    stamp = lambda s: f"0:{s // 60:02d}:{s % 60:02d}.00"
    (stills / "labels.ass").write_text("[Script Info]\nPlayResX: %d\nPlayResY: %d\n[V4+ Styles]\nFormat: Name, Fontname, Fontsize, PrimaryColour, Alignment, MarginL, MarginR, MarginV\nStyle: a,Consolas,16,&HFFFFFF,7,3,0,1\n[Events]\nFormat: Start, End, Style, Text\n" % (width, high + 20)
                                       + "".join(f"Dialogue: {stamp(k)},{stamp(k + 1)},a,{i.upper()} {t:.2f}\n" for k, (i, t) in enumerate(todo)), encoding="utf-8")
    vf = f"scale={width}:{high}:flags=lanczos,pad={width}:{high + 20}:0:20:0x15181c,ass=labels.ass,tile={cols}x{-(-len(todo) // cols)}:padding=6:color=0x15181c"
    try:
        pipe([exe, "stills", 540, 960, *[x for i, t in todo for x in (i, f"{t:.3f}")]], [*raw(540, 960, 1), "-frames:v", 1, "-vf", vf, "-q:v", 2, "-update", 1, out.name], timing, stills)
    except RuntimeError as e:
        sys.exit(str(e))
    print(f"  {len(todo)} pictures: {out.as_posix()}")


def own_text(cpp, sid):
    """All that can change this shot: the scene and its headers without the code and the clock of the other shots."""
    parts = []
    for f in (cpp, *sorted(cpp.parent.glob("*.h"))):
        t = f.read_text(encoding="utf-8")
        if f == cpp:
            fn = dict(re.findall(r'\{\s*"(\w+)"\s*,[^,{}]+,\s*(\w+)', t[t.find("joinShots"):]))
            others = set(fn.values()) - {fn.get(sid)}
            t = re.sub(r"^WorldP (\w+)\(\) \{(?:[^\n]*\}|.*?^\})\n", lambda m: "" if m[1] in others else m[0], t[:t.find("RK_SCENE")], flags=re.M | re.S)
        elif f.name == "clock.h":
            t = re.sub(r"^namespace clk::(\w+) \{.*?^\}\n?", lambda m: m[0] if m[1] == sid else "", t, flags=re.M | re.S)
        parts.append(t)
    return "\0".join(parts)


def film(cpp, timing=None, half=False):
    exe, (w, h, fps) = build(cpp), (540, 960, 30) if half else (1080, 1920, 60)
    base = cpp.parent / "out" / cpp.stem
    keep = base / ("shots_half" if half else "shots")
    keep.mkdir(parents=True, exist_ok=True)
    same = digest(*[SRC / f for f in ("kit.h", "shaders.h", "core.cpp", "render.cpp", "figures.cpp")], *sorted((cpp.parent / "signs").glob("*.rgba")))
    todo, files = [], []
    for i, n in shots(exe, timing):
        f = keep / f"{i}_{digest(same, own_text(cpp, i), n)}.mp4"
        files.append(f)
        if not f.exists():
            todo.append((i, n, f))
    print(f"  {len(files)} shots, {len(todo)} to draw", flush=True)

    def one(job):
        i, n, f = job
        tmp = f.with_name(f"tmp_{i}.mp4")
        pipe([exe, "frames", w, h, fps, i], [*raw(w, h, fps), "-c:v", "libx264", "-preset", "veryfast", "-crf", "15", "-pix_fmt", "yuv420p", "-video_track_timescale", "15360", tmp], timing)
        tmp.replace(f)
        print(f"  drawn {i} ({n:.2f} s)", flush=True)
    try:
        with ThreadPoolExecutor(1 if half else 2) as pool:           # two at a time keep the card and the processor busy
            list(pool.map(one, sorted(todo, key=lambda j: -j[1])))
    except RuntimeError as e:
        sys.exit(str(e))
    for old in keep.glob("*.mp4"):
        if old not in files:
            old.unlink()
    out = base / f"{cpp.stem}{'_preview' if half else ''}.mp4"
    (keep / "list.txt").write_text("".join(f"file '{f.name}'\n" for f in files), encoding="utf-8")
    r = subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "concat", "-i", "list.txt", "-c", "copy", "-movflags", "+faststart", str(out.resolve())], cwd=keep, capture_output=True, text=True, errors="replace")
    if r.returncode:
        sys.exit("\nSTOP: " + r.stderr)
    print(f"  film: {out.as_posix()}")


if __name__ == "__main__":     # self-check: the engine compiles and every table can be read
    n = names()
    assert len(n["people"]) == 15 and len(n["faces"]) == 58 and len(n["poses"]) == 32, {k: len(v) for k, v in n.items()}
    text = 'WorldP aShot() {\n  1;\n}\nWorldP bShot() { 2; }\nRK_SCENE(x) { return joinShots({{"a", 3, aShot}, {"b", 3, bShot}}); }'
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        c = Path(d) / "x.cpp"
        c.write_text(text, encoding="utf-8")
        assert "1;" in own_text(c, "a") and "2;" not in own_text(c, "a")
    print("engine.py ok:", ", ".join(f"{len(v)} {k}" for k, v in n.items()))
