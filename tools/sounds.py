"""sounds.py - every sound of the studio, made here from numbers (numpy only). Nothing is recorded or copied, so nobody can claim it: CC0.

  python tools/sounds.py          writes assets/sounds/*.wav and assets/music/*.mp3 again

Your own sounds: put name.wav or name.mp3 into assets/sounds (or assets/music) and use the file name in episode.json.
"""
import shutil, subprocess, sys, wave
from pathlib import Path
import numpy as np

HERE = Path(__file__).resolve().parents[1] / "assets"
SR = 48000
KINDS = (".wav", ".mp3", ".ogg", ".m4a")


def catalog():
    return {p.stem: p for p in sorted((HERE / "sounds").glob("*")) if p.suffix.lower() in KINDS}


def tracks():
    return [p for p in sorted((HERE / "music").glob("*")) if p.suffix.lower() in KINDS]


def track(name):
    return next((p for p in tracks() if p.stem.startswith(str(name))), None)


# ---------------------------------------------------------------- building blocks
T = lambda d: np.arange(int(d * SR)) / SR
RNG = np.random.default_rng(7)
noise = lambda d: RNG.uniform(-1, 1, int(d * SR))
fall = lambda d, k: np.exp(-T(d) * k)


def tone(f, d, shape="sin"):
    """f = a number or one frequency per sample"""
    p = 2 * np.pi * np.cumsum(np.broadcast_to(np.asarray(f, float), int(d * SR))) / SR
    s = np.sin(p)
    return {"sin": s, "tri": 2 / np.pi * np.arcsin(s), "soft": np.tanh(2.2 * s), "saw": sum(np.sin(k * p) / k for k in range(1, 9)) * 0.55}[shape]


def band(x, lo, hi):
    F = np.fft.rfft(x)
    q = np.fft.rfftfreq(len(x), 1 / SR)
    return np.fft.irfft(F / (1 + (lo / np.maximum(q, 1)) ** 4) / (1 + (q / hi) ** 4), len(x))


def lay(d, *parts):
    """parts = (start in seconds, samples)"""
    y = np.zeros(int(d * SR))
    for at, x in parts:
        i = int(at * SR)
        x = x[:max(0, len(y) - i)]
        y[i:i + len(x)] += x
    return y


def room(x, tail=0.35, wet=0.25):
    n = int(tail * SR)
    h = np.random.default_rng(3).normal(size=n) * np.exp(-np.arange(n) / n * 6)
    size = len(x) + n
    w = np.fft.irfft(np.fft.rfft(x, size) * np.fft.rfft(h, size), size)
    return np.pad(x, (0, n)) + wet * w / max(1e-6, np.abs(w).max()) * np.abs(x).max()


hit = lambda f, d, k=14, shape="sin": tone(f, d, shape) * fall(d, k)
bell = lambda f, d, k=5: sum(a * hit(f * m, d, k * (1 + 0.6 * i)) for i, (m, a) in enumerate([(1, 1), (2.01, 0.5), (2.76, 0.35), (5.4, 0.18)]))
knock = lambda f=190: band(noise(0.22) * fall(0.22, 60), 120, 2400) * 1.5 + hit(f, 0.22, 32) + 0.5 * hit(f * 2.3, 0.22, 48)


def sounds():
    S = {}
    S["boom"] = room(np.tanh(2.4 * tone(38 + 70 * np.exp(-T(1.4) * 9), 1.4) * fall(1.4, 3.2)) + lay(1.4, (0, band(noise(0.1) * fall(0.1, 60), 80, 1800))), 0.6, 0.3)
    S["bonk"] = room(hit(420 + 260 * np.exp(-T(0.35) * 40), 0.35, 16, "tri") + 0.6 * hit(910, 0.35, 26) + lay(0.35, (0, band(noise(0.02), 800, 5000))), 0.12, 0.15)
    S["boing"] = tone(170 + 120 * T(0.9) + 60 * np.sin(2 * np.pi * (16 - 7 * T(0.9)) * T(0.9)), 0.9, "soft") * fall(0.9, 3.5)
    S["pop"] = hit(320 + 900 * T(0.12) / 0.12, 0.12, 24)
    S["blip"] = hit(880, 0.09, 26, "tri")
    S["ding"] = bell(1320, 1.3)
    S["correct"] = lay(1.3, (0, bell(880, 0.9)), (0.13, bell(1318, 1.1)))
    S["wrong"] = np.tanh(1.8 * lay(0.75, (0, tone(155, 0.26, "saw")), (0.34, tone(116, 0.40, "saw")))) * 0.8
    S["coin"] = lay(0.8, (0, hit(988, 0.1, 12, "tri")), (0.07, hit(1319, 0.7, 6, "tri")))
    S["coins"] = lay(1.4, *[(0.045 * i + 0.02 * RNG.random(), 0.5 * bell(2100 + 1500 * RNG.random(), 0.35, 14)) for i in range(26)])
    S["cash"] = lay(1.3, (0, band(noise(0.07) * fall(0.07, 40), 900, 7000)), (0.09, band(noise(0.06) * fall(0.06, 50), 600, 5000)), (0.17, bell(2093, 1.1, 4)), (0.17, 0.6 * bell(2637, 1.1, 4)))
    S["whoosh"] = band(noise(0.55), 500, 3800) * np.sin(np.pi * T(0.55) / 0.55) ** 2.4
    S["swish"] = band(noise(0.22), 1400, 8000) * np.sin(np.pi * T(0.22) / 0.22) ** 2
    S["slide_up"] = tone(300 * 2 ** (2 * T(0.6) / 0.6), 0.6) * np.minimum(1, (0.6 - T(0.6)) * 12)
    S["slide_down"] = tone(1300 * 2 ** (-2.4 * T(0.8) / 0.8), 0.8) * np.minimum(1, (0.8 - T(0.8)) * 9)
    wah = lambda f, d: band(tone(f * (1 - 0.03 * T(d) / d) * (1 + 0.012 * np.sin(2 * np.pi * 6 * T(d))), d, "saw"), 200, 1500) * np.minimum(1, np.minimum(T(d) * 25, (d - T(d)) * 12))
    S["sad_trombone"] = room(lay(2.5, (0, wah(311, 0.36)), (0.42, wah(294, 0.36)), (0.84, wah(277, 0.36)), (1.26, wah(262, 1.15))), 0.3, 0.12)
    S["tada"] = room(lay(1.7, *[(0, 0.4 * wah(f, 0.18)) for f in (392, 523, 659)], *[(0.24, 0.4 * wah(f, 1.3)) for f in (523, 659, 784, 1046)]), 0.4, 0.15)
    S["drum_roll"] = room(lay(1.7, *[(0.045 * i, (0.3 + 0.7 * i / 30) * band(noise(0.09) * fall(0.09, 45), 180, 5000)) for i in range(31)], (1.42, band(noise(0.28) * fall(0.28, 14), 200, 9000) * 1.6)), 0.25, 0.1)
    S["rimshot"] = room(lay(1.2, (0, knock(230)), (0.16, knock(170)), (0.36, band(noise(0.8) * fall(0.8, 7), 3000, 12000))), 0.2, 0.1)
    S["crickets"] = lay(1.8, *[(a + 0.055 * i, 0.6 * tone(4300 + 60 * a, 0.035) * np.sin(np.pi * T(0.035) / 0.035)) for a in (0.05, 0.65, 1.25) for i in range(5)])
    S["knock_one"] = room(knock(), 0.35, 0.22)
    S["knock_three"] = room(lay(1.2, (0, knock()), (0.34, 0.92 * knock(185)), (0.68, 1.05 * knock(180))), 0.45, 0.25)
    S["heartbeat"] = lay(1.9, *[(a + b, k * np.tanh(2 * hit(58, 0.3, 14))) for a in (0, 0.95) for b, k in ((0, 1), (0.24, 0.7))])
    S["scare"] = room(np.tanh(1.7 * (sum(tone(f * (1 + 0.01 * np.sin(2 * np.pi * 9 * T(1.3) + f)), 1.3, "saw") for f in (622, 659, 698, 932)) * 0.4 + band(noise(1.3), 300, 6000) * fall(1.3, 6))) * fall(1.3, 2.2), 0.7, 0.25)
    S["ghost"] = room(tone(520 + 180 * np.sin(2 * np.pi * 0.45 * T(2)) + 9 * np.sin(2 * np.pi * 5.5 * T(2)), 2) * np.sin(np.pi * T(2) / 2) + 0.25 * band(noise(2), 700, 2400) * np.sin(np.pi * T(2) / 2), 0.9, 0.4)
    S["thunder"] = room(band(noise(2.4), 25, 420) * (fall(2.4, 1.7) + 0.6 * np.exp(-((T(2.4) - 0.5) / 0.12) ** 2)) * 3 + lay(2.4, (0, band(noise(0.18) * fall(0.18, 25), 900, 9000))), 0.8, 0.3)
    S["splash"] = band(noise(1.1), 350, 6500) * (fall(1.1, 5) + 0.35 * np.exp(-((T(1.1) - 0.35) / 0.16) ** 2)) * np.minimum(1, T(1.1) * 60)
    S["glass"] = lay(1.1, (0, band(noise(0.08) * fall(0.08, 45), 2500, 15000)), *[(0.02 + 0.5 * RNG.random() ** 2, 0.45 * bell(2600 + 4200 * RNG.random(), 0.4, 15)) for _ in range(24)])
    S["crash"] = room(band(noise(1.2) * fall(1.2, 5), 90, 5000) + lay(1.2, (0, np.tanh(2 * hit(70, 0.5, 9))), (0.12, knock(120)), (0.27, 0.8 * knock(150)), (0.45, 0.5 * knock(200))), 0.4, 0.2)
    S["magic"] = room(lay(1.5, *[(0.055 * i, 0.5 * bell(f, 0.8, 7)) for i, f in enumerate([1046, 1318, 1568, 2093, 2637, 3136, 4186])]), 0.5, 0.25)
    S["typing"] = lay(1.2, *[(0.085 * i + 0.03 * RNG.random(), (0.6 + 0.4 * RNG.random()) * band(noise(0.03) * fall(0.03, 130), 1300, 8000)) for i in range(13)])
    S["siren"] = tone(780 + 230 * np.sin(2 * np.pi * 1.1 * T(1.9)), 1.9, "soft") * np.minimum(1, np.minimum(T(1.9) * 8, (1.9 - T(1.9)) * 5))
    S["alarm"] = lay(1.0, *[(0.25 * i, tone(1480 if i % 2 else 1180, 0.2, "soft")) for i in range(4)])
    S["riser"] = (band(noise(1.6), 400, 7000) * 0.5 + tone(140 * 2 ** (2.6 * T(1.6) / 1.6), 1.6, "tri")) * (T(1.6) / 1.6) ** 2
    S["record_stop"] = tone(420 * np.exp(-T(0.7) * 4.5) + 30, 0.7, "saw") * np.minimum(1, (0.7 - T(0.7)) * 8)
    return S


def music():
    """Four quiet beds of 64 seconds. note 0 = A at 220 Hz"""
    hz = lambda n: 220 * 2 ** (n / 12)
    pluck = lambda n, d=0.5, k=9: hit(hz(n), d, k, "tri") + 0.35 * hit(hz(n + 12), d, k * 1.5)
    bass = lambda n, d=0.55: np.tanh(1.5 * hit(hz(n - 24), d, 5))
    pad = lambda n, d: (tone(hz(n), d, "tri") + tone(hz(n) * 1.004, d, "tri")) * 0.5 * np.minimum(1, np.minimum(T(d) * 1.2, (d - T(d)) * 1.2))
    hat = lambda: band(noise(0.05) * fall(0.05, 80), 6000, 14000)
    D, M = 64.0, {}
    q, P = 0.25, []
    for b in range(64):       # sneaky plucks
        root = [0, 0, 5, 7][b // 4 % 4]
        P += [(b, bass(root)), (b + 0.5, 0.6 * bass(root + 7))] + [(b + q * i, (0.5 if i % 2 else 0.8) * pluck(root + s)) for i, s in enumerate([12, 15, 19, 14] if b % 2 else [12, 19, 15, 18])] + [(b + 0.5, 0.25 * hat())]
    M["01_sneaky"] = lay(D, *P)
    P = []
    for b in range(16):       # dark, for ghost stories
        P += [(b * 4, 0.8 * pad([-12, -12, -16, -13][b % 4], 4.6)), (b * 4, 0.5 * pad([-5, -4, -9, -6][b % 4], 4.6)), (b * 4 + 2.5, 0.35 * room(pluck([15, 12, 14, 11][b % 4], 1.4, 3), 0.9, 0.4))]
    M["02_dark"] = lay(D, *P) + 0.12 * band(noise(D), 60, 300)
    P = []
    for b in range(128):      # chase, two beats a second
        root = [0, 0, 3, -2][b // 8 % 4]
        P += [(b / 2, np.tanh(2 * hit(50 + 60 * np.exp(-T(0.2) * 30), 0.2, 14))), (b / 2 + q, 0.5 * hat())] + [(b / 2 + 0.125 * i, 0.55 * bass(root + (12 if i == 3 else 0), 0.16)) for i in range(4)] + ([(b / 2, 0.45 * pluck(root + [12, 15, 19, 22][b // 2 % 4], 0.35, 11))] if b % 2 else [])
    M["03_chase"] = lay(D, *P)
    P = []
    for b in range(32):       # warm and calm
        c = [[0, 4, 7], [-3, 0, 4], [5, 9, 12], [7, 11, 14]][b // 2 % 4]
        P += [(b * 2, 0.35 * pad(n, 2.3)) for n in c] + [(b * 2, 0.7 * bass(c[0], 1.4))] + [(b * 2 + 0.5 * i, 0.5 * pluck(c[i % 3] + 12, 0.9, 5)) for i in range(4)]
    M["04_warm"] = lay(D, *P)
    return M


def save(path, x):
    x = np.asarray(x, float)
    n = min(480, len(x) // 4)
    x[-n:] *= np.linspace(1, 0, n)
    with wave.open(str(path), "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
        w.writeframes((x / np.abs(x).max() * 0.89 * 32767).astype("<i2").tobytes())


if __name__ == "__main__":
    for d in ("sounds", "music"):
        (HERE / d).mkdir(parents=True, exist_ok=True)
    for k, x in sounds().items():
        save(HERE / "sounds" / f"{k}.wav", x)
    for k, x in music().items():
        t = HERE / "music" / f"_{k}.wav"
        save(t, x)
        subprocess.run([shutil.which("ffmpeg") or "ffmpeg", "-y", "-v", "error", "-i", str(t), "-b:a", "128k", str(HERE / "music" / f"{k}.mp3")], check=True)
        t.unlink()
    print(f"{len(catalog())} sounds, {len(tracks())} music tracks")
