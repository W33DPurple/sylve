"""compare.py A B: two patch.json (what was saved, what a session opened again saves), what differs, machine by machine."""
import json, sys
a, b = (json.load(open(f, encoding="utf8")) for f in sys.argv[1:3])
out = []
def d(x, y, p):
    if type(x) in (int, float) and type(y) in (int, float):
        if abs(x - y) > 1e-5 * max(1, abs(y)): out.append((p, x, y))
    elif type(x) != type(y): out.append((p, x, y))
    elif isinstance(x, dict):
        for k in sorted(set(x) | set(y)): d(x.get(k), y.get(k), p + "/" + k)
    elif isinstance(x, list):
        if p.endswith("/params") and all(isinstance(q, dict) and "id" in q and "value" in q for q in x + y): x, y = ({str(q["id"]): q["value"] for q in v} for v in (x, y)); return d(x, y, p)
        for i in range(max(len(x), len(y))): d(x[i] if i < len(x) else None, y[i] if i < len(y) else None, p + "/%d" % i)
    elif isinstance(x, str) and x != y and len(x) > 60:
        p1, p2 = x.split(), y.split(); w = [i for i in range(max(len(p1), len(p2))) if p1[i:i+1] != p2[i:i+1]]
        out.append((p + " mot %d (%d)" % (w[0] if w else -1, len(w)), " ".join(p1[w[0]:w[0]+1]) if w else "", " ".join(p2[w[0]:w[0]+1]) if w else ""))
    elif x != y: out.append((p, x, y))
A, B = ({m["id"]: m for m in v["modules"]} for v in (a, b))
for i in sorted(set(A) | set(B)):
    n = (A.get(i) or B.get(i))["model"]; k = len(out)
    if i not in A or i not in B: print("%s : seulement %s" % (n, "avant" if i in A else "après")); continue
    d(A[i], B[i], "")
    if out[k:]: print("%s : %d" % (n, len(out) - k))
    for p, x, y in out[k:][:12]: print("   %s : %s > %s" % (p, str(x)[:70], str(y)[:70]))
k = len(out)
d({q: v for q, v in a.items() if q != "modules"}, {q: v for q, v in b.items() if q != "modules"}, "")
for p, x, y in out[k:]: print("session %s : %s > %s" % (p, str(x)[:80], str(y)[:80]))
print("%d écarts" % len(out))
