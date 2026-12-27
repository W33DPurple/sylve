"""14_sons.py [voix|kits|canopee|brume|reglages|reprise|projet ...]: every voice of FORET, its kits, the instruments of EIGHTIES
and the scenes of NATURE, played by the robot in the real Sylve on a hidden desktop, then measured. Nothing is compiled.
voix      every voice of every family on track 1, at its own first values: the loudest 100 ms (K-weighted) against the median of
          the voices of before, its nearest neighbour (24 bands, five moments), DC, silence, inf, a late click
kits      the new kits and their neighbours, eight bars each: loudness, holes, corners, load; then each track alone, and the
          trim that brings the kit to its neighbours once its voices have their new levels
canopee   the instruments of EIGHTIES: a chord and a note each, level, pitch, end of the note, load
brume     the scenes of NATURE: a chord held, level, silence after it, load
reglages  the settings of each new voice and instrument from end to end (what does nothing, what is too loud)
reprise   four hits of each new voice, 70 ms apart: a corner at the second hit that the first has not
projet    a kit of new voices saved, opened again, saved: the same
ancienne  a session made by the Sylve of before (SYLVE_AVANT = its executable), opened by it and by this one: the same names, the
          same sounds
From the root of the copy: python app/tests/robot/14_sons.py. SYLVE_EXE = the executable; SONS_BOITES = the boxes taken as new
(Disco,Larsen...: another list tries this script on a Sylve of before); SONS_SANS = voices to leave out; SONS_FAMILLES = the
families to hear; SONS_DOSSIER = where the results go (one each when two run together)."""
import json, os, pickle, re, shutil, subprocess, sys
import numpy as np

sys.stdout.reconfigure(encoding="utf8")
ROOT = os.getcwd().replace("\\", "/")
HOME = os.environ.get("SONS_DOSSIER", ROOT + "/build_app/robot/14_sons")
EXE = os.path.abspath(os.environ.get("SYLVE_EXE", ROOT + "/build_app/dist/Sylve.exe")).replace("\\", "/")
HIDE = os.environ.get("SYLVE_CACHE", os.path.dirname(ROOT) + "/cache.py")  # starts a program on a hidden desktop
SR = 48000
FAMILIES = "KICK CLAP SNARE CH OH CYMBAL TOM CONGA RIM CLAVE COWBELL WOOD SHAKER TAMB METAL HANDDRUM TONAL BASS SYNTH/FX".split()
if os.environ.get("SONS_FAMILLES"):
    FAMILIES = os.environ["SONS_FAMILLES"].split(",")
BOXES = os.environ.get("SONS_BOITES", "Disco,Larsen,Prepared,Scrap,Gated,Swarm").split(",")
KIT_OF = {"Disco": "DISCO BX"}
KITS = [KIT_OF.get(b, b.upper()) for b in BOXES]
BESIDE = ["DMX", "PLUMBUTT", "HARDCORE", "WATER", "GLASS", "PAPER", "WIRES", "RADIO", "FAUNA", "PALMAS", "TUBES", "MOTORS"]
MODELS = ["LINEAR", "HOUSE", "HYBRID", "MEMORY", "WAVE SEQ", "TRIDENT", "OMNI", "GRUNGE", "PARTIALS"]
NEW_MODELS = MODELS[7:]
SCENES = ["wind", "rain", "sea", "fire", "storm", "stream", "birds", "night", "swamp", "roof", "cicada"]
NEW_SCENES = SCENES[8:]


def new_voices():
    """The new voices: [(box, name, enum)], the order of Niveaux.inl."""
    out = []
    for b in BOXES:
        t = open(ROOT + "/src/machines/foret/boites/%s.hpp" % b, encoding="utf8").read()
        out += [(b, n, e) for e, n in re.findall(r'X\((\w+), "([^"]+)", V_', t)]
    return out


def fix(d):
    """The correction of a level measured `d` dB over its neighbours: within a dB it stays."""
    return 0.0 if abs(d) < 1.0 else -d


# --- the robot
def play(name, lines, wait=300):
    """The script played in a data folder of its own ("@" = that folder); what it said, and the folder."""
    d = "%s/%s" % (HOME, name)
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    open(d + "/s.txt", "w", encoding="utf8", newline="\n").write("\n".join(l.replace("@", d) for l in lines) + "\n")
    run = [EXE, "--donnees", d, "--muet", "--sans-midi", "--taille", "1280x720", "--robot", d + "/s.txt", "--neuve"]
    hide = [sys.executable, HIDE, "--duree", str(wait), "--dans", os.path.dirname(EXE), "--sortie", d + "/out.txt"]
    c = subprocess.run(hide + run, env=dict(os.environ, SYLVE_ESSAI="1"), stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if c.returncode in (4, 5):
        sys.exit("une partie est en cours : rien n'est lancé" if c.returncode == 4 else "pas de place : rien n'est lancé")
    out, log = (open(d + f, encoding="utf8", errors="replace").read() if os.path.exists(d + f) else "" for f in ("/out.txt", "/log.txt"))
    for l in out.split("\n"):
        if "FAUX" in l or "inconnu" in l or "Exception" in l:
            print("   " + l.strip()[:200])
    if "robot : fini" not in out or "fatal" in log:
        print("  FAUX : %s n'est pas allé au bout (code %d) %s" % (name, c.returncode, c.stdout.decode("utf8", "replace").strip()[:200]))
    return out, d


def screens(out, name):
    """The screens "ecran NAME" printed: [[line 0..3]]."""
    return [re.findall(r"\|(.*)\|", m)[:4] for m in re.findall(r"écran %s\n((?:   \|.*\|\n?){4})" % re.escape(name), out)]


AT = [0, 9, 17, 26, 34, 43, 51, 60]  # where the eight columns of the display begin


def column(line, k):
    return line[AT[k] : AT[k] + 8].strip()


def tape(f, who):
    """What "wav FILE" kept of machine `who`: (n, 2) volts, the marks [(frame, text)]. The file goes."""
    names, marks = [], []
    for l in open(f + ".txt", encoding="utf8", errors="replace"):
        a, _, b = l.strip().partition(" ")
        if a == "voie":
            names.append(b)
        elif a.isdigit():
            marks.append((int(a), b))
    n = len(names)
    x = np.fromfile(f + ".raw", dtype="<f4")
    x = np.array(x[: len(x) // (2 * n) * 2 * n].reshape(-1, n, 2)[:, next(i for i, k in enumerate(names) if k.lower().startswith(who))])
    os.remove(f + ".raw")
    return x, marks


# --- the measures
def weigh(x):
    """The K weighting of BS.1770 at 48 kHz."""
    from scipy.signal import lfilter

    y = lfilter([1.53512485958697, -2.69169618940638, 1.19839281085285], [1, -1.69065929318241, 0.73248077421585], x, axis=0)
    return lfilter([1.0, -2.0, 1.0], [1, -1.99004745483398, 0.99007225036621], y, axis=0)


def db(p):
    return 10 * np.log10(p + 1e-12)


def lufs(x):  # without the gate: every take here plays from end to end
    return db(2 * (weigh(x / 5) ** 2).mean()) - 0.691


def loud(x, w=4800):
    """The loudest 100 ms, dB of 5 V."""
    p = np.concatenate([[0], np.cumsum((weigh(x / 5) ** 2).mean(1))])
    w = min(w, len(x))
    return db(((p[w:] - p[:-w]) / w).max())


def bands(x):
    """24 bands at five moments of the first half second, the loudest at 0 (tests/moteurs/foret_voisins.cpp)."""
    m, size, out = x.sum(1), 4096, []
    lo = 30 * 1.31 ** np.arange(25)
    for k, at in enumerate((0, 0.06, 0.15, 0.3, 0.45)):
        s = m[int(at * SR) : int(at * SR) + size]
        s = np.pad(s, (0, size - len(s)))
        p = np.abs(np.fft.rfft(s * (1 - np.arange(size) / size if k == 0 else np.hanning(size)))) ** 2
        for i in range(24):
            a, b = max(1, int(lo[i] * size / SR)), min(size // 2 - 1, int(lo[i + 1] * size / SR))
            out.append(db(p[a : b + 1].sum() + 1e-9))
    return np.maximum(np.array(out) - max(out), -60)


def corner(v):  # how far a sample is from the line its neighbours draw
    return np.abs(v[2:-2] - (4 * (v[1:-3] + v[3:-1]) - v[:-4] - v[4:]) / 6)


def late(x):
    """The sharpest corner after the first 50 ms against the usual ones around it (above 12: a click, or an impact of the sound)."""
    c = corner(x.sum(1))[2400:]
    m = len(c) // 480
    c = c[: m * 480].reshape(m, 480).max(1)
    around = np.array([np.median(c[max(0, i - 10) : i + 10]) for i in range(m)]) + 5e-3
    return float((c / around).max())


def pitch(x):
    """Hertz of a steady sound: the autocorrelation, its first tall peak, between its neighbours."""
    v = x.sum(1)
    v = v - v.mean()
    f = np.fft.rfft(v, 2 * len(v))
    r = np.fft.irfft(np.abs(f) ** 2)[: SR // 30]
    r /= r[0] + 1e-12
    top = r[SR // 2500 :].max()
    k = next((i for i in range(SR // 2500, len(r) - 1) if r[i] > 0.9 * top and r[i] >= r[i - 1] and r[i] > r[i + 1]), 0)
    if not k:
        return 0.0
    a, b, c = r[k - 1 : k + 2]
    return SR / (k + 0.5 * (a - c) / (a - 2 * b + c))


def loads(out):
    """What each "charge" said of the machine asked: % of a core's time."""
    return [dict((k, float(v)) for k, v in re.findall(r"  (\S[^\d%]*?) (\d+\.\d)", l)) for l in out.split("\n") if l.startswith("  calcul")]


ALONE = ["enlever Racine", "enlever Canopee", "enlever Chant"]
START = ALONE + ["haut Foret", "attendre 100", "Note", "onglet 1 1"]


def reach(f):
    """The family `f` of the voice, from wherever FAMILY is ("jusqua" goes past HANDDRUM, one voice wide on some screens)."""
    return ["jusqua 8 EMPTY"] + (["jusqua 8 METAL", "enc 8 1", "attendre 100"] if f == "HANDDRUM" else ["jusqua 8 " + f])


# --- the voices
def voices():
    """Every voice of every family: {family: [dict(name, loud, peak, dc, ok, bands, late)]}."""
    out, _ = play("familles", START + sum([reach(f) + ["enc 7 -200", "attendre 100", "enc 7 1", "ecran " + f] for f in FAMILIES[:1] + FAMILIES], []))  # the first header says nothing yet
    count = {}
    for f in FAMILIES:
        s = screens(out, f)
        r = re.search(r"%s\s*\d+/(\d+) " % re.escape(f), s[-1][0]) if s else None
        count[f] = int(r[1]) if r else 0
    print("voix par famille :", count, "=", sum(count.values()))
    heard = {}
    for f in FAMILIES:  # a take for sixty voices at most; kept, a run that was cut goes on from there
        for i in range(0, count[f], 60):
            kept, n = "%s/entendu_%s_%d.pkl" % (HOME, f.replace("/", ""), i), min(60, count[f] - i)
            if not os.path.exists(kept):
                s = START + ["wav @/x"] + reach(f) + ["enc 7 -200", "attendre 150"] + ["enc 7 1", "attendre 40"] * i
                s += ["fois %d" % n, "ecran v", "marque " + f, "+pad 1 1", "attendre 110", "-pad 1 1", "attendre 1000", "enc 7 1", "attendre 80", "fin", "wav -"]
                out, d = play("voix", s, 170)
                names = [column(v[2], 6) for v in screens(out, "v")]
                x, marks = tape(d + "/x", "foret")
                if len(names) != n or len(marks) != n:
                    sys.exit("  FAUX : %s, %d voix, %d écrans, %d coups" % (f, n, len(names), len(marks)))
                got = []
                for (at, _), name in zip(marks, names):
                    y = x[at : at + int(1.05 * SR)]
                    got.append(dict(name=name, loud=loud(y), peak=float(np.abs(y).max()), dc=float(np.abs(y[:24000].mean(0)).max()),
                                    ok=bool(np.isfinite(y).all()), bands=bands(y), late=late(y)))
                pickle.dump(got, open(kept, "wb"))
            heard.setdefault(f, []).extend(pickle.load(open(kept, "rb")))
    return heard


def do_voix():
    heard = voices()
    new = [n for _, n, _ in new_voices()]
    all_ = [(f, v) for f in heard for v in heard[f] if v["name"] not in os.environ.get("SONS_SANS", "").split(",")]
    old = [(f, v) for f, v in all_ if v["name"] not in new]
    said, bad = {}, 0
    print("%d voix entendues, dont %d nouvelles" % (len(all_), len(all_) - len(old)))
    print("voix      famille    niveau médiane  écart  crête continu tardif  la plus proche d'avant   la plus proche des nouvelles")
    for n in new:
        for f, v in [(f, v) for f, v in all_ if v["name"] == n]:
            ref = float(np.median([o["loud"] for o in heard[f] if o["name"] not in new] or [v["loud"]]))
            d = v["loud"] - ref
            far = sorted((float(np.abs(o["bands"] - v["bands"]).mean()), o["name"]) for _, o in old)
            kin = min((float(np.abs(o["bands"] - v["bands"]).mean()), o["name"]) for _, o in all_ if o["name"] in new and o["name"] != n)
            flags = [w for w, x in (("NIVEAU", abs(d) > 3), ("COUSIN", far[0][0] < 1.5), ("JUMELLE", kin[0] < 1.5), ("CONTINU", v["dc"] > 0.05),
                                    ("INF", not v["ok"]), ("MUETTE", v["loud"] < -45), ("COIN", v["late"] > 12)) if x]
            bad += len([w for w in flags if w != "COIN"])
            said[n] = dict(family=f, over=d, loud=v["loud"], peak=v["peak"], far=far[0][0], near=far[0][1], flags=flags)
            print("%-9s %-9s %6.1f %7.1f %+6.1f %6.2f %7.3f %6.1f  %4.1f dB %-9s %-9s  %4.1f dB %-9s %s" % (
                n, f, v["loud"], ref, d, v["peak"], v["dc"], v["late"], far[0][0], far[0][1], far[1][1], kin[0], kin[1], " ".join(flags)))
    gone = [n for n in new if n not in said]
    if gone:
        print("PAS ENTENDUES :", ", ".join(gone))
    json.dump(said, open(HOME + "/voix.json", "w"), indent=1)
    print("voix : %d fautes" % (bad + len(gone)))


# --- the kits
STEP = ["tourne 1 1"] * 3  # the highlight one place on: slow, faster ticks count for more


def kit_places():
    """{kit: how many steps of the highlight from the first}, its line with its pattern when there is one."""
    out, _ = play("liste", ALONE + ["haut Foret", "Browse", "attendre 100"] + ["fois 12", "enc 1 -60", "fin", "attendre 60", "ecran k", "+enc 1", "fois 290"] + STEP + ["ecran k", "fin"])
    bare, full = {}, {}  # the first screen that names it: one may be a step late, and its kit unseen
    for i, s in enumerate(screens(out, "k")):
        m = re.search(r">\d+ (.{8})", s[0])
        if m:
            (bare if re.search(r"\bsnd\b", s[0]) else full).setdefault(m[1].strip(), (i, s[0][34:50].replace("snd", "").strip()))
    at = {k: i for k, (i, _) in full.items()}
    for k, (i, page) in bare.items():  # the same page with the patterns comes after, in the same order
        if k not in at:
            at[k] = i + next((full[o][0] - bare[o][0] for o in full if o in bare and full[o][1] == page), 0)
    print("%d kits dans Browse" % len(at))
    return at


def load_kit(k):  # closing the list loads what is highlighted
    return ["Browse", "attendre 60", "fois 12", "enc 1 -60", "fin", "+enc 1", "+Shift"] + STEP * (k // 8) + ["-Shift"] + STEP * (k % 8) + ["-enc 1", "attendre 60", "Browse", "attendre 300", "ecran charge"]


def kit_voices():
    """{kit: [the voice of each track]}, read in KitsBoites.hpp."""
    t = open(ROOT + "/src/machines/foret/KitsBoites.hpp", encoding="utf8").read()
    name, out = {"I78_HH": "78 HAT"}, {}
    for f in os.listdir(ROOT + "/src/machines/foret/boites"):
        name.update(re.findall(r'X\((\w+), "([^"]+)", V_', open(ROOT + "/src/machines/foret/boites/" + f, encoding="utf8").read()))
    for part in re.split(r"\n\t\tcase ", t):
        v = [name.get(e) for e in re.findall(r'w\.sound\(\d, "[^"]*", (?:P\(|lib::)(\w+)', part)]
        k = [KIT_OF.get(b, b.upper()) for b, n, _ in new_voices() if v and n == v[0]]
        if k and all(v):
            out[k[0]] = v
    return out


def do_kits():
    at = kit_places()
    for k in [k for k in KITS + BESIDE if k not in at]:
        print("  FAUX : %s n'est pas dans Browse" % k)
    want, level = [k for k in KITS + BESIDE if k in at], {}
    print("kit        LUFS   crête  plus long trou  coin tardif  charge")
    for c in range(0, len(want), 3):  # a take a minute: three kits
        part, s = want[c : c + 3], ALONE + ["haut Foret", "bpm 125", "wav @/x"]
        for k in part:
            s += load_kit(at[k]) + ["marque " + k, "lecture 1", "mesures 8", "charge", "marque fin", "lecture 0", "attendre 2500"]
        out, d = play("kits", s + ["wav -"], 150)
        x, marks = tape(d + "/x", "foret")
        load = loads(out)
        for i, k in enumerate(part):
            y = x[marks[2 * i][0] : marks[2 * i + 1][0]]
            e = np.sqrt((y[: len(y) // 480 * 480].reshape(-1, 960) ** 2).mean(1)) > 5e-3
            hole, run = 0, 0
            for v in e:
                run = 0 if v else run + 1
                hole = max(hole, run)
            level[k] = lufs(y)
            print("%-9s %6.1f %6.2f V %8.2f s %12.1f %8s  %s" % (k, level[k], np.abs(y).max(), hole / 100, late(y),
                                                                next((v for n, v in load[i].items() if n.startswith("FOR")), "?") if i < len(load) else "?", "" if k in KITS else "avant"), flush=True)
    beside = float(np.median([level[k] for k in BESIDE if k in level]))
    print("médiane des voisins : %.1f LUFS" % beside)
    # each track alone: what the new levels of the voices do to the kit
    voix = json.load(open(HOME + "/voix.json")) if os.path.exists(HOME + "/voix.json") else {}
    tracks, trim = kit_voices(), {}
    for part in [[k] for k in KITS if k in at and k in tracks]:
        s = ALONE + ["haut Foret", "bpm 125", "wav @/x"]
        for k in part:
            s += load_kit(at[k]) + ["Note"]
            for t in range(len(tracks[k])):
                s += ["+Solo", "pad %d %d" % (1 + t // 4, 1 + t % 4), "-Solo", "marque %s" % k, "lecture 1", "mesures 4", "marque fin", "lecture 0", "attendre 300",
                      "+Solo", "pad %d %d" % (1 + t // 4, 1 + t % 4), "-Solo", "attendre 700"]
        out, d = play("pistes_" + part[0].replace(" ", ""), s + ["wav -"], 420)
        x, marks = tape(d + "/x", "foret")
        for i, k in enumerate(part):
            n = sum(len(tracks[p]) for p in part[:i])
            e = [10 ** (lufs(x[marks[2 * (n + t)][0] : marks[2 * (n + t) + 1][0]]) / 10) for t in range(len(tracks[k]))]
            g = [fix(voix[v]["over"]) if v in voix else 0.0 for v in tracks[k]]
            after = level[k] + db(sum(a * 10 ** (b / 10) for a, b in zip(e, g)) / sum(e))
            trim[k] = round(float(np.clip(beside - after, -6, 4.5)), 1)
            print("%-9s pistes %s ; après les niveaux %.1f LUFS, trim %+.1f dB" % (
                k, " ".join("%s %.0f%+.0f" % (v, db(a), b) for v, a, b in zip(tracks[k], e, g)), after, trim[k]))
            dead = [v for v, a in zip(tracks[k], e) if db(a) < -60]
            if dead:
                print("  muettes dans %s en 4 mesures : %s" % (k, ", ".join(dead)))
    json.dump(dict(level=level, trim=trim), open(HOME + "/kits.json", "w"), indent=1)


# --- CANOPEE and BRUME
CHORD, LET = ["+pad 3 1", "+pad 3 3", "+pad 3 5"], ["-pad 3 1", "-pad 3 3", "-pad 3 5"]


def do_canopee():
    s = ["enlever Racine", "enlever Foret", "enlever Chant", "haut Canopee", "Note", "onglet 1 1", "jusqua 3 LINEAR", "wav @/x"]
    for m in MODELS:
        s += ["onglet 1 2", "jusqua 1 " + m, "attendre 300", "ecran modele", "marque accord " + m] + CHORD + ["attendre 2000", "charge"] + LET
        s += ["marque relache " + m, "attendre 4000", "marque note " + m, "+pad 3 1", "attendre 2000", "-pad 3 1", "marque lache " + m, "attendre 4000"]
    out, d = play("canopee", s + ["marque fin", "wav -"], 300)
    x, marks = tape(d + "/x", "canopee")
    load, said = loads(out), {}
    cut = {w: x[a : marks[i + 1][0]] for i, (a, w) in enumerate(marks[:-1])}
    level = {m: lufs(cut["accord " + m]) for m in MODELS if "accord " + m in cut}
    ref = float(np.median([level[m] for m in level if m not in NEW_MODELS]))
    print("instrument  accord LUFS  écart  crête  fin de note   hauteur (cents du demi-ton)  plus proche            charge")
    for i, m in enumerate(level):
        n = cut["note " + m]
        f = pitch(n[24000:72000])
        semi = 12 * np.log2(f / 440) if f else 0.0
        b = bands(n)
        near = min(((float(np.abs(bands(cut["note " + o]) - b).mean()), o) for o in level if o != m))
        end = db((cut["lache " + m][-24000:] ** 2).mean() / 25)
        said[m] = dict(over=level[m] - ref, cents=float(100 * (semi - round(semi))), end=float(end))
        print("%-9s %9.1f %+9.1f %6.2f V %6.0f dB %9.1f Hz %+5.0f %16.1f dB %-9s %8s" % (
            m, level[m], level[m] - ref, np.abs(cut["accord " + m]).max(), end, f, said[m]["cents"], near[0], near[1],
            next((v for k, v in load[i].items() if k.startswith("CANO")), "?") if i < len(load) else "?"))
    json.dump(said, open(HOME + "/canopee.json", "w"), indent=1)


def do_brume():
    begin = ["enlever Racine", "enlever Foret", "enlever Chant", "enlever Canopee", "ajouter Brume", "haut Brume", "Note", "onglet 1 1", "jusqua 1 Nature"]
    out, _ = play("brume0", begin + ["ecran page1", "onglet 1 2", "ecran page2", "onglet 1 3", "ecran page3"])
    where = next(((p, k + 1) for p in (1, 2, 3) for s in screens(out, "page%d" % p) for k in range(8) if column(s[1], k) == "Scene"), None)
    if not where:
        return print("  FAUX : pas de réglage Scene\n" + out)
    tap = ["pad 3 1", "pad 5 1", "pad 7 1"]  # the first layer's column; the notes stay: the same pads again take them away
    s = begin + ["wav @/x"]
    for i, m in enumerate(SCENES):
        s += ["onglet 1 %d" % where[0]] + (["+enc %d" % where[1], "tourne %d 1" % where[1], "-enc %d" % where[1]] if i else [])
        s += ["attendre 500", "ecran scene", "marque accord " + m] + tap + ["attendre 8000", "charge"] + tap + ["marque lache " + m, "attendre 9000"]
    out, d = play("brume", s + ["marque fin", "wav -"], 300)
    x, marks = tape(d + "/x", "brume")
    shown = [column(v[2], where[1] - 1) for v in screens(out, "scene")]
    if shown != SCENES:
        print("  FAUX : scènes vues :", shown)
    load, said = loads(out), {}
    cut = {w: x[a : marks[i + 1][0]] for i, (a, w) in enumerate(marks[:-1])}
    level = {m: lufs(cut["accord " + m]) for m in SCENES if "accord " + m in cut}
    ref = float(np.mean([level[m] for m in level if m not in NEW_SCENES]))
    print("scène    LUFS   écart   crête   après    charge")
    for i, m in enumerate(level):
        end = db((cut["lache " + m][-48000:] ** 2).mean() / 25)
        said[m] = dict(over=level[m] - ref, end=float(end))
        print("%-7s %6.1f %+6.1f %6.2f V %6.0f dB %7s" % (m, level[m], level[m] - ref, np.abs(cut["accord " + m]).max(), end,
                                                         next((v for k, v in load[i].items() if k.startswith("BRUME")), "?") if i < len(load) else "?"))
    json.dump(said, open(HOME + "/brume.json", "w"), indent=1)


# --- the settings, the second hits, the project
def families():
    f = HOME + "/voix.json"
    if not os.path.exists(f):
        sys.exit("d'abord : python app/tests/robot/14_sons.py voix")
    said = json.load(open(f))
    return {n: said[n]["family"] for _, n, _ in new_voices() if n in said}


def do_reglages():
    fam = families()
    for b in BOXES:
        names = [n for c, n, _ in new_voices() if c == b and n in fam]
        for n in names:  # a take a voice
            s = START + ["onglet 1 1"] + reach(fam[n]) + ["enc 7 -200", "attendre 100", "jusqua 7 " + n, "balaye 1 1 1 2"]
            out, _ = play("reglages", s, 240)
            print("%s : %s réglages" % (n, (re.findall(r"(\d+) réglages", out) or ["?"])[-1]), flush=True)
            for l in out.split("\n"):
                if re.match(r"  (INAUD|FIG|NaN|FORT|muet|sans nom|nom en|\S+ +.*écart)", l):
                    print(l)
    s = ["enlever Racine", "enlever Foret", "enlever Chant", "haut Canopee", "Note", "onglet 1 1", "jusqua 3 LINEAR"]
    for m in NEW_MODELS:
        s += ["onglet 1 2", "jusqua 1 " + m, "balaye 3 3 2 4"]
    out, _ = play("reglages_canopee", s, 300)
    print("\n".join(l for l in out.split("\n") if "écart" in l or "muet" in l or "NaN" in l or "réglages" in l))


def do_reprise():
    fam, s = families(), START + ["wav @/x"]
    if os.environ.get("SONS_AUSSI"):  # voices of before beside them: "FAMILY:VOICE,..."
        fam.update(reversed(v.split(":")) for v in os.environ["SONS_AUSSI"].split(","))
    for n in fam:
        s += reach(fam[n]) + ["enc 7 -200", "attendre 100", "jusqua 7 " + n, "attendre 700", "marque " + n] + ["+pad 1 1", "attendre 40", "-pad 1 1", "attendre 0"] * 4 + ["attendre 700"]
    out, d = play("reprise", s + ["wav -"], 300)
    x, marks = tape(d + "/x", "foret")
    odd = 0
    for at, n in marks:
        c = corner(x[at : at + 24000].sum(1))
        step = np.array([c[k : k + 480].max() for k in range(0, 14400, 480)])
        if os.environ.get("SONS_AUSSI") or step[3:].max() > 3 * step[:3].max() + 0.05:
            odd += step[3:].max() > 3 * step[:3].max() + 0.05
            print("  coin à la reprise : %s %.2f V, au premier coup %.2f V" % (n, step[3:].max(), step[:3].max()))
    print("reprise : %d voix, %d à regarder" % (len(marks), odd))


def project(f):
    """A saved project: a .vcv is an archive, an old one plain JSON."""
    b = open(f, "rb").read()
    if b[:1] != b"{":
        tar = os.environ.get("SystemRoot", "C:/Windows") + "/System32/tar.exe"  # it reads zstd
        b = next(o for o in (subprocess.run([tar, "-xOf", f, p], stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout for p in ("./patch.json", "patch.json")) if o)
    return {m["model"]: m for m in json.loads(b.decode("utf8"))["modules"]}


def do_projet():
    at, s = kit_places(), ALONE + ["haut Foret"]
    want = [k for k in KITS if k in at]
    for i, k in enumerate(want):
        s += load_kit(at[k]) + ["sauver @/a%d.vcv" % i, "ouvrir @/a%d.vcv" % i, "attendre 500", "sauver @/b%d.vcv" % i, "haut Foret"]
    _, d = play("projet", s)
    for i, k in enumerate(want):
        a, b = (project("%s/%s%d.vcv" % (d, f, i))["Foret"] for f in "ab")
        same = [p["value"] for p in a.get("params", [])] == [p["value"] for p in b.get("params", [])] and a.get("data") == b.get("data")
        print("  %s : %s" % (k, "le même après avoir rouvert" if same else "FAUX, autre chose après avoir rouvert"))


OLD = [("KICK", "PL HEEL"), ("CLAP", "PL CLARA"), ("SNARE", "FA SHRMP"), ("CH", "RD STATC"), ("TOM", "WR COIL"), ("CYMBAL", "GL BREAK"), ("TONAL", "BERIMBAU"), ("SNARE", "BR SWISH")]


def do_ancienne():
    """The last boxes of before, voices that come after the new ones in the lists, the last instrument and scene of before."""
    global EXE
    now, before = EXE, os.path.abspath(os.environ["SYLVE_AVANT"]).replace("\\", "/")
    pads = ["pad 1 %d" % (t + 1) if t < 4 else "pad 2 %d" % (t - 3) for t in range(8)]
    s = ["enlever Racine", "enlever Chant", "haut Foret", "attendre 100", "Note", "onglet 1 1"]
    for (f, n), p in zip(OLD, pads):
        s += [p] + reach(f) + ["enc 7 -200", "attendre 100", "jusqua 7 " + n]
    s += ["haut Canopee", "Note", "onglet 1 1", "jusqua 3 LINEAR", "onglet 1 2", "jusqua 1 OMNI"]
    s += ["ajouter Brume", "haut Brume", "Note", "onglet 1 1", "jusqua 1 Nature", "onglet 1 2"] + ["+enc 1", "tourne 1 1", "-enc 1"] * 7
    EXE = before
    _, d = play("ancienne_faite", s + ["attendre 300", "sauver @/ancienne.vcv"])
    f, got = d + "/ancienne.vcv", {}
    s = ["ouvrir " + f, "attendre 500", "wav @/x", "haut Foret", "Note", "onglet 1 1"]
    for (_, n), p in zip(OLD, pads):
        s += [p, "attendre 1500", "ecran voix", "marque " + n, p, "attendre 1500"]
    s += ["marque -", "haut Canopee", "Note", "onglet 1 2", "ecran OMNI", "marque OMNI"] + CHORD + ["attendre 2000"] + LET + ["attendre 3000", "marque -", "haut Brume", "Note", "onglet 1 2", "ecran night", "marque night"]
    s += ["pad 3 1", "pad 5 1", "pad 7 1", "attendre 9000", "marque -", "wav -", "sauver @/apres.vcv"]
    for who, EXE in (("avant", before), ("apres", now)):
        out, d = play("ancienne_" + who, s)
        raw = open(d + "/x.raw", "rb").read()
        cut, text = {}, open(d + "/x.txt", encoding="utf8").read()
        for m, names in (("foret", [n for _, n in OLD]), ("canopee", ["OMNI"]), ("brume", ["night"])):
            open(d + "/x.raw", "wb").write(raw)
            x, marks = tape(d + "/x", m)
            for i, (a, w) in enumerate(marks[:-1]):
                if w in names:
                    cut[w] = x[a : marks[i + 1][0]]
        seen = [column(v[2], 6) for v in screens(out, "voix")] + [column(screens(out, w)[0][2], 0) for w in ("OMNI", "night")]
        got[who] = (seen, cut, project(d + "/apres.vcv"))
    a, b = got["avant"], got["apres"]
    print("son       nom avant  nom après   niveau avant, après    écart du timbre")
    for i, n in enumerate([n for _, n in OLD] + ["OMNI", "night"]):
        x, y = a[1][n], b[1][n]
        if n == "night":  # drawn at random all along: its mean
            far = abs(lufs(x[96000:]) - lufs(y[96000:]))
        else:
            far = float(np.abs(bands(x) - bands(y)).mean())
        print("%-9s %-9s  %-9s  %6.1f %6.1f dB  %8.2f dB  %s" % (n, a[0][i], b[0][i], loud(x), loud(y), far, "" if a[0][i] == b[0][i] == n and abs(loud(x) - loud(y)) < 1 else "FAUX"))
    for m in sorted(set(a[2]) | set(b[2])):
        p, q = ({v["id"]: v["value"] for v in g[2].get(m, {}).get("params", [])} for g in (a, b))
        print("  %-9s %d réglages, %d changés %s" % (m, len(p), sum(p[k] != q.get(k) for k in p), [(k, p[k], q.get(k)) for k in p if p[k] != q.get(k)][:6]))


if __name__ == "__main__":
    os.makedirs(HOME, exist_ok=True)
    for a in sys.argv[1:] or ["voix", "kits", "canopee", "brume", "reglages", "reprise", "projet"]:
        print("== " + a, flush=True)
        globals()["do_" + a]()
