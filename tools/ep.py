#!/usr/bin/env python3
"""ep.py - one episode, a handful of commands. Everything about an episode lives in two files: episode.json (words, cuts, sounds) and <scene>.cpp (pictures).

  doctor                is everything here? prints what to install (run this first)
  engine <folder>       tells the studio where your own copy of the engine lies
  new <slug>            folder with a small working film to change
  example <name>        makes one of the examples: starter-mynah, floating-market, places
  voices <language>     lists free voices, for example: voices en-US
  voice <slug>          speech at 1.00x -> voice.wav, words.json, clock.h, timing file, signs
  check <slug>          finds mistakes before anything is compiled
  look <slug> [--shot]  contact sheet: open the printed jpg and look at it
  skill                 copies skill/SKILL.md to every AI program on this PC
  score <slug>          the craft of the cut in points out of 100, with the fix for every lost point
  draft <slug>          check + score + film --half + beauty + look: run this after every change
  finish <slug>         film + beauty + sound + proof: run this once, at the end
  film <slug>           renders 1080x1920 at 60 fps (unchanged shots are kept)
  beauty <slug>         measures light, colour, motion of every shot and names the line that fixes it
  sound <slug>          sounds, music, -14 LUFS, captions, final mp4
  proof <slug>          measures the final mp4 and makes picture sheets of every caption

<slug> is a folder name under episodes/ or a path. Guide: AGENTS.md
"""
import argparse, asyncio, json, os, re, shutil, struct, subprocess, sys, wave
from concurrent.futures import ThreadPoolExecutor
from difflib import SequenceMatcher
from pathlib import Path

try:
    import numpy as np
except ImportError:
    sys.exit("The Python packages are missing. Run: python start.py")

for s in (sys.stdout, sys.stderr):
    s.reconfigure(encoding="utf-8", errors="replace")
STUDIO = ROOT = Path(__file__).resolve().parents[1]
FF, PROBE = shutil.which("ffmpeg") or "ffmpeg", shutil.which("ffprobe") or "ffprobe"
SR, FPS = 48000, 60
WINFONTS = Path(os.environ.get("WINDIR", r"C:\Windows")) / "Fonts"
THAI = all((WINFONTS / f).exists() for f in ("leelawad.ttf", "leelawdb.ttf"))   # Leelawadee also writes Thai; Arial is the reserve for other languages
FONT, FONTS = ("Leelawadee", [WINFONTS / "leelawad.ttf", WINFONTS / "leelawdb.ttf"]) if THAI else ("Arial", [WINFONTS / "arial.ttf", WINFONTS / "arialbd.ttf"])   # copied from your Windows, not part of this repository
sys.path.insert(0, str(STUDIO / "tools"))
import build, engine, sounds
PLACES, LIGHTS = build.PLACES, build.LIGHTS


def stop(msg):
    sys.exit("\nSTOP: " + msg + "\n")


def folder(slug):
    p = Path(slug)
    p = p if p.is_dir() else ROOT / "episodes" / slug
    if not (p / "episode.json").exists():
        stop(f"no episode.json in {p}. Make an episode with: ep.py new <slug>")
    os.chdir(p)
    return p.resolve()


def spec():
    try:
        return json.loads(Path("episode.json").read_text(encoding="utf-8-sig"))
    except json.JSONDecodeError as e:
        stop(f"episode.json line {e.lineno}: {e.msg}")


def scene():
    c = sorted(p for p in Path(".").glob("*.cpp"))
    if len(c) != 1:
        stop(f"the episode folder must hold exactly one .cpp, found {[p.name for p in c]}")
    return c[0]


def words():
    if not Path("words.json").exists():
        stop("no words.json yet. Run: ep.py voice")
    return json.loads(Path("words.json").read_text(encoding="utf-8"))


def text_parts(text):
    """'a |b{hit}c' -> spoken text, captions, {marker: letter index without spaces}"""
    marks, plain = {}, ""
    for piece in re.split(r"(\{[a-z][a-z0-9_]*\})", text):
        if piece.startswith("{") and piece.endswith("}"):
            marks[piece[1:-1]] = len(re.sub(r"[\s|]", "", plain))
        else:
            plain += piece
    return re.sub(r"\s+", " ", plain.replace("|", "")).strip(), [c.strip() for c in plain.split("|") if c.strip()], marks


# ---------------------------------------------------------------- clock: names instead of numbers
def points(W, shots=None):
    p = {}
    for s in W["segs"]:
        p[s["id"]] = p[s["id"] + ".start"] = s["s"]
        p[s["id"] + ".end"] = s["said"]
        p[s["id"] + ".next"] = s["next"]
        for k, v in s["marks"].items():
            p[f"{s['id']}.{k}"] = v
    for s in shots or []:
        p[s["id"]] = s["start"]
        p[s["id"] + ".end"] = s["end"]
    return p


def when(expr, p):
    m = re.fullmatch(r"\s*([A-Za-z][\w.]*)\s*(?:([+-])\s*([\d.]+))?\s*", str(expr))
    if not m or m[1] not in p:
        raise KeyError(f'"{expr}" is not a known moment. Known: {", ".join(p)}')
    return p[m[1]] + (float(m[3]) * (1 if m[2] == "+" else -1) if m[3] else 0)


def keep(path, text):
    """Writes only what is new. A file that is touched without a change makes the scene compile and every shot render again."""
    path = Path(path)
    if not path.exists() or path.read_text(encoding="utf-8") != text:
        path.write_text(text, encoding="utf-8")


def write_clock(E, W):
    p = points(W)
    try:
        cut = [round(when(s["from"], p) * FPS) for s in E["shots"]]
    except KeyError as e:
        stop(f"shots: {e.args[0]}")
    cut[0] = 0
    cut.append(round(W["segs"][-1]["next"] * FPS))
    for a, b, s in zip(cut, cut[1:], E["shots"]):
        if b <= a:
            stop(f'shot {s["id"]} is empty: the next shot starts at the same moment or earlier')
    shots = [dict(id=s["id"], start=a / FPS, end=b / FPS) for s, a, b in zip(E["shots"], cut, cut[1:])]
    keep("shots.json", json.dumps(shots, indent=1))
    # The engine rounds cut times to milliseconds. Cuts therefore sit on whole milliseconds, a little before their frame: no frame of the old shot can slip in.
    ms = [0] + [int(f / FPS * 1000) - 4 for f in cut[1:-1]] + [round(cut[-1] / FPS * 1000)]
    keep(scene().stem + "_timing.txt", "".join(f'{s["id"]} {(b - a) / 1000:.3f}\n' for s, a, b in zip(shots, ms, ms[1:])))
    h = "// Written by ep.py voice. Do not edit. Seconds inside each shot: use clk::<shot>::<line>_<marker> in the scene, never a typed number.\n#pragma once\n"
    for s in shots:
        h += f'namespace clk::{s["id"]} {{\n  constexpr double len = {s["end"] - s["start"]:.4f};\n'
        for k, v in p.items():
            if s["start"] - 0.06 <= v <= s["end"] + 0.02 and not k.endswith((".start", ".next")):
                h += f'  constexpr double {k.replace(".", "_")} = {max(0, v - s["start"]):.4f};\n'
        h += "}\n"
    keep("clock.h", h)
    return shots


# ---------------------------------------------------------------- new
def start_folder(slug):
    """An empty episode folder with the fonts and the places in it."""
    if not re.fullmatch(r"[a-z][a-z0-9-]*", slug):
        stop("use a name of small English letters, digits and dashes, for example ep05-night-cat")
    d = ROOT / "episodes" / slug
    if d.exists() and any(d.iterdir()):
        stop(f"{d} already exists and is not empty")
    if not all(f.exists() for f in FONTS):
        stop(f"fonts are missing in {WINFONTS}")
    (d / "fonts").mkdir(parents=True)
    for f in FONTS:
        shutil.copy2(f, d / "fonts" / f.name)
    for h in (STUDIO / "include").glob("gold_*.h"):
        shutil.copy2(h, d / h.name)
    return d


def put_scene(src, d):
    name = d.name.replace("-", "_")
    (d / f"{name}.cpp").write_text(re.sub(r"RK_SCENE\(\w+\)", f"RK_SCENE({name})", src.read_text(encoding="utf-8")), encoding="utf-8")


def cmd_new(a):
    d, T = start_folder(a.slug), STUDIO / "templates" / "episode"
    shutil.copy2(T / "episode.json", d / "episode.json")
    (d / f"{d.name.replace('-', '_')}.cpp").write_text("// ep.py writes this file from episode.json\n", encoding="utf-8")
    print(f"{d}\nChange episode.json first (words), then run: ep.py voice {a.slug}")


def cmd_example(a):
    """A copy of examples/<name> in episodes/example-<name>. One without words is drawn as a sheet at once."""
    T = STUDIO / "examples" / a.slug
    if not T.is_dir():
        stop("there is: " + ", ".join(sorted(p.name for p in (STUDIO / "examples").iterdir() if p.is_dir())))
    d = start_folder("example-" + a.slug)
    if list(T.glob("*.cpp")):
        put_scene(next(T.glob("*.cpp")), d)
    else:
        (d / f"{d.name.replace('-', '_')}.cpp").write_text("// ep.py writes this file from episode.json\n", encoding="utf-8")
    if (T / "episode.json").exists():
        shutil.copy2(T / "episode.json", d / "episode.json")
        print(f"{d}\nNow run: ep.py voice {d.name}")
        return
    os.chdir(d)
    short("sheet", scene().resolve(), "--every", "1.5", "--cols", "8", "--width", "216")


# ---------------------------------------------------------------- skill: one master copy, many programs
def cmd_skill(a):
    text = (STUDIO / "skill" / "SKILL.md").read_text(encoding="utf-8").replace("<REPO>", STUDIO.as_posix())
    found = False
    for base in (".claude", ".codex", ".config/opencode", ".agents", ".gemini"):
        d = Path.home() / base / "skills"
        if d.is_dir():
            d = d / "gold-studio"
            d.mkdir(exist_ok=True)
            (d / "SKILL.md").write_text(text, encoding="utf-8")
            print("  installed", d)
            found = True
    if not found:
        print("No AI program with a skills folder was found. Tell your AI to read AGENTS.md in this folder instead.")


# ---------------------------------------------------------------- setup
def cmd_engine(a):
    p = Path(a.folder).expanduser().resolve()
    if not engine.good(p):
        stop(f"{p} is not the engine: scripts/short.py and engine/src/kit.h must be inside")
    engine.SAVED.write_text(json.dumps(dict(path=str(p))), encoding="utf-8")
    print(f"Engine: {p}")


def cmd_doctor(a):
    import importlib.util
    bad = 0

    def line(good, name, fix):
        nonlocal bad
        bad += not good
        print(f"  {'ok     ' if good else 'MISSING'}  {name}" + ("" if good else f"\n           {fix}"))

    line(sys.version_info >= (3, 9), f"Python {sys.version.split()[0]}", "3.9 or newer: https://www.python.org/downloads/")
    for m, pkg in (("numpy", "numpy"), ("edge_tts", "edge-tts")):
        line(importlib.util.find_spec(m), f"Python package {pkg}", f"{Path(sys.executable).as_posix()} -m pip install -r requirements.txt")
    has = shutil.which("ffmpeg") and shutil.which("ffprobe")
    filters = subprocess.run([FF, "-hide_banner", "-filters"], capture_output=True, text=True, errors="replace").stdout if has else ""
    line(has and " ass " in filters, "FFmpeg with libass", "winget install Gyan.FFmpeg   (then open a new terminal)")
    line(any(shutil.which(c) for c in ("clang++", "g++")), "C++20 compiler (g++ or clang++)", "winget install --id BrechtSanders.WinLibs.POSIX.UCRT -e")
    line(all(f.exists() for f in FONTS), f"Font {FONT}" + ("" if THAI else " (no Thai letters: for Thai films add Thai Supplemental Fonts in the Windows settings)"), f"fonts are missing in {WINFONTS}")
    try:
        root = engine.find()
        k = engine.names(root)
        line(True, f"Engine {root}", "")
        print(f"           {len(k['people'])} figures, mirror water: {'yes' if k['pool'] else 'no, painted water instead'}, film look: {'yes' if k['cine'] else 'no'}")
        subprocess.run([sys.executable, str(STUDIO / "tools" / "engine.py"), "check"], env=dict(os.environ, PYTHONUTF8="1"))
    except SystemExit:
        line(False, "Engine Cartoon Shorts", "run python start.py, it says what to do")
    if bad:
        stop(f"{bad} things are missing")
    print("DOCTOR OK. Next: python tools/ep.py new my-first-film")


# ---------------------------------------------------------------- voice
def letter_times(wb, text):
    """One (start, end) for every letter of text, from the words the voice reported. Letters it did not report (commas, dashes) take the time of their neighbour."""
    said, tm = "", []
    for s, e, w in wb:
        for c in re.sub(r"\s", "", w):
            said, tm = said + c.lower(), tm + [(s, e)]
    if len(tm) == len(text):
        return tm
    out = [None] * len(text)
    for m in SequenceMatcher(None, text.lower(), said, autojunk=False).get_matching_blocks():
        for k in range(m.size):
            out[m.a + k] = tm[m.b + k]
    for k in range(1, len(out)):
        out[k] = out[k] or out[k - 1]
    first = next((x for x in out if x), tm[0])
    return [x or first for x in out]


def own_voice(L, clean):
    """my-voice/<line id>.wav (or .mp3, .m4a, .ogg): a recording of this line by the user. The letters are spread over the parts where somebody speaks."""
    f = next((p for p in sorted(Path("my-voice").glob(L["id"] + ".*")) if p.suffix.lower() in sounds.KINDS), None)
    if not f:
        return None
    mp3, cj, key = Path(f"vo/{L['id']}.mp3"), Path(f"vo/{L['id']}.json"), ["my-voice", f"{f.name} {f.stat().st_size} {f.stat().st_mtime_ns}", clean]
    if not (mp3.exists() and cj.exists() and json.loads(cj.read_text(encoding="utf-8"))["key"] == key):
        subprocess.run([FF, "-y", "-v", "error", "-i", str(f), "-ac", "1", "-ar", str(SR), "-b:a", "192k", str(mp3)], check=True)
        y = np.abs(stereo(mp3)[:, 0])
        n = SR // 50
        e = y[:len(y) // n * n].reshape(-1, n).max(1)
        loud = np.flatnonzero(e > max(0.02, 0.08 * np.percentile(e, 98)))
        if not len(loud):
            stop(f"{f} is silent")
        words = clean.split()
        letters = np.cumsum([0] + [len(x) for x in words]) / max(1, sum(map(len, words))) * (len(loud) - 1)
        at = lambda k: float(loud[int(round(k))]) / 50
        cj.write_text(json.dumps(dict(key=key, wb=[[at(p), max(at(p) + 0.05, at(q) + 0.02), x] for p, q, x in zip(letters, letters[1:], words)]), ensure_ascii=False), encoding="utf-8")
    return json.loads(cj.read_text(encoding="utf-8"))["wb"]


def cmd_voices(a):
    """Free voices, for example: ep.py voices en-US"""
    import edge_tts
    for v in asyncio.run(edge_tts.list_voices()):
        if v["ShortName"].lower().startswith(a.slug.lower()):
            print(f"  {v['ShortName']:<42}{v['Gender']}")


def cmd_voice(a):
    folder(a.slug)
    E = spec()
    problems = check_json(E, timed=False)[0]
    if problems:
        stop("fix episode.json first:\n  " + "\n  ".join(problems))
    import edge_tts
    Path("vo").mkdir(exist_ok=True)

    async def one(L, gate):
        v, (clean, _, _) = E["voices"][L["who"]], text_parts(L["text"])
        mp3, cj, key = Path(f"vo/{L['id']}.mp3"), Path(f"vo/{L['id']}.json"), [v["voice"], v.get("pitch", "+0Hz"), clean]
        mine = own_voice(L, clean)
        if mine:
            return mine
        if cj.exists() and mp3.exists():
            d = json.loads(cj.read_text(encoding="utf-8"))
            if d["key"] == key:
                return d["wb"]
        async with gate:
            for k in range(8):
                au, wb = b"", []
                try:
                    async for x in edge_tts.Communicate(clean, key[0], pitch=key[1], rate="+0%", boundary="WordBoundary").stream():
                        if x["type"] == "audio":
                            au += x["data"]
                        elif x["type"] == "WordBoundary":
                            wb.append((x["offset"] / 1e7, (x["offset"] + x["duration"]) / 1e7, x["text"]))
                except edge_tts.exceptions.NoAudioReceived:
                    pass
                if au and wb:
                    mp3.write_bytes(au)
                    cj.write_text(json.dumps(dict(key=key, wb=wb), ensure_ascii=False), encoding="utf-8")
                    return wb
                await asyncio.sleep(0.5 + 0.4 * k)
        raise RuntimeError(f"line {L['id']}: the voice service sent no sound")

    async def everything():
        gate = asyncio.Semaphore(3)
        return await asyncio.gather(*[one(L, gate) for L in E["lines"]])

    WB = asyncio.run(everything())
    EQ = "highpass=f=75,equalizer=f=135:t=q:w=1.1:g=2,equalizer=f=300:t=q:w=1.3:g=-2,equalizer=f=3600:t=q:w=1.2:g=2,acompressor=threshold=-19dB:ratio=2.4:attack=8:release=90"

    def pcm(L):
        base = [FF, "-hide_banner", "-i", f"vo/{L['id']}.mp3"]
        r = subprocess.run(base + ["-af", EQ + ",apad=pad_dur=1,ebur128", "-f", "null", "-"], capture_output=True, text=True, errors="replace")
        g = -16 - float(re.findall(r"I:\s+(-?[\d.]+)\s+LUFS", r.stderr)[-1])
        return np.frombuffer(subprocess.run(base + ["-af", f"{EQ},volume={g:.2f}dB,alimiter=limit=0.84:level=disabled", "-ar", str(SR), "-ac", "1", "-f", "f32le", "-"], capture_output=True, check=True).stdout, "<f4")

    with ThreadPoolExecutor(4) as pool:
        Y = list(pool.map(pcm, E["lines"]))
    cur, out, al, segs = 0.12, [np.zeros(int(0.12 * SR), "f4")], [], []
    for L, wb, y in zip(E["lines"], WB, Y):
        _, caps, marks = text_parts(L["text"])
        a0, b0 = max(0, wb[0][0] - 0.05), min(len(y) / SR, wb[-1][1] + 0.14)
        y = y[int(a0 * SR):int(b0 * SR)].copy()
        f = int(0.012 * SR)
        y[-f:] *= np.linspace(1, 0, f)
        tm = letter_times(wb, "".join(re.sub(r"\s", "", c) for c in caps))
        p = 0
        for c in caps:
            n = len(re.sub(r"\s", "", c))
            al.append(dict(idx=len(al), s=round(cur + tm[p][0] - a0, 3), e=round(cur + tm[p + n - 1][1] - a0, 3), text=c, seg=L["id"], who=L["who"]))
            p += n
        gap = float(L.get("gap", 0.4))
        segs.append(dict(id=L["id"], s=round(cur, 3), said=round(cur + wb[-1][1] - a0, 3), next=round(cur + len(y) / SR + gap, 3),
                         marks={k: round(cur + tm[min(i, len(tm) - 1)][0] - a0, 3) for k, i in marks.items()}))
        out += [y, np.zeros(int(gap * SR), "f4")]
        cur += (len(y) + int(gap * SR)) / SR
    for x, nx in zip(al, al[1:]):   # the service lets neighbouring words overlap: a caption never ends after the next begins
        x["e"] = min(x["e"], nx["s"])
    z = np.concatenate(out)
    put("voice.wav", z[:, None])
    W = dict(duration=round(len(z) / SR, 3), segs=segs, aligned=al)
    Path("words.json").write_text(json.dumps(W, ensure_ascii=False, indent=1), encoding="utf-8")
    make_signs(E)
    shots = write_clock(E, W)
    print(f"Voice {W['duration']:.1f} s, {len(al)} captions, {len(shots)} shots.\n\nSeconds INSIDE each shot (clock.h holds them as clk::<shot>::<name>):")
    p = points(W)
    for s in shots:
        said = " ".join(f"{x['text']}@{x['s'] - s['start']:.2f}" for x in al if s["start"] - 0.05 <= x["s"] < s["end"] - 0.05)
        mk = " ".join(f"{k.replace('.', '_')}={max(0, v - s['start']):.2f}" for k, v in p.items() if s["start"] - 0.06 <= v <= s["end"] + 0.02 and not k.endswith((".start", ".next")))
        print(f"  {s['id']:<14}{s['end'] - s['start']:5.2f} s | {said}\n{'':16}{mk}")


MARKET_SIGNS = {"fm_noodle": ("NOODLES", 150, "#FFE2A0", "#8F1F1A"), "fm_coconut": ("COCONUT", 145, "#FFE9B8", "#1E4A34"), "fm_coffee": ("COFFEE", 170, "#FFCF7A", "#2A1712"),
                "fm_padthai": ("PAD THAI", 150, "#FFF0C8", "#A3241C"), "fm_fruit": ("FRUIT", 190, "#FFE08A", "#1F5A3A"), "fm_lantern": ("LANTERNS", 135, "#FFD27A", "#5A1620")}


def market_signs():
    """The boards of epic("floating"). Made once for each episode, because sign() looks next to the scene."""
    todo = {n: dict(big=t, bigSize=z, bigColor=c, bg=b, edge="#E8B45A") for n, (t, z, c, b) in MARKET_SIGNS.items() if not Path(f"signs/{n}.rgba").exists()}
    if todo and Path("fonts").is_dir() and Path("gold_market.h").exists():
        make_signs({"signs": todo})


def make_signs(E):
    if not E.get("signs"):
        return
    Path("signs").mkdir(exist_ok=True)
    c = lambda x: x.lstrip("#").upper()
    bgr = lambda x: c(x)[4:] + c(x)[2:4] + c(x)[:2]
    w, h = 900, 340
    for n, s in E["signs"].items():
        rows = [(s["big"], s.get("bigSize", 130), s.get("bigColor", "#FFD43B"), 122 if s.get("small") else 170)]
        if s.get("small"):
            rows.append((s["small"], s.get("smallSize", 72), s.get("smallColor", "#FFFFFF"), 252))
        ass = f"[Script Info]\nScriptType: v4.00+\nPlayResX: {w}\nPlayResY: {h}\nWrapStyle: 2\n[V4+ Styles]\nFormat: Name,Fontname,Fontsize,PrimaryColour,Bold,BorderStyle,Outline,Shadow,Alignment\nStyle: D,{FONT},80,&H00FFFFFF,-1,1,0,0,5\n[Events]\nFormat: Layer,Start,End,Style,Text\n"
        ass += "".join(f"Dialogue: 0,0:00:00.00,0:00:05.00,D,{{\\pos({w // 2},{y})\\fs{z}\\1c&H{bgr(col)}&}}{t}\n" for t, z, col, y in rows)
        Path(f"signs/{n}.ass").write_text(ass, encoding="utf-8-sig")
        raw = subprocess.run([FF, "-v", "error", "-f", "lavfi", "-i", f"color=0x{c(s.get('bg', '#14181F'))}:s={w}x{h}:d=1", "-vf", f"ass=signs/{n}.ass:fontsdir=fonts,format=rgba", "-frames:v", "1", "-f", "rawvideo", "-"], capture_output=True, check=True).stdout
        px = np.frombuffer(raw, "u1").reshape(h, w, 4).copy()
        ink = np.flatnonzero(np.abs(px[:, :, :3].astype(int) - px[2, 2, :3]).sum(2).max(0) > 60)
        if len(ink) and (ink[0] < 24 or ink[-1] > w - 24):
            stop(f'sign "{n}": the lettering is wider than the board. Use a smaller bigSize or smallSize, or fewer words.')
        e = [int(c(s.get("edge", "#FFD43B"))[i:i + 2], 16) for i in (0, 2, 4)]
        px[:12, :, :3] = px[-12:, :, :3] = px[:, :12, :3] = px[:, -12:, :3] = e
        Path(f"signs/{n}.rgba").write_bytes(struct.pack("<II", w, h) + px.tobytes())


# ---------------------------------------------------------------- check
def check_json(E, timed=True):
    bad, warn = [], []
    for k in ("voices", "lines", "shots", "sfx", "music"):
        if not E.get(k):
            bad.append(f'episode.json has no "{k}"')
    if bad:
        return bad, warn
    ids = [L["id"] for L in E["lines"]]
    for x in {i for i in ids if ids.count(i) > 1}:
        bad.append(f'line id "{x}" is used twice')
    clash = set(ids) & {s["id"] for s in E["shots"]}
    if clash:
        bad.append(f"a line and a shot share the name {sorted(clash)}")
    total = 0
    for L in E["lines"]:
        clean, caps, _ = text_parts(L["text"])
        total += len(clean)
        if not re.fullmatch(r"[a-z][a-z0-9]*", L["id"]):
            bad.append(f'line id "{L["id"]}": small letters and digits only')
        if L["who"] not in E["voices"]:
            bad.append(f'line {L["id"]}: no voice called "{L["who"]}"')
        if re.search(r"[(){}\[\]<>*_#0-9\u0E50-\u0E59]", clean):
            bad.append(f"line {L['id']}: write numbers as words and leave out brackets and symbols: {clean}")
        for c in caps:
            if len(c) > 20:
                bad.append(f'line {L["id"]}: caption "{c}" has {len(c)} letters, 20 is the limit. Put a | between two words.')
            if re.match(r"[\u0E30-\u0E3A\u0E45-\u0E4E]", c):
                bad.append(f'line {L["id"]}: caption "{c}" starts in the middle of a syllable. Move the |.')
        if L.get("punch") and float(L.get("gap", 0.4)) < 0.65:
            bad.append(f'line {L["id"]}: a punchline needs "gap" 0.65 to 1.10 for its sound')
    if total > 950:
        bad.append(f"{total} letters is more than a minute. Cut to 850, or 680 in Thai.")
    if not any(L.get("punch") for L in E["lines"]):
        warn.append('no line is marked "punch": true')
    known = sounds.catalog()
    for q in E["sfx"]:
        if q["sound"] not in known:
            near = [k for k in known if any(p in k for p in q["sound"].split("_"))][:6]
            bad.append(f'no sound "{q["sound"]}". Close ones: {", ".join(near) or ", ".join(sorted(known)[:12])}')
    for m in E["music"]:
        if not sounds.track(m["track"]):
            bad.append(f'no music "{m["track"]}" in assets/music. There are: {", ".join(sorted(p.stem for p in sounds.tracks()))}')
    if timed:
        W = words()
        now = {L["id"]: re.sub(r"\s", "", text_parts(L["text"])[0]) for L in E["lines"]}
        had = {}
        for x in W["aligned"]:
            had[x["seg"]] = had.get(x["seg"], "") + re.sub(r"\s", "", x["text"])
        if now != had or [s["id"] for s in E["shots"]] != [s["id"] for s in json.loads(Path("shots.json").read_text())]:
            bad.append("episode.json changed after the voice was made. Run: ep.py voice")
            return bad, warn
        shots = write_clock(E, W)
        p = points(W, shots)
        for q in E["sfx"]:
            try:
                t = when(q["at"], p)
            except KeyError as e:
                bad.append("sfx " + e.args[0])
                continue
            over = sum(max(0, min(x["e"], t + min(q.get("len", 1.0), 0.6)) - max(x["s"], t)) for x in W["aligned"])
            if q.get("gain", 1) >= 0.7 and over > 0.2:
                warn.append(f'sfx {q["sound"]} at {q["at"]} plays over speech for {over:.2f} s: move it to a line end or use "gain" 0.4')
        for m in E["music"]:
            try:
                when(m["from"], p)
            except KeyError as e:
                bad.append("music " + e.args[0])
        for s in shots:
            n = s["end"] - s["start"]
            if n > 5.5:
                warn.append(f"shot {s['id']} lasts {n:.1f} s: cut it in two at a marker")
            if n < 0.8:
                warn.append(f"shot {s['id']} lasts only {n:.2f} s")
    return bad, warn


def check_cpp(E):
    from lint import lint_cpp_text, VALID_FACES, VALID_POSES, VALID_PEOPLE
    if build.ready(E):
        text, bad = build.scene(E, scene().stem, VALID_FACES, VALID_POSES, VALID_PEOPLE)
        if bad:
            return bad, []
        keep(scene(), text)
    raw = scene().read_text(encoding="utf-8-sig")
    code = re.sub(r"//[^\n]*", "", re.sub(r"/\*.*?\*/", lambda m: "\n" * m[0].count("\n"), raw, flags=re.S))
    bad, warn = lint_cpp_text(code)
    warn = [w for w in warn if "face.cast" not in w]
    line = lambda m: code[:m.start()].count("\n") + 1
    if re.search(r"[^\x00-\x7F]", code):
        bad.append('only plain English letters in the C++ file. Lettering belongs into episode.json "signs", shown with board(w, "id", ...)')
    if re.search(r"\bpropLaptop\(", code):
        bad.append("use propLaptopFacingActor(...) instead of propLaptop(...)")
    for m in re.finditer(r"\bcast\(\s*\*?\w+\s*,\s*\"([^\"]+)\"", code):
        if m[1] not in VALID_PEOPLE:
            bad.append(f'line {line(m)}: there is no figure "{m[1]}". Valid: {", ".join(sorted(VALID_PEOPLE))}')
    for m in re.finditer(r"\b(start|react)\(\s*\w+\s*,([^;]*?)\"([^\"]*)\"(?:\s*,\s*\"([^\"]*)\")?", code):
        if m[3] and m[3] not in VALID_FACES:
            bad.append(f'line {line(m)}: there is no face "{m[3]}" (docs/names.md)')
        if m[4] and m[4] not in VALID_POSES:
            bad.append(f'line {line(m)}: there is no pose "{m[4]}" (docs/names.md)')
    for m in re.finditer(r"\bboard\(\s*\*?\w+\s*,\s*\"([^\"]+)\"", code):
        if m[1] not in E.get("signs", {}):
            bad.append(f'line {line(m)}: episode.json has no sign "{m[1]}"')
    joined = re.findall(r"\{\s*\"(\w+)\"\s*,[^,{}]+,\s*(\w+)", code[code.find("joinShots"):])
    want = [s["id"] for s in E["shots"]]
    if [j[0] for j in joined] != want:
        bad.append(f"joinShots has {[j[0] for j in joined]}, episode.json has {want}")
    ck = Path("clock.h").read_text(encoding="utf-8") if Path("clock.h").exists() else ""
    clocks = {m[1]: set(re.findall(r"double (\w+)", m[2])) for m in re.finditer(r"namespace clk::(\w+) \{(.*?)\n\}", ck, re.S)}
    every = set().union(*clocks.values()) if clocks else set()
    sets, bodies = [], {}
    for m in re.finditer(r"(?:WorldP|W|std::shared_ptr<World>)\s+(\w+)\s*\(\s*\)\s*\{", code):
        depth, k = 1, m.end()
        while depth and k < len(code):
            depth += {"{": 1, "}": -1}.get(code[k], 0)
            k += 1
        bodies[m[1]] = code[m.end():k]
    for sid, fn in joined:
        b = bodies.get(fn, "")
        n = re.search(r"\b(make[A-Z]\w+|bridge|stairs|under|openPlace|cityStreet)\s*\(", b)
        e = re.search(r"\bepic\(\s*\"(\w+)\"(?:\s*,\s*\"(\w+)\")?(?:\s*,\s*(\d+))?", b)
        place = f"{e[1]} {e[2] or 'golden'} {e[3] or 0}" if e else n[1] if n else fn
        cam = re.search(r"\b(cam(?!era|Shake)\w+|cameraPath|fly[A-Z]\w+)\s*\(", b)
        sets.append((sid, place, cam[1] if cam else None))
        if b and not cam and ".camera" not in b and "->camera" not in b:
            bad.append(f"shot {sid} sets no camera")
        if b and "clk::" not in b:
            warn.append(f"shot {sid} uses no time from clock.h, so nothing in it lands on a word")
        if clocks.get(sid) is not None and b:
            used = re.findall(r"clk::(\w+)", b)
            if used and used[0] != sid:
                bad.append(f"shot {sid} reads the clock of {used[0]}: write using namespace clk::{sid};")
            for name in sorted({x for x in re.findall(r"\b[a-z][a-z0-9_]*\b", b) if x in every} - clocks[sid] - set(re.findall(r"\bauto\s+(\w+)", b))):
                bad.append(f"shot {sid}: {name} is not spoken in this shot. It has: {', '.join(sorted(clocks[sid]))}")
        if b and re.search(r"\bcast\(", b):
            for q in re.findall(r"\b(\w+)\s*=\s*cast\(", b):
                if not re.search(rf"\b{q}->live\(", b):
                    bad.append(f"shot {sid}: {q}->live(...) is missing, the figure would never move")
    for k in range(len(sets) - 1):
        if sets[k][1] == sets[k + 1][1] and sets[k][2] == sets[k + 1][2] and sets[k][2] not in (None, "cameraPath"):
            warn.append(f"shots {sets[k][0]} and {sets[k + 1][0]} share the place AND the camera: change one, or the cut looks like a mistake")
    for m in re.finditer(r"\bepic\(\s*\"(\w+)\"(?:\s*,\s*\"(\w+)\")?", code):
        if m[1] not in PLACES:
            bad.append(f'line {line(m)}: there is no place "{m[1]}". Valid: {" ".join(PLACES)}')
        if m[2] and m[2] not in LIGHTS:
            bad.append(f'line {line(m)}: there is no light "{m[2]}". Valid: {" ".join(LIGHTS)}')
    mine = {s[1] for s in sets if " " in s[1]}
    for other in sorted((ROOT / "episodes").glob("*/*.cpp")):
        if mine and other.parent.resolve() != Path.cwd().resolve():
            for m in re.finditer(r"\bepic\(\s*\"(\w+)\"(?:\s*,\s*\"(\w+)\")?(?:\s*,\s*(\d+))?", other.read_text(encoding="utf-8-sig", errors="replace")):
                k = f"{m[1]} {m[2] or 'golden'} {m[3] or 0}"
                if k in mine:
                    mine.discard(k)
                    warn.append(f'the place "{k}" was already used in {other.parent.name}: change its number or its light')
    lights = [s[1].split()[1] for s in sets if " " in s[1]]
    if len(lights) >= 5 and len(set(lights)) < 3:
        warn.append(f"all places have the light {' and '.join(sorted(set(lights)))}: use 3 different lights or more")
    names = [s[1].split()[0] for s in sets]
    if len(sets) >= 6:
        for n in set(names):
            if names.count(n) > len(names) * 0.45:
                warn.append(f"{names.count(n)} of {len(names)} shots play in {n}: use more places")
    return bad, warn


def cmd_check(a, quiet=False):
    folder(a.slug)
    E = spec()
    b1, w1 = check_json(E)
    b2, w2 = check_cpp(E)
    for w in w1 + w2:
        print("  look at: " + w)
    for b in b1 + b2:
        print("  WRONG:   " + b)
    if b1 or b2:
        stop(f"{len(b1 + b2)} mistakes. Fix them and run check again.")
    print("CHECK OK")


# ---------------------------------------------------------------- score: what separates a cut from a slide show, read from the two files
EVENTS = "splash burst coinRain confetti beam lightning popUp serpentRise throwArc dropIn swingHit shatter growAt fireworks giantCat giantRobot ghost ufo fateHand openBox feathers fightCloud sparkle peck shadesDrop dust".split()
PEAKS = "burst lightning serpentRise shatter fireworks giantCat giantRobot ghost ufo fateHand openBox coinRain confetti splash swingHit dropIn".split()


def shot_bodies(code):
    out = {}
    for m in re.finditer(r"(?:WorldP|W|std::shared_ptr<World>)\s+(\w+)\s*\(\s*\)\s*\{", code):
        d, k = 1, m.end()
        while d and k < len(code):
            d += {"{": 1, "}": -1}.get(code[k], 0)
            k += 1
        out[m[1]] = code[m.end():k]
    return [(sid, out.get(fn, "")) for sid, fn in re.findall(r"\{\s*\"(\w+)\"\s*,[^,{}]+,\s*(\w+)", code[code.find("joinShots"):])]


def cmd_score(a):
    folder(a.slug)
    E, W = spec(), words()
    check_cpp(E)   # writes the .cpp when the shots are JSON
    code = re.sub(r"//[^\n]*", "", scene().read_text(encoding="utf-8-sig"))
    B, S = shot_bodies(code), json.loads(Path("shots.json").read_text(encoding="utf-8"))
    n, rows = len(S), []
    clock = Path("clock.h").read_text(encoding="utf-8")
    every = {x for x in re.findall(r"double (\w+)", clock) if x != "len"}
    first = B[0][1]

    def give(name, part, most, fix):
        got = round(most * min(1, max(0, part)))
        rows.append((name, got, most, fix if got < most else ""))

    def timed(b, names):   # an event call that has a clock name or a typed second inside its brackets
        return [m[1] for m in re.finditer(r"\b(" + "|".join(names) + r")\(([^;]*);", b)]

    def on_word(b):   # statements that use a moment of a word, apart from the mouth
        return [x for x in b.split(";") if re.search(r"\b[a-z]+\d+(_\w+)?\b", x) and re.search(r"\b(clk::\w+::)?[a-z]+\d*_\w+\b", x) and "using namespace" not in x and not re.match(r"\s*say\(", x) and any(q in every for q in re.findall(r"\w+", x))]

    def handmade(b):   # movement the author wrote
        return len(re.findall(r"\b(?:swarm|naga|tick|lateTick)\(", b))

    block = re.search(r"namespace clk::" + S[0]["id"] + r" \{(.*?)\n\}", clock, re.S)
    names = dict(re.findall(r"double (\w+) = ([\d.]+)", block[1])) if block else {}
    hits = sorted(float(names[x]) for y in on_word(first) for x in re.findall(r"\b\w+\b", y) if x in names)
    give("hook", 1 if hits and hits[0] <= 1.6 else 0.5 if hits and hits[0] <= 2.5 else 0, 15, f"in {S[0]['id']} let something big happen within 1.6 s: a marker on the 2nd or 3rd word, with an event and a react on it" + (f" (now {hits[0]:.1f} s)" if hits else ""))
    lazy = [i for i, b in B if not on_word(b)]
    give("every shot has an event on a word", 1 - len(lazy) / n * 1.5, 15, f"nothing lands on a word in: {', '.join(lazy)}")
    empty = [i for i, b in B if not timed(b, EVENTS) and not handmade(b)]
    give("things happen, not only faces", 1 - max(0, len(empty) / n - 0.25) * 1.6, 10, f"only acting in: {', '.join(empty)}. Add one to its events: throw, drop, smash, openGift, beam, ... (C++: throwArc, dropIn, swingHit + shatter, openBox)")
    cams = [(re.search(r"\b(cam(?!era|Shake)\w+|cameraPath|fly[A-Z]\w+)\s*\(", b) or [0, "own"])[1] for _, b in B]
    same = [B[k + 1][0] for k in range(n - 1) if cams[k] == cams[k + 1] not in ("own", "cameraPath")]
    kinds = 99 if cams.count("cameraPath") + cams.count("own") > n / 2 else len(set(cams))
    give("cameras", min(kinds / min(4, n), 1) - 0.25 * len(same), 10, f"{len(set(cams))} kinds of camera, same one twice in a row at: {', '.join(same) or '-'}. Mix flyReveal flyHero flyOrbit flyPast flyFace flyAway")
    ep = [re.search(r"\bepic\(\s*\"(\w+)\"(?:\s*,\s*\"(\w+)\")?", b) for _, b in B]
    where = [m[1] if m else (re.search(r"\b(make[A-Z]\w+|bridge|stairs|under|openPlace)\b", b) or [fn])[0] for m, (fn, b) in zip(ep, B)]
    give("places", len(set(where)) / min(6, max(4, round(n * 0.6))), 10, f"only {len(set(where))} places")
    faces = set(re.findall(r"\"(\w+)\"", " ".join(re.findall(r"\b(?:start|react)\(([^;]*);", code))))
    give("faces and poses", len(faces) / (n * 1.6), 5, f"{len(faces)} different ones in {n} shots: use docs/names.md more boldly")
    punch = [L for L in E["lines"] if L.get("punch")]
    give("punchlines", len(punch) / max(2, round(len(E["lines"]) / 3)), 5, "mark more lines \"punch\": true and give them gap 0.65 or more")
    dry = [L["id"] for L in punch if not any(str(q["at"]).startswith(L["id"] + ".") for q in E["sfx"])]
    give("a sound on every punch", 1 - len(dry) / max(1, len(punch)), 5, f"no sound on: {', '.join(dry)}")
    long = [f"{s['id']} {s['end'] - s['start']:.1f} s" for s in S if s["end"] - s["start"] > 4.6]
    give("pace", 1 - len(long) / n * 2, 5, f"cut in two at a marker: {', '.join(long)}")
    own = [m[1] for m in re.finditer(r"^(?:inline\s+)?(?!WorldP|RK_SCENE)[\w:<>]+\s+(\w+)\([^;{]*\)\s*\{((?:.|\n)*?)\n\}", code, re.M) if "group()" in m[2] or "mesh(" in m[2]] or [h.name for h in Path(".").glob("*.h") if not h.name.startswith("gold_") and h.name != "clock.h"]
    give("something made only for this story", 1 if own else 0, 10, "build one thing of this story yourself in \"props\" and use it in a shot (C++: a function that returns N): the object they fight about")
    last = timed(B[-1][1], PEAKS) + re.findall(r"\b(flyAway|flyGiant)\(", B[-1][1])
    give("the end is the biggest picture", (len(set(last)) + min(2, handmade(B[-1][1]))) / 2, 10, f"{S[-1]['id']} needs two of: camera flyAway, events fireworks, coinRain, openChest, giantCat, confetti")
    total = sum(x[1] for x in rows)
    print(f"\nSCORE {total} / 100   (cut and craft; it cannot tell whether the joke is funny)")
    for name, got, most, fix in rows:
        print(f"  {got:3d}/{most:<3d} {name}" + (f"\n          FIX: {fix}" if fix else ""))
    if re.search(r"visible\s*=\s*t\s*<", code):
        print("  look at: something disappears with visible = t < ... . Let it be seen going: throwArc, shatter or dropIn")
    print("80 and more: go on. Below 80: fix the biggest losses first." if total < 80 else "Good enough to render.")
    return total


def cmd_draft(a):
    a.half, a.shot = True, None
    cmd_check(a)
    total = cmd_score(a)
    cmd_film(a)
    broken = None
    try:
        cmd_beauty(a)
    except SystemExit as e:
        broken = e
    cmd_look(a)
    if broken or total < 80:
        stop(f"draft is not ready: score {total}/100" + (", and beauty has FIX lines above" if broken else "") + ". Change the shots named above, then run draft again.")
    print(f"DRAFT OK (score {total}). Look at the sheet; if it is right, run: ep.py finish {a.slug}")


def cmd_finish(a):
    a.half = False
    for step in (cmd_film, cmd_beauty, cmd_sound, cmd_proof):
        step(a)


# ---------------------------------------------------------------- pictures
def short(*args):
    market_signs()
    keep("gold_engine.h", engine.header(engine.find()))
    # RK_TIMING: the engine cannot open <scene>_timing.txt by itself when the path holds Thai letters, and then silently uses the lengths typed in the .cpp
    env = dict(os.environ, PYTHONUTF8="1", **({"RK_TIMING": str(t.resolve())} if (t := Path(scene().stem + "_timing.txt")).exists() else {}))
    if subprocess.run([sys.executable, str(STUDIO / "tools" / "engine.py"), *map(str, args)], env=env).returncode:
        stop("the engine reported the error above")


def cmd_look(a):
    cmd_check(a)
    if a.shot:
        short("sheet", scene().resolve(), "--shot", a.shot, "--every", "0.25", "--cols", "6", "--width", "300")
    else:
        short("sheet", scene().resolve(), "--every", "0.9", "--cols", "9", "--width", "216")
    print("Open that picture now and answer the 6 questions in AGENTS.md.")


def cmd_film(a):
    cmd_check(a)
    short("preview" if a.half else "film", scene().resolve())


# ---------------------------------------------------------------- beauty: numbers for what a small model cannot judge by eye
def cmd_beauty(a):
    folder(a.slug)
    import beauty
    shots = json.loads(Path("shots.json").read_text(encoding="utf-8"))
    stem = scene().stem
    films = [f for f in (Path("out") / stem / f"{stem}.mp4", Path("out") / stem / f"{stem}_preview.mp4") if f.exists()]
    film = max(films, key=lambda f: f.stat().st_mtime) if films else final_name()
    if not film.exists():
        stop("there is no film to measure. Run: ep.py film <slug> --half")
    if film.stat().st_mtime < scene().stat().st_mtime:
        print("  look at: the .cpp is newer than this film. Run: ep.py film <slug> --half")
    R = beauty.measure(FF, film, shots, captions=not films)
    todo, still, poor = {}, [], []
    dark = spec().get("dark_shots", [])
    if len(dark) > 3:
        stop("dark_shots in episode.json may name three shots at most: the rest of the film has to be bright enough for a phone")
    for r in R:
        t = todo.setdefault(r["id"], [])
        if r["id"] in dark:   # a scare that has to be black: a person looked at it and named it in episode.json
            if r["light"] < 0.12:
                t.append(f"too dark even for a scare ({r['light']:.2f}, wanted 0.12 or more)")
            continue
        if r["light"] < 0.30:
            t.append(f"too dark ({r['light']:.2f}, wanted 0.34 to 0.72). Choose another light (golden, noon, dusk) or add \"bright\": 1.4 to the shot (C++: w->look.expo *= 1.4;)")
        if r["light"] > 0.80 or r["burnt"] > 0.04:
            t.append(f"burnt white ({r['light']:.2f}). Add \"bright\": 0.7 to the shot (C++: softLight(*w); after the place is made)")
        if r["black"] > 0.10:
            t.append(f"{r['black'] * 100:.0f}% of the picture is pure black. Choose a lighter light, or add \"bright\": 1.4 (C++: a lamp, w->lamps.push_back({{{{1, 2.6, 1.6}}, hex(\"#ffd0a0\"), 2, 7}});)")
        if r["plain"] > 0.30:
            t.append(f"{r['plain'] * 100:.0f}% of the background is empty. Choose another number or place, or fill it: \"air\": [\"lanterns\"] or [\"birdsFly\"], event dragonPass")
        if r["change"] < 0.10:
            t.append("looks almost the same as the shot before. Change the place, the light or the camera distance")
        if r["still"] > 0.5 or r["moving"] < 0.04:
            still.append(r["id"])
        if r["hues"] < 3:
            poor.append(r["id"])
    if len(still) > max(1, len(R) // 12):
        for i in still:
            todo[i].append("stands still. Use a camera that never parks: flyHero, flyOrbit, flyPast, flyFace, and let one event land on the word")
    if len(poor) > max(1, len(R) // 4):
        for i in poor:
            todo[i].append("only one or two colours. Add a second colour: \"air\": [\"petals\"] or [\"lanterns\"], event confetti, or another light")
    print(f"\n  {'shot':14}{'light':>7}{'motion':>8}{'still':>7}{'hues':>6}{'empty':>7}{'change':>8}")
    for r in R:
        print(f"  {r['id']:14}{r['light']:7.2f}{r['moving']:8.2f}{r['still']:6.1f}s{r['hues']:6d}{r['plain']:7.2f}{r['change']:8.2f}  {'FIX' if todo[r['id']] else 'dark on purpose' if r['id'] in dark else 'ok'}")
    n = sum(bool(v) for v in todo.values())
    for k, v in todo.items():
        for x in v:
            print(f"  FIX {k}: {x}")
    Path("out").mkdir(exist_ok=True)
    Path("out/beauty.json").write_text(json.dumps(dict(film=str(film), shots=R, fix=todo), ensure_ascii=False, indent=1, default=float), encoding="utf-8")
    if n:
        stop(f"{n} of {len(R)} shots need work. Fix them, run film --half and beauty again.")
    print("BEAUTY OK (numbers). They catch dark, empty, still and samey shots. They do not know whether the joke is seen: open the look sheet too.")


# ---------------------------------------------------------------- sound, captions, final file
def put(path, x):
    with wave.open(str(path), "wb") as w:
        w.setnchannels(x.shape[1]); w.setsampwidth(2); w.setframerate(SR)
        w.writeframes((np.clip(x, -1, 1) * 32767).astype("<i2").tobytes())


def stereo(path, seconds=None):
    r = subprocess.run([FF, "-v", "error", "-i", str(path), *(["-t", f"{seconds}"] if seconds else []), "-ar", str(SR), "-ac", "2", "-f", "f32le", "-"], capture_output=True, check=True).stdout
    return np.frombuffer(r, "<f4").reshape(-1, 2)


def loudness(path):
    e = subprocess.run([FF, "-hide_banner", "-nostats", "-i", str(path), "-vn", "-af", "ebur128=peak=true:framelog=quiet", "-f", "null", "-"], capture_output=True, text=True, errors="replace").stderr
    return float(re.findall(r"I:\s+(-?[\d.]+) LUFS", e)[-1]), float(re.findall(r"Peak:\s+(-?[\d.]+) dBFS", e)[-1])


def final_name():
    return Path("out") / (scene().stem + "_final.mp4")


def cmd_sound(a):
    cmd_check(a)
    E, W = spec(), words()
    shots = json.loads(Path("shots.json").read_text())
    p, D = points(W, shots), shots[-1]["end"]
    n = round(D * SR)
    silent = Path("out") / scene().stem / (scene().stem + ("_preview.mp4" if a.half else ".mp4"))
    if not silent.exists():
        stop(f"{silent} is missing. Run: ep.py film")
    pad = lambda x: np.vstack([x, np.zeros((max(0, n - len(x)), 2))])[:n].astype("f8")
    vo, sfx, bg = pad(stereo("voice.wav")), np.zeros((n, 2)), np.zeros((n, 2))
    known = sounds.catalog()
    for q in E["sfx"]:   # every sound starts on its first audible sample and is brought to the same strength
        x = stereo(known[q["sound"]])
        m = np.abs(x).max(1)
        k = max(0, int(np.argmax(m > 0.12 * m.max())) - int(0.008 * SR))
        x = x[k:k + int(q.get("len", 1.0) * SR)].astype("f8")
        fade = min(int(0.09 * SR), len(x) // 3)
        x[-fade:] *= np.linspace(1, 0, fade)[:, None]
        step = int(0.1 * SR)
        rms = max(np.sqrt((x[i:i + step] ** 2).mean()) for i in range(0, max(1, len(x) - step), step))
        x *= min(0.26 / max(rms, 1e-4), 0.95 / np.abs(x).max(), 12) * q.get("gain", 1.0)
        i = max(0, int(when(q["at"], p) * SR))
        if i < n:
            x = x[:n - i]
            sfx[i:i + len(x)] += x
    M = sorted(((when(m["from"], p), m["track"]) for m in E["music"]))
    for (t0, track), (t1, _) in zip(M, M[1:] + [(D, "")]):
        x = stereo(sounds.track(track), t1 - t0 + 1)
        i = int(t0 * SR)
        x = x[:min(int((t1 - t0 + 0.25) * SR), n - i)].astype("f8")
        x *= 0.055 / max(1e-5, np.sqrt((x ** 2).mean()))
        k = int(0.12 * SR); x[:k] *= np.linspace(0, 1, k)[:, None]
        k = int(0.3 * SR); x[-k:] *= np.linspace(1, 0, k)[:, None]
        bg[i:i + len(x)] += x
    env = np.convolve(np.abs(vo).max(1), np.ones(3000) / 3000, "same")
    sp = np.clip(env / max(0.02, np.percentile(env, 85)), 0, 1)[:, None]
    mix = vo + sfx * 0.62 * (1 - 0.35 * sp) + bg * (1 - 0.6 * sp)
    k = int(0.12 * SR)
    mix[-k:] *= np.linspace(1, 0, k)[:, None]
    Path("out").mkdir(exist_ok=True)
    put("out/sfx.wav", sfx)
    put("out/_pre.wav", mix * 0.6)
    g = -14 - loudness("out/_pre.wav")[0]
    for _ in range(3):
        subprocess.run([FF, "-y", "-v", "error", "-i", "out/_pre.wav", "-af", f"volume={g:.2f}dB,alimiter=limit=0.74:attack=4:release=60:level=disabled", "-ar", str(SR), "master_audio.wav"], check=True)
        L = loudness("master_audio.wav")[0]
        g += -14 - L
    # captions
    T = lambda s: f"0:{int(s // 60):02d}:{s % 60:05.2f}"
    H = "[Script Info]\nScriptType: v4.00+\nPlayResX: 1080\nPlayResY: 1920\nWrapStyle: 2\nScaledBorderAndShadow: yes\n\n[V4+ Styles]\nFormat: Name,Fontname,Fontsize,PrimaryColour,OutlineColour,BackColour,Bold,BorderStyle,Outline,Shadow,Alignment,MarginL,MarginR,MarginV\n"
    for who, c in E["voices"].items():
        h = c.get("color", "#FFFFFF").lstrip("#")
        H += f"Style: {who},{FONT},98,&H00{h[4:]}{h[2:4]}{h[:2]},&H00181014,&H96000000,-1,1,9,4,5,60,60,520\n"
    H += "\n[Events]\nFormat: Layer,Start,End,Style,Text\n"
    al = W["aligned"]
    for i, x in enumerate(al):
        e = min(x["e"] + 0.18, al[i + 1]["s"] if i + 1 < len(al) else D)
        H += f"Dialogue: 0,{T(x['s'])},{T(e)},{x['who']},{{\\pos(540,1355)\\fscx88\\fscy88\\t(0,60,\\fscx108\\fscy108)\\t(60,130,\\fscx100\\fscy100)}}{x['text']}\n"
    Path("captions.ass").write_text(H, encoding="utf-8-sig")
    subprocess.run([FF, "-y", "-v", "error", "-i", str(silent), "-i", "master_audio.wav", "-vf", ("scale=1080:1920," if a.half else "") + "ass=captions.ass:fontsdir=fonts", "-r", "60", "-map", "0:v:0", "-map", "1:a:0",
                    "-c:v", "libx264", "-preset", "faster", "-crf", "17", "-pix_fmt", "yuv420p", "-c:a", "aac", "-b:a", "192k", "-shortest", "-movflags", "+faststart", str(final_name())], check=True)
    print(f"{L:.1f} LUFS, {len(al)} captions, {len(E['sfx'])} sounds\n{final_name().resolve()}\nNow run: ep.py proof")


# ---------------------------------------------------------------- proof
def cmd_proof(a):
    folder(a.slug)
    f, W, shots = final_name(), words(), json.loads(Path("shots.json").read_text())
    if not f.exists():
        stop("no final mp4 yet. Run: ep.py sound")
    rows = []
    add = lambda name, good, text: rows.append(dict(name=name, ok=bool(good), found=text))
    i = json.loads(subprocess.run([PROBE, "-v", "error", "-count_packets", "-show_streams", "-of", "json", str(f)], capture_output=True, check=True).stdout)["streams"]
    vs, au = next(s for s in i if s["codec_type"] == "video"), next((s for s in i if s["codec_type"] == "audio"), None)
    add("size", (vs["width"], vs["height"]) == (1080, 1920), f"{vs['width']}x{vs['height']}")
    add("frame rate", vs["avg_frame_rate"] == "60/1", vs["avg_frame_rate"])
    want = round(shots[-1]["end"] * FPS)
    add("length", abs(int(vs["nb_read_packets"]) - want) <= 2, f"{vs['nb_read_packets']} frames, planned {want}")
    add("sound track", au and abs(float(au["duration"]) - float(vs["duration"])) < 0.1, au and au["duration"])
    L, P = loudness(f)
    add("loudness", abs(L + 14) <= 0.7 and P <= -1, f"{L} LUFS, peak {P} dBFS")
    e = subprocess.run([FF, "-hide_banner", "-nostats", "-i", str(f), "-an", "-vf", "blackdetect=d=0.05:pix_th=0.05,scale=270:-2,freezedetect=n=0.0003:d=0.5", "-f", "null", "-"], capture_output=True, text=True, errors="replace").stderr
    hits = re.findall(r"(black_start:[\d.]+|freeze_start: [\d.]+)", e)
    if spec().get("black_end"):   # a film that ends on black on purpose: only its last 1.2 seconds may be black
        last = json.loads(Path("shots.json").read_text(encoding="utf-8"))[-1]["end"]
        hits = [h for h in hits if float(re.search(r"[\d.]+$", h)[0]) < last - 1.2]
    add("no black or frozen picture", not hits, ", ".join(hits) or "none")
    al = W["aligned"]
    D = float(vs["duration"])
    raw = subprocess.run([FF, "-v", "error", "-f", "lavfi", "-i", f"color=black:s=1080x1920:r=20:d={D}", "-vf", "ass=captions.ass:fontsdir=fonts,crop=1080:400:0:1155,format=gray", "-f", "rawvideo", "-"], capture_output=True, check=True).stdout
    fr = np.frombuffer(raw, "u1").reshape(-1, 400, 1080)
    side, lost = 540, []
    for x in al:
        ink = np.flatnonzero(fr[min(len(fr) - 1, round((x["s"] + x["e"]) / 2 * 20))].max(0) > 40)
        if len(ink):
            side = min(side, ink[0], 1080 - ink[-1])
        else:
            lost.append(x["text"])
    add("captions inside the picture", side >= 60 and not lost, f"narrowest margin {side} px" + (f", not visible: {lost}" if lost else ""))
    fast = [x["text"] for x in al if x["e"] - x["s"] < 0.25]
    add("captions readable", not fast, f"shorter than 0.25 s: {fast}" if fast else "all 0.25 s or longer")
    times = [(x["s"] + x["e"]) / 2 for x in al] + [max(0, D - 0.5), max(0, D - 0.05)]

    def grab(t):
        return subprocess.run([FF, "-v", "error", "-ss", f"{t:.3f}", "-i", str(f), "-frames:v", "1", "-vf", "scale=324:576", "-f", "rawvideo", "-pix_fmt", "rgb24", "-"], capture_output=True).stdout

    with ThreadPoolExecutor(4) as pool:
        pics = list(pool.map(grab, times))
    sheets = []
    for old in Path("out").glob("proof_*.jpg"):
        old.unlink()
    for k in range(0, len(pics), 18):
        part = [q for q in pics[k:k + 18] if len(q) == 324 * 576 * 3]
        t = Path("out") / f"proof_{k // 18 + 1}.jpg"
        subprocess.run([FF, "-y", "-v", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", "324x576", "-r", "1", "-i", "-", "-vf", f"tile=9x{-(-len(part) // 9)}", "-frames:v", "1", "-q:v", "3", str(t)], input=b"".join(part), check=True)
        sheets.append(str(t.resolve()))
    ok = all(r["ok"] for r in rows)
    Path("out/proof.json").write_text(json.dumps(dict(passed=ok, checks=rows, sheets=sheets), ensure_ascii=False, indent=1, default=str), encoding="utf-8")
    for r in rows:
        print(f"  {'ok   ' if r['ok'] else 'WRONG'}  {r['name']}: {r['found']}")
    print("\nOpen every one of these pictures before you say the film is done:\n  " + "\n  ".join(sheets))
    if not ok:
        stop("the film is not ready")
    print("PROOF OK (numbers). The pictures are yours to judge.")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    for name, fn in (("doctor", cmd_doctor), ("engine", cmd_engine), ("new", cmd_new), ("example", cmd_example), ("skill", cmd_skill), ("voice", cmd_voice), ("voices", cmd_voices), ("check", cmd_check), ("look", cmd_look), ("film", cmd_film), ("score", cmd_score), ("draft", cmd_draft), ("finish", cmd_finish), ("beauty", cmd_beauty), ("sound", cmd_sound), ("proof", cmd_proof)):
        q = sub.add_parser(name)
        if name == "engine":
            q.add_argument("folder")
        elif name not in ("skill", "doctor"):
            q.add_argument("slug")
        if name == "look":
            q.add_argument("--shot")
        if name in ("film", "sound"):
            q.add_argument("--half", action="store_true", help="540x960 draft, about four times faster")
        q.set_defaults(fn=fn)
    a = ap.parse_args()
    a.fn(a)


if __name__ == "__main__":
    main()
