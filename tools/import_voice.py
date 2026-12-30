#!/usr/bin/env python3
"""import_voice.py - use speech made by hand in Google AI Studio (or any other tool) in an episode.

  python tools/import_voice.py <slug> <file.wav> n1 n2 n3 ...

The file holds these lines in this order, with a clear pause between them. The script cuts it at the pauses, checks every piece
with Whisper against the text in episode.json, finds the time of every word and writes vo/<id>.mp3 + vo/<id>.json.
Then give the voice in episode.json the name "import" (pitch "+0Hz") and run: ep.py voice <slug>
"""
import argparse, json, re, subprocess, sys
from difflib import SequenceMatcher
from pathlib import Path
import numpy as np
sys.path.insert(0, str(Path(__file__).resolve().parent))
import ep

SR = 24000
bare = lambda t: re.sub(r"[\s|]", "", t)


def pieces(y, n):
    """n pieces: cut in the n-1 longest silences"""
    h = SR // 100
    e = np.sqrt(np.convolve(y ** 2, np.ones(h) / h, "same")[::h])
    loud = np.flatnonzero(e > 0.03 * np.percentile(e, 98))
    a, b = loud[0], loud[-1] + 1
    gaps = sorted(((q - p, p + 1, q) for p, q in zip(loud, loud[1:]) if q - p > 12), reverse=True)[:n - 1]
    if len(gaps) < n - 1:
        ep.stop(f"found {len(gaps) + 1} pieces, need {n}: make the pauses between the lines longer")
    cut = sorted(gaps, key=lambda g: g[1])
    st, en = [a] + [g[2] for g in cut], [g[1] for g in cut] + [b]
    print("shortest pause used as a cut %.2f s" % (min((g[0] for g in cut), default=0) / 100))
    return [(max(0, s - 6) * h, min(len(y), (t + 10) * h)) for s, t in zip(st, en)]


def silences(z):
    """[start, end] in seconds of every pause of 0.15 s or more inside a piece"""
    h = SR // 100
    e = np.sqrt(np.convolve(z ** 2, np.ones(h) / h, "same")[::h])
    loud = np.flatnonzero(e > 0.03 * np.percentile(e, 98))
    return [((p + 1) / 100, q / 100) for p, q in zip(loud, loud[1:]) if q - p > 15]


def tighten(z, most):
    """shorten the pauses inside a line; the cut lies in the middle of the silence, joined with a 20 ms cross-fade"""
    f = SR // 50
    for p, q in reversed(silences(z)):
        if q - p > most and p > 0.05 and q < len(z) / SR - 0.12:
            a, b = int((p + most / 2) * SR), int((q - most / 2) * SR)
            r = np.linspace(0, 1, f, dtype="f4")
            z = np.concatenate([z[:a - f], z[a - f:a] * (1 - r) + z[b - f:b] * r, z[b:]])
    return z


def letters(text, words, dur):
    """one [start, end] for every letter of text, from the words Whisper heard"""
    ht, hs = "", []
    for s, e, w in words:
        w = bare(w)
        for i, c in enumerate(w):
            ht += c
            hs.append((s + (e - s) * i / len(w), s + (e - s) * (i + 1) / len(w)))
    at = [None] * len(text)
    for m in SequenceMatcher(None, text, ht, autojunk=False).get_matching_blocks():
        for k in range(m.size):
            at[m.a + k] = hs[m.b + k]
    known = [(-1, words[0][0] if words else 0)] + [(i, x[0]) for i, x in enumerate(at) if x] + [(len(text), words[-1][1] if words else dur)]
    xs, ts = zip(*known)
    t = np.maximum.accumulate(np.interp(np.arange(len(text) + 1), xs, ts))
    return [[float(p), float(max(q, p + 0.01))] for p, q in zip(t, t[1:])], SequenceMatcher(None, text, ht, autojunk=False).ratio()


def by_words(y, M, texts):
    """pieces cut where the words of one line end and the next begin: right even when a pause inside a line is longer than one between lines"""
    z16 = np.interp(np.arange(0, len(y), SR / 16000), np.arange(len(y)), y).astype("f4")
    seg, _ = M.transcribe(z16, language="th", word_timestamps=True, beam_size=5)
    words = [(w.start, w.end, w.word) for s in seg for w in s.words]
    t, same = letters("".join(texts), words, len(y) / SR)
    quiet, cut, n = [(p, q) for p, q in silences(y) if q - p > 0.22], [], 0
    for x in texts[:-1]:
        n += len(x)
        at = (t[n - 1][1] + t[n][0]) / 2
        near = [g for g in quiet if (not cut or g[0] > cut[-1][1]) and abs((g[0] + g[1]) / 2 - at) < 1.6]
        if not near:
            return None
        cut.append(max(near, key=lambda g: (g[1] - g[0]) - 1.5 * max(0, abs((g[0] + g[1]) / 2 - at) - (g[1] - g[0]) / 2)))
    h = SR // 100
    e = np.sqrt(np.convolve(y ** 2, np.ones(h) / h, "same")[::h])
    loud = np.flatnonzero(e > 0.03 * np.percentile(e, 98))
    st, en = [loud[0] / 100] + [q for _, q in cut], [p for p, _ in cut] + [loud[-1] / 100]
    print(f"whole file matches the text {same:.0%}")
    return [(int(max(0, a - 0.06) * SR), int(min(len(y), (b + 0.10) * SR))) for a, b in zip(st, en)]


def main():
    A = argparse.ArgumentParser(description="cut hand-made speech into the lines of an episode")
    A.add_argument("slug"); A.add_argument("wav"); A.add_argument("ids", nargs="+")
    A.add_argument("--tight", type=float, default=0, help="longest pause allowed inside a line, seconds (the words keep their speed)")
    A.add_argument("--keep", default="", help="lines whose pauses stay as spoken, for example n10,m1")
    o = A.parse_args()
    slug, src, ids, keep = o.slug, Path(o.wav).resolve(), o.ids, o.keep.split(",")
    ep.folder(slug)
    E = ep.spec()
    L = {x["id"]: x for x in E["lines"]}
    y = np.frombuffer(subprocess.run([ep.FF, "-v", "error", "-i", str(src), "-ac", "1", "-ar", str(SR), "-f", "f32le", "-"], capture_output=True, check=True).stdout, "<f4")
    from faster_whisper import WhisperModel
    M = WhisperModel("small", device="cpu", compute_type="int8", cpu_threads=4)
    Path("vo").mkdir(exist_ok=True)
    bad = 0
    for i, (a, b) in zip(ids, by_words(y, M, [bare(ep.text_parts(L[i]["text"])[0]) for i in ids]) or pieces(y, len(ids))):
        clean, _, _ = ep.text_parts(L[i]["text"])
        z = y[a:b]
        if o.tight and i not in keep:
            z = tighten(z, o.tight)
        z16 = np.interp(np.arange(0, len(z), SR / 16000), np.arange(len(z)), z).astype("f4")
        best = None
        for hint in (clean, None):  # the hint can make Whisper skip words, so a second try goes without it
            seg, _ = M.transcribe(z16, language="th", word_timestamps=True, initial_prompt=hint, beam_size=5)
            words = [(w.start, w.end, w.word) for s in seg for w in s.words]
            t, same = letters(bare(clean), words, len(z) / SR)
            if best is None or same > best[1]:
                best = t, same, words
            if same > 0.95:
                break
        t, same, words = best
        quiet = silences(z)
        t = [[next((float(q) for p, q in quiet if p - 0.10 <= u < q), u), v] for u, v in t]  # a word never starts inside a pause
        t = [[u, max(v, u + 0.01)] for u, v in t]
        subprocess.run([ep.FF, "-v", "error", "-y", "-f", "f32le", "-ar", str(SR), "-ac", "1", "-i", "-", "-b:a", "192k", f"vo/{i}.mp3"], input=z.astype("<f4").tobytes(), check=True)
        Path(f"vo/{i}.json").write_text(json.dumps(dict(key=["import", "+0Hz", clean], wb=[[p, q, c] for (p, q), c in zip(t, bare(clean))]), ensure_ascii=False), encoding="utf-8")
        bad += same < 0.75
        print(f"{'ok   ' if same >= 0.75 else 'CHECK'} {i:<5}{len(z) / SR:5.2f} s  same {same:.0%}  heard: {''.join(w[2] for w in words)}")
    print("Listen to the lines marked CHECK before you go on." if bad else "All lines match the text.")


if __name__ == "__main__":
    main()
