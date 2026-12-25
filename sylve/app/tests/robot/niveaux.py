"""niveaux.py FILE [pas_s]: the level of each track, dB, a column each step."""
import sys, numpy as np
f = sys.argv[1]; s = float(sys.argv[2]) if len(sys.argv) > 2 else .5
names = [l.split(" ", 1)[1].strip() for l in open(f + ".txt", encoding="utf8", errors="replace") if l.startswith("voie ")]
n = len(names); x = np.memmap(f + ".raw", dtype="<f4", mode="r"); x = x[: len(x) // (2 * n) * 2 * n].reshape(-1, n, 2)
h = int(48000 * s); m = len(x) // h
print("pas %.2f s" % s)
for k in range(n):
    r = [20 * np.log10(np.sqrt(np.mean(np.square(np.array(x[i * h:(i + 1) * h, k]), dtype="f8"))) / 5 + 1e-6) for i in range(m)]
    print("%-9s" % names[k][:9] + " ".join("%4s" % ("." if v < -60 else "%.0f" % v) for v in r))
