"""Measures what a small model cannot judge by eye, shot by shot, and names the line that fixes it. Used by `ep.py beauty`.
The idea of measured limits (motion, stillness, brightness, hues) comes from the Ricks Clips Style Kit (MIT, caesarscales); the code and the limits here are ours, set on finished films."""
import subprocess
import numpy as np

W, H, RATE = 90, 160, 15


def frames(ff, film):
    r = subprocess.run([ff, "-v", "error", "-i", str(film), "-vf", f"fps={RATE},scale={W}:{H}:flags=area", "-f", "rawvideo", "-pix_fmt", "rgb24", "-"], capture_output=True, check=True).stdout
    return np.frombuffer(r, np.uint8).reshape(-1, H, W, 3)


def hues(rgb):
    x = rgb.reshape(-1, 3).astype("f4") / 255
    hi, lo = x.max(1), x.min(1)
    d = hi - lo
    ok = (d > 0.16) & (hi > 0.22)
    if ok.sum() < 20:
        return np.zeros(12)
    x, hi, d = x[ok], hi[ok], d[ok]
    h = np.select([x[:, 0] == hi, x[:, 1] == hi], [((x[:, 1] - x[:, 2]) / d) % 6, (x[:, 2] - x[:, 0]) / d + 2], (x[:, 0] - x[:, 1]) / d + 4)
    return np.bincount((h * 2).astype(int) % 12, minlength=12) / len(rgb.reshape(-1, 3))


def look(f):
    """one frame -> brightness, burnt, black, hue families, plain part of the background"""
    g = f.astype("f4") @ np.array([0.299, 0.587, 0.114], "f4")
    b = g[:int(H * 0.60)]
    k = 10
    b = b[:b.shape[0] // k * k].reshape(-1, k, W // k, k).std((1, 3))
    return g.mean() / 255, (f.min(2) > 247).mean(), (g < 14).mean(), int((hues(f) > 0.02).sum()), (b < 3.0).mean()


def measure(ff, film, shots, captions=False):
    F = frames(ff, film)
    rows, before = [], None
    keep = np.ones((H, W), bool)
    if captions:
        keep[int(0.60 * H):int(0.84 * H)] = False
    for s in shots:
        a, b = int(np.ceil(s["start"] * RATE + 0.5)), int(np.floor(s["end"] * RATE - 0.5))
        X = F[a:max(b, a + 2)]
        d = np.abs(X[1:].astype("i2") - X[:-1]).max(3)[:, keep]
        area = (d > 5).mean(1)
        still = run = 0
        for q in area < 0.03:
            run = run + 1 if q else 0
            still = max(still, run)
        L = np.array([look(X[int(k * (len(X) - 1))]) for k in (0.15, 0.5, 0.85)])
        mid = X[len(X) // 2]
        thumb = mid[:int(H * 0.6)].reshape(6, 16, 6, 15, 3).mean((1, 3))
        rows.append(dict(id=s["id"], len=s["end"] - s["start"], moving=float(np.median(area)), still=still / RATE, light=L[:, 0].mean(), burnt=L[:, 1].max(), black=L[:, 2].max(), hues=int(np.median(L[:, 3])), plain=L[:, 4].mean(),
                         change=float(np.abs(thumb - before).mean() / 255) if before is not None else 1.0))
        before = thumb
    return rows
