"""clics.py FILE [all]: what the robot's "wav FILE" kept. For each mark: the level before and after, the sharpest corner within
60 ms against the usual ones of the same track in the second around (above 3: listen there), the holes. With "all": the corners
of the whole take that no onset explains."""
import sys, numpy as np
f = sys.argv[1]
names, marks = [], []
for l in open(f + ".txt", encoding="utf8", errors="replace"):
    a, _, b = l.strip().partition(" ")
    if a == "voie": names.append(b)
    elif a.isdigit(): marks.append((int(a), b))
n = len(names)
x = np.memmap(f + ".raw", dtype="<f4", mode="r")
x = x[: len(x) // (2 * n) * 2 * n].reshape(-1, n, 2)
db = lambda v: 20 * np.log10(np.sqrt(np.mean(np.square(v, dtype="f8")) + 1e-14) / 5)
def corner(v):  # how far a sample is from the line its neighbours draw
    return np.abs(v[2:-2] - (4 * (v[1:-3] + v[3:-1]) - v[:-4] - v[4:]) / 6)
print("%s : %.1f s, %d voies, crête master %.2f V" % (f.split("/")[-1], len(x) / 48000, n, np.abs(x[:, 0]).max()))
for at, w in marks:
    out = []
    for k in range(n):
        a = np.array(x[max(0, at - 24000): at + 24000, k].sum(1))
        if len(a) < 48000: continue
        c = corner(a)
        near, far = c[24000 - 200: 24000 + 2900], np.r_[c[:23000], c[28000:]]
        r = near.max() / (np.percentile(far, 99.99) + 1e-3)
        b, d = db(a[12000:24000]), db(a[26000:44000])
        if r > 3 or abs(d - b) > 9 and max(b, d) > -40: out.append("%s %.0f>%.0f dB%s" % (names[k], b, d, " COIN x%.1f (%.2f V)" % (r, near.max()) if r > 3 else ""))
    print("%7.2f s %-34s %s" % (at / 48000, w, " ; ".join(out)))
if len(sys.argv) > 2:
    for k in range(n):
        a = np.array(x[:, k].sum(1)); c = corner(a); m = len(c) // 480
        if np.abs(a).max() < 0.01: continue
        c = c[: m * 480].reshape(m, 480).max(1)
        e = np.sqrt(np.mean(a[: m * 480].reshape(m, 480) ** 2, 1)) + 1e-3
        env = np.array([np.median(c[max(0, i - 50): i + 50]) for i in range(m)]) + 2e-3
        top = np.sort(c)[int(m * .98)]
        odd = [i for i in np.argsort(-c / env)[:60] if c[i] > 12 * env[i] and c[i] > 1.5 * top and c[i] > .15]
        if odd: print("  coins %s : %s" % (names[k], ", ".join("%.2f s (%.2f V, x%.0f)" % (i / 100, c[i], c[i] / env[i]) for i in sorted(odd)[:12])))
        q = db(a); s = [i for i in range(m - 100) if (e[i:i + 100] < .003).all()]
        if s and k == 0: print("  trous du master : %d s environ" % (len(s) / 100))
