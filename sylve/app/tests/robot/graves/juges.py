"""juges.py : ce que joue.py ne lit pas à l'écran (WAV, sessions, fichiers). jID(dossier, sortie) -> [(juste, vu)...] ; None = pas jugeable."""
import glob, hashlib, json, os, re, struct, subprocess
import numpy as np

TAR = os.environ.get("SystemRoot", "C:/Windows") + "/System32/tar.exe"  # it reads zstd


def names(f):
    """The files of an archive .vcv."""
    return subprocess.run([TAR, "-tf", f], capture_output=True, text=True, encoding="utf8", errors="replace").stdout.splitlines()


def inside(f, name):
    for n in ("./" + name, name):
        r = subprocess.run([TAR, "-xOf", f, n], capture_output=True)
        if r.returncode == 0 and r.stdout:
            return r.stdout
    return b""


def patch(f):
    b = open(f, "rb").read(1)
    return json.loads((open(f, "rb").read() if b == b"{" else inside(f, "patch.json")).decode("utf8"))


def machine(p, model, nth=0):
    return [m for m in p["modules"] if m["model"] == model][nth]


def wav(f):
    """Rate, samples (n, channels), 1 = full scale."""
    b = open(f, "rb").read()
    form, ch, rate, _, _, bits = struct.unpack("<HHIIHH", b[20:36])
    at = b.find(b"data", 12) + 8
    if form == 3 or bits == 32:
        x = np.frombuffer(b[at:at + (len(b) - at) // 4 * 4], "<f4").astype("f8")
    elif bits == 24:
        u = np.frombuffer(b[at:at + (len(b) - at) // 3 * 3], "u1").reshape(-1, 3).astype("i4")
        x = ((u[:, 0] << 8 | u[:, 1] << 16 | u[:, 2] << 24) >> 8) / 8388607.0
    else:
        x = np.frombuffer(b[at:at + (len(b) - at) // 2 * 2], "<i2") / 32768.0
    return rate, x[:len(x) // ch * ch].reshape(-1, ch)


def ear(d, name="oreille"):
    """What `wav @/NAME` wrote: {voice: (n, 2) V}, [(frame, mark)]."""
    lines = open("%s/%s.txt" % (d, name), encoding="utf8").read().splitlines()
    v = [l[5:].strip() for l in lines if l.startswith("voie ")]
    marks = [(int(l.split(" ", 1)[0]), l.split(" ", 1)[1].strip()) for l in lines if l[:1].isdigit()]
    x = np.fromfile("%s/%s.raw" % (d, name), "<f4")
    x = x[:len(x) // (2 * len(v)) * 2 * len(v)].reshape(-1, len(v), 2)
    return {n: x[:, i] for i, n in reversed(list(enumerate(v)))}, marks


def db(x):
    return float(20 * np.log10(np.sqrt(np.mean(np.square(np.asarray(x, "f8")))) + 1e-9)) if len(x) else -180.0


def values(out, name):
    """The numbers of the lines `valeur`, in order."""
    return [float(x) for x in re.findall(re.escape(name) + r" = .*?\(([-\d.e+]+)\)\s*$", out, re.M)]


# ------------------------------------------------------------------ the graves
def j008_2(d, out):
    f = sorted(glob.glob(d + "/d/Sessions/Automatic copies/*.vcv"))
    if not f:
        return [(None, "aucune copie automatique")]
    with_rec = [g for g in f if any(m["model"] == "Recolte" for m in patch(g)["modules"])]
    if not with_rec:
        return [(None, "aucune copie avec RECOLTE")]
    g = with_rec[-1]
    n = [x for x in names(g) if x.endswith("track1.wav")]
    return [(bool(n), "%s : %s" % (os.path.basename(g), n[0] if n else "pas de track1.wav, la boucle n'y est pas"))]


def j008_4(d, out):
    f = glob.glob(d + "/d/Recordings/*MASTER*.wav")
    if not f:
        return [(None, "aucun WAV du master")]
    rate, x = wav(sorted(f)[0])
    s = [db(x[k * rate:(k + 1) * rate]) for k in range(len(x) // rate)]
    return [(max(s[-3:-1]) > -50, "WAV de %.1f s, dB par seconde : %s" % (len(x) / rate, " ".join("%.0f" % v for v in s)))]


def j008_5(d, out):
    try:
        a, b = (machine(patch(d + "/" + n), "Pollen") for n in ("avant.vcv", "apres.vcv"))
    except IndexError:
        return [(False, "POLLEN n'est pas revenue")]
    v = values(out, "Morph A → B")
    return [(json.dumps(a["params"], sort_keys=True) == json.dumps(b["params"], sort_keys=True), "réglages comme avant de partir"),
            (True, "valeurs lues %s" % v)]


def j038_1(d, out):
    f = sorted(glob.glob(d + "/d/PushRack/atelier/ATELIER_*.wav"))
    if not f or max(map(os.path.getmtime, f)) < os.path.getmtime(d + "/s1.txt"):
        return [(None, "le deuxième RENDER n'a rien écrit")]
    return [(len(f) >= 2, "%d WAV après deux RENDER de deux séances : %s" % (len(f), ", ".join(map(os.path.basename, f))))]


def pitches(m, k):
    """The notes of the phrase k of CHANT, as it writes them: its text without the settings."""
    p = dict(re.findall(r" P(\d+),(.*?)(?= [A-Z]\d|$)", m["data"]["chant"], re.S))
    return p.get(str(k), "")


def j018_1(d, out):
    a, b = (pitches(machine(patch(d + "/" + n), "Chant"), 0) for n in ("essai.vcv", "reference.vcv"))
    if len(b) < 4:
        return [(None, "la prise de référence est vide : « %s »" % b)]
    return [(a == b, "phrase « %s » ; attendue « %s »" % (a[:110], b[:110]))]


def j019_2(d, out):
    a, b = (machine(patch(d + "/" + n), "Chant") for n in ("avant.vcv", "apres.vcv"))
    one, two = (pitches(a, 0), pitches(b, 0)), (pitches(a, 1), pitches(b, 1))
    return [(one[0] == one[1], "scène 1 comme avant" if one[0] == one[1] else "scène 1 changée : « %s » > « %s »" % (one[0][:70], one[1][:70])),
            (len(two[1]) > len(two[0]), "scène 2 : « %s »" % two[1][:80])]


def p019_1(d, k):
    if k != 1:
        return
    p = patch(d + "/a.vcv")
    m = machine(p, "Chant")
    t = m["data"]["chant"]
    n = re.sub(r"(\bN0:)[^;]*;", r"\1GOA RIFF;", t, count=1)
    if n == t:
        n = t + " N0:GOA RIFF;"
    m["data"]["chant"] = n
    json.dump(p, open(d + "/b.vcv", "w", encoding="utf8"))


def j019_1(d, out):
    a, c = (machine(patch(d + "/" + n), "Chant")["data"]["chant"] for n in ("a.vcv", "c.vcv"))
    r = [re.search(r" (R[-\d][^ ]*)", t) for t in (a, c)]
    r = [x[1] if x else "-" for x in r]
    return [("GOA RIFF" in c, "le nom GOA RIFF est gardé"), (r[0] == r[1], "RATE des scènes : %s > %s" % (r[0][:60], r[1][:60]))]


def j003_1(d, out):
    v, marks = ear(d)
    x = v["Canopee"]
    n = 48 * 100
    s = [db(x[a:a + n]) for a, _ in marks]
    if s[1] < -50:
        return [(None, "le deuxième coup est muet : %s" % s)]
    return [(min(s[2:]) > s[1] - 3, "dB par coup : " + " ".join("%.0f" % q for q in s))]


def j055_1(d, out):
    r = []
    at = out.find("== VERDICT")
    for n, lo, hi in (("FILTER level", 0.4, 0.6), ("Depth of a pad pressed lightly", 0.4, 0.6)):
        a, b = values(out[:at], n), values(out[at:], n)
        if not a or abs(a[-1] - 0.4) > 0.02:
            r.append((None, "%s : la scène 1 ne l'a pas rendu (%s)" % (n, a)))
        else:
            r.append((all(lo - 0.01 <= x <= hi + 0.01 for x in b) and abs(b[-1] - 0.6) < 0.02, "%s pendant puis après le morph : %s" % (n, b)))
    return r


def j040_1(d, out):
    """The step held says its name, its bars, its locks (none: "name, N bars"); one of them has a lock."""
    l = [q.strip() for q in re.findall(r"VOY \d+:[^|]*", out[out.find("== VERDICT"):])]
    n = out[out.find("== VERDICT"):].count("tenu")
    good = [bool(re.match(r"VOY \d+: \S.{0,8} +\d{1,2} +bars? +\d{1,2} lock|VOY \d+: \S[^,]*, +\d{1,2} +bars", q)) for q in l]
    if len(l) == n and all(good) and not any("lock" in q for q in l):
        return [(None, "aucun pas tenu n'a de verrou : %s" % l)]
    return [(len(l) == n and all(good), "%d pas tenus, dit : %s" % (n, " / ".join(l)[:300]))]


def chords(m, key="chords"):
    return json.dumps(m["data"].get(key), sort_keys=True)


def j029_1(d, out, model="Racine"):
    a, c = (machine(patch(d + "/" + n), model) for n in ("a.vcv", "c.vcv"))
    if chords(a) in ("null", "[]", "{}", '""'):
        return [(None, "l'accord n'a pas été écrit")]
    return [(chords(a) == chords(c), "accords %s > %s" % (chords(a)[:120], chords(c)[:120]))]


def j051_1(d, out):
    return j029_1(d, out, "Spore")


def loop(f, n=1):
    x = [q for q in names(f) if q.endswith("track%d.wav" % n)]
    return hashlib.md5(inside(f, x[0].lstrip("./"))).hexdigest()[:8] if x else "-"


def j048_1(d, out):
    a, b, c = (loop(d + "/%s.vcv" % n) for n in "abc")
    if a == "-" or a == b:
        return [(None, "l'entrée USER n'a pas changé la boucle (%s, %s)" % (a, b))]
    return [(a == c, "boucle %s, USER %s, après Undo %s" % (a, b, c))]


def alike(a, b):
    """The best correlation of two takes, over 40 ms of shift."""
    n = min(len(a), len(b), 48000)
    a, b = (np.asarray(q[:n].mean(axis=1), "f8") for q in (a, b))
    f = np.fft.irfft(np.fft.rfft(a, 2 * n) * np.conj(np.fft.rfft(b, 2 * n)))
    f = np.concatenate([f[:1920], f[-1920:]])
    return float(np.max(f) / (np.linalg.norm(a) * np.linalg.norm(b) + 1e-9))


def j049_2(d, out):
    a, b, c = (ear(d, n)[0]["Epine"] for n in ("un", "deux", "trois"))
    if db(a) < -60 or db(b) < -60 or alike(a, b) > 0.7:
        return [(None, "les deux prises ne se distinguent pas (%.0f dB, %.0f dB, ressemblance %.2f)" % (db(a), db(b), alike(a, b)))]
    return [(alike(a, c) > 0.9, "le pad 5 du pattern 1 ressemble à sa prise à %.2f, à l'autre à %.2f" % (alike(a, c), alike(b, c)))]


def j016_2(d, out):
    """The two takes laid on each other, then compared sixteenth by sixteenth: at 15 % and more, the weak ones jumped."""
    a, b = (np.asarray(ear(d, n)[0]["Graine"].mean(axis=1), "f8") for n in ("droit", "swing"))
    if db(a) < -50:
        return [(None, "la boucle ne sonne pas (%.0f dB)" % db(a))]
    n = min(len(a), len(b))
    f = np.fft.irfft(np.fft.rfft(a[:n], 2 * n) * np.conj(np.fft.rfft(b[:n], 2 * n)))
    lag = int(np.argmax(np.concatenate([f[-960:], f[:960]]))) - 960
    a, b = (a[lag:n], b[:n - lag]) if lag >= 0 else (a[:n + lag], b[-lag:n])
    w = 6000  # a sixteenth at 120
    c = [float(np.dot(a[k:k + w], b[k:k + w]) / (np.linalg.norm(a[k:k + w]) * np.linalg.norm(b[k:k + w]) + 1e-9)) for k in range(0, len(a) - w, w) if db(a[k:k + w]) > -45]
    bad = sum(x < 0.9 for x in c)
    return [(bad <= len(c) // 20, "%d doubles croches sur %d ne tombent plus au même endroit (pire ressemblance %.2f)" % (bad, len(c), min(c)))]


def j008_3(d, out):
    s = glob.glob(d + "/local/*/Sylve/sylve.json")
    v = glob.glob(d + "/local/*/essai.vcv")
    return [("not writable" not in out, "le dossier de Sylve s'ouvre en écriture"), (bool(s) and "Jérôme" in s[0], "sylve.json : %s" % [q[len(d):] for q in s]),
            (bool(v), "session : %s" % [q[len(d):] for q in v])]


def find(j, key, at=""):
    """Every value whose key has KEY, with its place."""
    if isinstance(j, dict):
        return [q for k, v in j.items() for q in ([(at + "/" + k, v)] if key in k.lower() and not isinstance(v, (dict, list)) else find(v, key, at + "/" + k))]
    if isinstance(j, list):
        return [q for i, v in enumerate(j) for q in find(v, key, "%s/%d" % (at, i))]
    return []


def j026_1(d, out):
    a, b = (find(machine(patch(d + "/" + n), "Canopee")["data"], "strum") for n in ("un.vcv", "a.vcv"))
    if not a or not a[0][1]:
        return [(None, "le Strum n'a pas été réglé : %s" % a[:3])]
    a, b = dict(a), dict(b)
    k = next(iter(a))
    return [(a[k] == b.get(k), "%s : %s, au retour %s (%s)" % (k, a[k], b.get(k), list(b.items())[:4]))]


def j043_2(d, out):
    t = out[out.find("== VERDICT"):]
    n = sum(int(x) for x in re.findall(r"mot \d+ \((\d+)\)", t))
    if not n and "diff p : rien" in t:
        return [(None, "le tap n'a rien changé")]
    m = re.search(r"diff SPORE[^\n]*\n(.*?)(?=\n  \S)", t + "\n  x", re.S)
    return [(0 < n <= 4, "%d mots changés par un seul tap : %s" % (n, m[1].strip()[:200] if m else ""))]


def j006_1(d, out):
    at = out.find("== VERDICT")
    a, b = values(out[:at], "Zoom"), values(out[at:], "Zoom")
    if len(a) < 2 or max(abs(x - a[0]) for x in a) > 0.02 or a[0] > 0.3 or not b or b[0] < 0.7:
        return [(None, "les deux scènes n'ont pas leur Zoom : %s puis %s" % (a, b))]
    return [(abs(b[-1] - a[0]) < 0.02, "Zoom de la scène 1 : %s, scène 2 : %s, de retour en 1 : %s" % (a[0], b[0], b[-1]))]


def j028_1(d, out):
    at = out.find("== VERDICT")
    a, b = values(out[:at], "A Cutoff"), values(out[at:], "A Cutoff")
    if len(a) < 2 or abs(a[0] - a[1]) < 0.05 or not b:
        return [(None, "les deux scènes ont le même Cutoff : %s %s" % (a, b))]
    return [(abs(b[-1] - a[0]) < 0.01, "Cutoff de la scène 2 : %s, de la 1 : %s ; la 2 lancée par Session : %s" % (a[0], a[1], b[-1]))]


def j053_1(d, out):
    """The level given to the sound of each voice in the scene that plays: " O a b c..." of ROSEE's text."""
    v = []
    for n in ("x.vcv", "c.vcv"):
        t = machine(patch(d + "/" + n), "Rosee")["data"]["rosee"]
        m = re.search(r" O ([-\d. ]+)", t)
        v.append([float(x) for x in m[1].split()[:8]] if m else [0.0] * 8)
    if v[0][0] < 5:
        return [(None, "le glitch n'a pas de niveau : %s" % v[0])]
    return [(abs(v[0][0] - v[1][0]) < 0.2, "niveau du glitch de la scène 2 : %s dB, rouverte : %s dB" % (v[0][0], v[1][0]))]
