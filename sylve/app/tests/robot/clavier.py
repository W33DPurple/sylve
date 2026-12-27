"""clavier.py [WHAT...] [--dans EXE_FOLDER] [--exe NAME]: a MIDI keyboard on the real application, on the hidden desktop
(cache.py). The keyboard is the robot's (FakeKeys in Robot.cpp, a driver of Rack's like any other): its messages take
the way of a real one through Keys.cpp, no port of the PC is opened. The pitches are measured in the sound.
WHAT: hauteurs [MACHINE...]  do re mi fa# played, in C minor: each key its own note (against a pad of the Push)
      accord     C E G on CANOPEE in C minor: major AS PLAYED, minor IN KEY
      lache      nothing keeps sounding: key let go, machine changed, keyboard unplugged, pedal; the last key wins
      ecrit      RECORD WHAT I PLAY: the notes heard again, saved, opened again
      branche    plugged after the start, held by another program, unplugged; drums and slices from C2
From the root of the copy. The takes go to build_app/robot/clavier and are thrown away once read (GARDE=1 keeps them)."""

import json
import os
import shutil
import subprocess
import sys

import numpy as np

SR = 48000
ROOT = os.getcwd()
OUT = os.path.join(ROOT, "build_app", "robot", "clavier")
CACHE = os.path.join(ROOT, "..", "cache.py")
DIST, EXE = os.path.join(ROOT, "build_app", "dist"), "Sylve.exe"
NAMES = "C C# D D# E F F# G G# A A# B".split()
bad = 0


def nom(m):
    return "%s%d" % (NAMES[m % 12], m // 12 - 1) if m is not None else "rien"


def check(ok, what):
    global bad
    bad += not ok
    print("  %s : %s" % ("bon" if ok else "FAUX", what), flush=True)
    return ok


def play(name, lines, seconds=100):
    """Runs a script; what it says, and its take: names of the voices, marks, sound."""
    global bad
    base = os.path.join(OUT, name).replace("\\", "/")
    os.makedirs(base, exist_ok=True)
    shutil.rmtree(base + "/donnees", ignore_errors=True)  # else it opens the session of the last run
    for f in ("prise.txt", "prise.raw"):
        if os.path.exists(base + "/" + f):
            os.remove(base + "/" + f)
    text = "\n".join(["accueil 0", "bulle 0"] + lines).replace("@", base + "/")
    with open(base + "/script.txt", "w", newline="\n", encoding="utf-8") as f:
        f.write(text + "\n")
    args = ["--donnees", base + "/donnees", "--muet", "--sans-midi", "--taille", "1920x1080"]
    c = subprocess.call([sys.executable, CACHE, "--duree", str(seconds), "--dans", DIST, "--sortie", base + "/dit.txt", EXE]
                        + args + ["--robot", base + "/script.txt"], env=dict(os.environ, SYLVE_ESSAI="1"))
    said = open(base + "/dit.txt", encoding="utf-8", errors="replace").read()
    for x in said.splitlines():
        if "FAUX" in x or "inconnu" in x or "NaN" in x:
            print("   " + x.strip())
    bad += said.count("FAUX")
    if "robot : fini" not in said or c not in (0, 1):  # 1: a check of the script failed, counted above
        check(False, "%s : pas allé au bout, code %d (4 = il joue, 5 = pas de place, 124 = trop long)" % (name, c))
    names, marks = [], []
    if not os.path.exists(base + "/prise.txt"):
        return said, names, marks, None
    for x in open(base + "/prise.txt", encoding="utf-8", errors="replace"):
        a, _, b = x.strip().partition(" ")
        if a == "voie":
            names.append(b)
        elif a.isdigit():
            marks.append((int(a), b))
    x = np.fromfile(base + "/prise.raw", dtype="<f4")
    x = x[: len(x) // (2 * len(names)) * 2 * len(names)].reshape(-1, len(names), 2).mean(axis=2)
    if not os.environ.get("GARDE"):
        os.remove(base + "/prise.raw")
    return said, names, marks, x


def spectrum(x):
    n = 1 << 18
    p = np.abs(np.fft.rfft(x * np.hanning(len(x)), n)) ** 2
    return p, np.fft.rfftfreq(n, 1 / SR)


def pitch(x):
    """The note heard: the highest one whose harmonics hold (nearly) all that the best one's do. None: silence."""
    if len(x) < 4800 or np.sqrt(np.mean(x**2)) < 1e-4:
        return None, 0.0
    p, f = spectrum(x)
    p = np.where((f > 25) & (f < 6000), p, 0.0)
    total = p.sum()
    got = {}
    for m in range(21, 100):
        f0, s = 440 * 2 ** ((m - 69) / 12), 0.0
        last = 0
        for k in range(1, 25):
            w = max(f0 * k * 0.02, 2.5)
            a, b = max(int((f0 * k - w) / f[1]), last), int((f0 * k + w) / f[1])
            if f0 * k > 6000:
                break
            s += p[a:b].sum()
            last = b
        got[m] = s / total
    top = max(got.values())
    m = max(k for k, v in got.items() if v > 0.9 * top)
    return m, top


def at(x, marks, name, a, b, voice):
    """The sound of a voice from `a` to `b` seconds after the mark `name`."""
    f = next(k for k, w in marks if w == name)
    return x[int(f + a * SR) : int(f + b * SR), voice]


def db(x):
    return 20 * np.log10(np.sqrt(np.mean(x**2)) + 1e-9)


KEY = ["param PushCore Root_note 0", "param PushCore Mood 4"]  # C natural minor: C D Eb F G Ab Bb
PLUG = ["clavier 1", "reel 2500", "attendu clavier Robot Keys"]
THERE = ("Foret", "Racine", "Canopee", "Chant")  # in a new session


def on(n, v=100):
    return "midi 90 %02X %02X" % (n, v)


def off(n):
    return "midi 80 %02X 00" % n


def poly(slug):
    """A sound of the factory and no note: Browse, its third one."""
    return ["choisir " + slug, "haut " + slug, "Browse", "attendre 200", "bas 2", "attendre 700", "Browse", "attendre 200"]


# The machine: the octave the keys are played in, what gives it a sound and no note.
MACHINES = {
    "Racine": (48, []),
    "Spore": (48, []),
    "Canopee": (60, poly("Canopee")),
    "Pollen": (60, poly("Pollen")),
    "Source": (60, poly("Source")),
    "Atelier": (60, []),
    "Lisiere": (60, ["ajouter Atelier", "choisir Atelier", "attendre 200", 'clic "SEND"', "attendre 1000"]),
    "Chant": (60, poly("Canopee")),
    "Rosee": (60, []),
    # four bars of ATELIER on C4 in its first slot, its Mode on NOTES: the file as it is = C4
    "Graine": (60, ["ajouter Atelier", "choisir Graine", "attendre 300", "lecture 1", 'clic "RESAMP"', "haut Atelier", "Note", "attendre 100", "+pad 3 2 100", "mesures 6", "-pad 3 2", "lecture 0",
                    "attendre 2000", "haut Graine", "onglet 1 1", "jusqua 1 NOTE"]),
}
# The pad of the Push that is this same note: a sound may be made an octave lower, the pad says what it gives.
PAD = {"Racine": "4 6", "Spore": "1 1", "Rosee": "1 1", "Graine": "3 1"}
RELATIVE = ("Atelier", "Lisiere")  # its sound has two octaves in it: how far each key is from that pad, not a pitch
HEARD = {"Chant": "Canopee"}  # it plays another machine


def begin(slug):
    """A new session in C minor, the machine shown with its sound and nothing written, the false keyboard plugged in."""
    return KEY + ([] if slug in THERE else ["ajouter " + slug]) + ["choisir " + slug] + MACHINES[slug][1] + ["choisir " + slug, "haut " + slug] + ([] if slug == "Lisiere" else ["Note"]) + ["attendre 300"] + PLUG


def key(n, name, held=900, after=2500):
    return ["marque " + name, on(n), "attendre %d" % held, off(n), "attendre %d" % after]


def voice(names, slug):
    return len(names) - 1 - names[::-1].index(HEARD.get(slug, slug))


def shift(x, ref):
    """How many semitones x is above ref: the two spectra on a scale of semitones, slid over one another."""
    grid = np.arange(24, 108, 0.25)
    out = []
    for y in (x, ref):
        p, f = spectrum(y)
        e = np.log(np.interp(440 * 2 ** ((grid - 69) / 12), f, np.convolve(p, np.ones(9) / 9, "same")) + 1e-9 * p.max())
        out.append(e - e.mean())
    best = max(range(-60, 61), key=lambda k: np.corrcoef(out[0][max(k, 0) : len(grid) + min(k, 0)], out[1][max(-k, 0) : len(grid) - max(k, 0)])[0, 1])
    return best / 4


def hauteurs(which):
    """do re mi fa# : each key its note; IN KEY: only notes of the scale."""
    for slug in which or list(MACHINES):
        o = MACHINES[slug][0]
        pad = "pad %s" % PAD.get(slug, "3 2")
        L = begin(slug) + ["wav @prise", "marque pad", "+%s 100" % pad, "attendre 900", "-" + pad, "attendre 2500"]
        for k in (0, 2, 4, 6):
            L += key(o + k, "own%d" % k)
        L += ['clic "KEYBOARD"', "attendre 200", 'clic "IN KEY"', "attendre 200", "capture @cle.png"]
        for k in (0, 2, 4, 6):
            L += key(o + k, "key%d" % k)
        L += ['clic "AS PLAYED"', "attendre 200"] + key(o + 4, "again") + ["wav -"]
        said, names, marks, x = play("hauteurs_" + slug, L)
        if x is None:
            check(False, slug + " : pas de prise")
            continue
        v = voice(names, slug)
        heard = {w: at(x, marks, w, 0.04, 0.85, v) for _, w in marks}
        if slug in RELATIVE:
            own = [shift(heard["own%d" % k], heard["pad"]) for k in (0, 2, 4, 6)]
            keys = [shift(heard["key%d" % k], heard["pad"]) for k in (0, 2, 4, 6)]
            again, want = shift(heard["again"], heard["pad"]), 4
            print("  %s, demi-tons au-dessus du pad de %s : %s ; IN KEY %s ; pad %.0f dB" % (slug, nom(o), own, keys, db(heard["pad"])))
            check(all(abs(a - b) <= 0.25 for a, b in zip(own, (0, 2, 4, 6))), slug + " : do re mi fa# a leur distance du pad")
            check(all(min(abs(a % 12 - s) for s in (0, 2, 3, 5, 7, 8, 10, 12)) <= 0.25 for a in keys), slug + " : IN KEY reste dans la gamme")
            check(abs(again - want) <= 0.25, slug + " : AS PLAYED de nouveau, mi")
            continue
        own = [pitch(heard["own%d" % k])[0] for k in (0, 2, 4, 6)]
        keys = [pitch(heard["key%d" % k])[0] for k in (0, 2, 4, 6)]
        ref = pitch(heard["pad"])[0]
        print("  %s : le pad de %s donne %s ; AS PLAYED %s ; IN KEY %s" % (slug, nom(o), nom(ref), " ".join(map(nom, own)), " ".join(map(nom, keys))))
        if not check(ref is not None and (ref - o) % 12 == 0, slug + " : le pad de " + nom(o) + " s'entend"):
            continue
        o = ref
        check(own == [o, o + 2, o + 4, o + 6], slug + " : do re mi fa# sont " + " ".join(nom(o + k) for k in (0, 2, 4, 6)) + ", le do celui du pad")
        check(all(m is not None and m % 12 in (0, 2, 3, 5, 7, 8, 10) for m in keys) and keys[2] % 12 != 4, slug + " : IN KEY reste dans la gamme")
        check(pitch(heard["again"])[0] == o + 4, slug + " : AS PLAYED de nouveau, mi")


def line(x, f0):
    """How much of the sound is at this frequency, dB against all of it."""
    p, f = spectrum(x)
    return 10 * np.log10(p[(f > f0 * 0.985) & (f < f0 * 1.015)].sum() / p[f > 25].sum() + 1e-12)


def accord(_):
    """C E G on CANOPEE, the session in C minor."""
    chord = [60, 64, 67]
    three = lambda name: ["marque " + name] + [on(n) for n in chord] + ["attendre 1200"] + [off(n) for n in chord] + ["attendre 1500"]
    L = begin("Canopee") + ["wav @prise"] + three("own") + ['clic "KEYBOARD"', "attendre 200", 'clic "IN KEY"', "attendre 200"] + three("key") + ["wav -"]
    said, names, marks, x = play("accord", L)
    if x is None:
        return check(False, "accord : pas de prise")
    v = voice(names, "Canopee")
    e, eb = 440 * 2 ** (-5 / 12), 440 * 2 ** (-6 / 12)
    for name, major in (("own", True), ("key", False)):
        y = at(x, marks, name, 0.1, 1.15, v)
        a, b = line(y, e), line(y, eb)
        print("  %s : mi %.1f dB, mi bemol %.1f dB, do %.1f dB, sol %.1f dB" % ("AS PLAYED" if major else "IN KEY", a, b, line(y, 261.63), line(y, 392.0)))
        check(a - b > 15 if major else b - a > 15, "do mi sol en do mineur sonne " + ("majeur, AS PLAYED" if major else "mineur, IN KEY"))


def lache(which):
    """Nothing keeps sounding."""
    for slug in which or ["Canopee", "Pollen", "Source", "Racine", "Spore", "Atelier", "Lisiere", "Chant"]:
        o = MACHINES[slug][0]
        other = "Foret" if slug != "Foret" else "Racine"
        L = begin(slug) + ["wav @prise"]
        L += ["marque lache", on(o + 6), "attendre 1500", off(o + 6), "attendre 4500"]
        L += ["marque change", on(o + 6), "attendre 1000", "choisir " + other, "attendre 4500", off(o + 6), "attendre 300", "choisir " + slug, "attendre 300"]
        L += ["marque pedale", "midi B0 40 7F", on(o + 1), "attendre 300", off(o + 1), "attendre 700", "midi B0 40 00", "attendre 4500"]
        L += ["marque debranche", on(o + 6), "attendre 1000", "marque fil", "clavier 0", "reel 2500", "attendu clavier -", "marque coupe", "attendre 4500", "marque vide", "attendre 500"]
        L += PLUG + ["marque revient", on(o + 4), "attendre 900", off(o + 4), "attendre 300", "wav -"]
        said, names, marks, x = play("lache_" + slug, L, 170)
        if x is None:
            check(False, slug + " : pas de prise")
            continue
        v = voice(names, slug)
        level = lambda name, a, b: db(at(x, marks, name, a, b, v))
        for name, up, low, what in (("lache", (1.0, 1.4), (5.4, 5.9), "touche lachee"), ("change", (0.5, 0.9), (5.0, 5.4), "machine changee, touche tenue"),
                                    ("pedale", (0.5, 0.9), (5.0, 5.4), "pedale levee")):
            a, b = level(name, *up), level(name, *low)
            check(a > -45 and a - b > 40, "%s, %s : %.0f dB tenue, %.0f dB quatre secondes apres" % (slug, what, a, b))
        a, b = level("debranche", 0.5, 0.9), level("vide", 0.0, 0.45)
        check(a > -45 and a - b > 40, "%s, clavier debranche touche tenue : %.0f dB, puis %.0f dB" % (slug, a, b))
        m = pitch(at(x, marks, "revient", 0.04, 0.85, v))[0]
        if slug not in RELATIVE:
            check(m == o + 4, "%s, rebranche : mi donne %s" % (slug, nom(m)))
        if slug in ("Racine", "Spore"):
            L = begin(slug) + ["wav @prise", "marque un", on(o), "attendre 700", "marque deux", on(o + 6), "attendre 700", "marque reste", off(o + 6), "attendre 700", off(o), "attendre 500",
                               "+pad 1 1 100", "attendre 700", "marque pdeux", "+pad 1 3 100", "attendre 700", "marque preste", "-pad 1 3", "attendre 700", "-pad 1 1", "attendre 300", "wav -"]
            said, names, marks, x = play("derniere_" + slug, L)
            if x is None:
                continue
            v = voice(names, slug)
            a, b, c, d, e = (pitch(at(x, marks, w, 0.1, 0.65, v))[0] for w in ("un", "deux", "reste", "pdeux", "preste"))
            print("  %s au clavier : %s, puis %s, lachee : %s ; aux pads : %s, lache : %s" % (slug, nom(a), nom(b), nom(c), nom(d), nom(e)))
            check((a, b) == (o, o + 6), slug + " : la derniere touche gagne")
            check((c is None) == (e is None) and (c is None or c == o), slug + " : la touche encore tenue revient comme aux pads")


def struck(x, f, o):
    """The note of the octave from `o` that begins at frame `f`, the ones before still fading: the one whose fundamental gains the most."""
    now, before = x[f + 2400 : f + 14400], x[max(f - 12000, 0) : f]
    if db(now) < -60:
        return None
    p, q = spectrum(now)
    b = spectrum(before)[0] if len(before) == len(now) else 0 * p
    gain = {}
    for m in range(o - 1, o + 11):
        f0 = 440 * 2 ** ((m - 69) / 12)
        k = (q > f0 * 0.985) & (q < f0 * 1.015)
        gain[m] = p[k].sum() - b[k].sum()
    return max(gain, key=gain.get)


def ecrit(which):
    """RECORD WHAT I PLAY: do re mi fa# on the four beats, heard again at the next turns, and in the session opened again."""
    for slug in which or ["Racine", "Spore", "Canopee", "Pollen", "Source", "Atelier", "Lisiere", "Chant"]:
        o = MACHINES[slug][0]
        want = [o, o + 2, o + 4, o + 6]
        L = begin(slug) + ["bpm 120", 'clic "KEYBOARD"', "attendre 100", "lecture 1", "barre 1", "attendre 1500", 'clic "● RECORD WHAT I PLAY"', "barre 1"]
        for n in want:
            L += ["attendre 10", on(n), "attendre 350", off(n), "attendre 140"]
        L += ["attendre 20", 'clic "● RECORD WHAT I PLAY"', "capture @ecrit.png", "ecran", "wav @prise"]
        L += ["barre 1"] + ["marque b%d" % b if k == 0 else "attendre 2000" for b in range(4) for k in range(2)]
        L += ["wav -", "lecture 0", "sauver @s.vcv"]
        found = []
        for name, lines in (("ecrit_" + slug, L), ("rouvert_" + slug, ["ouvrir %s/ecrit_%s/s.vcv" % (OUT.replace("\\", "/"), slug), "attendre 500", "lecture 1", "wav @prise", "barre 1"]
                                                   + ["marque b%d" % b if k == 0 else "attendre 2000" for b in range(4) for k in range(2)] + ["wav -"])):
            said, names, marks, x = play(name, lines)
            if x is None:
                check(False, name + " : pas de prise")
                break
            v = voice(names, slug)
            bars = [[struck(x[:, v], f + SR // 2 * k, o) for k in range(4)] for f, w in marks]
            found.append(bars)
            print("  %s : %s" % (name, " | ".join(" ".join(map(nom, b)) for b in bars)))
            check(want in bars, name + " : do re mi fa# reviennent")


def same(x, y):
    """How alike two sounds are: their spectra on a scale of semitones, 1 = the same."""
    grid = np.arange(24, 120, 0.5)
    e = []
    for z in (x, y):
        p, f = spectrum(z)
        e.append(np.log(np.interp(440 * 2 ** ((grid - 69) / 12), f, np.convolve(p, np.ones(9) / 9, "same")) + 1e-6 * p.max()))
    return float(np.corrcoef(e[0], e[1])[0, 1])


def branche(which):
    """Seen when it is plugged in, said when another program holds it; the machines whose keys are pads."""
    if not which:
        L = ["choisir Canopee", 'clic "KEYBOARD"', "reel 2500", "attendu clavier -", "capture @aucun.png", "clavier 1", "reel 2500", "attendu clavier Robot Keys", "capture @branche.png", "clavier 0", "reel 2500",
             "attendu clavier -", "clavier 2", "reel 2500", "attendu clavier pris Robot Keys", "capture @pris.png", "clavier 1", "reel 33000", "attendu clavier Robot Keys"]
        said = play("branche", L, 170)[0]
        check(said.count("clavier MIDI") >= 5 and "FAUX" not in said, "branche apres le demarrage, debranche, pris par un autre programme, rendu")
    loop = ["gen Foret TECHNO 3", "gen Racine TECHNO 3", "choisir Recolte", "haut Recolte", "Note", "lecture 1", "mesures 1", "New", "mesures 6", "pad 1 1", "mesures 2"]  # the first tap starts the loop
    for slug, sound, pads in [("Foret", ["gen Foret -1 3"], (0, 1)), ("Epine", ["gen Epine -1 12"], (0, 1)), ("Recolte", loop, (0, 8))]:  # RECOLTE: a loop, its last slice and the one before
        if which and slug not in which:
            continue
        L = KEY + ([] if slug in THERE else ["ajouter " + slug]) + sound + ["attendre 1500", "choisir " + slug, "haut " + slug] + (["Note"] if sound != loop else []) + ["attendre 200"] + PLUG + ["wav @prise"]
        for k in pads:
            at_bar = ["barre 1"] if sound == loop else []
            pad = "pad %d %d" % (k // 8 + 1, k % 8 + 1)
            L += at_bar + ["marque pad%d" % k, "+%s 100" % pad, "attendre 700", "-" + pad, "attendre 1300"]
            L += at_bar + ["marque key%d" % k, on(36 + k), "attendre 700", off(36 + k), "attendre 1300"]
        said, names, marks, x = play("pads_" + slug, L + ["wav -"])
        if x is None:
            check(False, slug + " : pas de prise")
            continue
        v = voice(names, slug)
        q = {w: at(x, marks, w, 0.0, 0.7, v) for _, w in marks}
        for k in pads:
            a, b, other = q["pad%d" % k], q["key%d" % k], q["pad%d" % (sum(pads) - k)]
            print("  %s, pad %d %.0f dB, touche %s %.0f dB" % (slug, k + 1, db(a), nom(36 + k), db(b)))
            if check(min(db(a), db(b), db(other)) > -50, "%s : les pads et la touche s'entendent" % slug):
                check(abs(db(a) - db(b)) < 6 and same(a, b) > min(max(0.9, same(other, b)), same(other, b) + 0.5), "%s : %s fait ce que fait le pad %d (ressemblance %.2f ; a l'autre pad %.2f)" % (slug, nom(36 + k), k + 1, same(a, b), same(other, b)))
    for slug, gen in [("Brume", 11), ("Friche", 8)]:  # a pad gives a layer its note, or a step: the same state after the key
        if which and slug not in which:
            continue
        saved = {}
        for name, press in (("rien", []), ("pad", ["+pad 1 3 100", "attendre 200", "-pad 1 3"]), ("touche", [on(50), "attendre 200", off(50)])):
            play("etat_%s_%s" % (slug, name), KEY + ["ajouter " + slug, "gen %s -1 %d" % (slug, gen), "attendre 1500", "choisir " + slug, "haut " + slug, "attendre 200"] + PLUG + press + ["attendre 500", "sauver @s.vcv"])
            kept = state("%s/etat_%s_%s/s.vcv" % (OUT, slug, name), slug) or {"state": ""}
            saved[name] = [l for l in kept["state"].split("\n") if l.startswith("notes")]  # the notes of its layers (the rest drifts with time)
        check(saved["pad"] != saved["rien"] and saved["touche"] == saved["pad"], "%s : re3 fait ce que fait le pad 3 (notes des couches : rien %s, pad %s, touche %s)" % (slug, saved["rien"], saved["pad"], saved["touche"]))


def state(f, slug):
    """What a machine saves, of a session (a .vcv is an archive)."""
    b = open(f, "rb").read() if os.path.exists(f) else b""
    for name in ("./patch.json", "patch.json"):
        if b[:1] != b"{":
            b = subprocess.run([os.environ.get("SystemRoot", "C:/Windows") + "/System32/tar.exe", "-xOf", f, name], stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout
    return next((m["data"] for m in json.loads(b.decode("utf8"))["modules"] if m["model"] == slug), None) if b else None


def main(a):
    global DIST, EXE
    while "--dans" in a:
        k = a.index("--dans")
        DIST = a[k + 1]
        del a[k : k + 2]
    while "--exe" in a:
        k = a.index("--exe")
        EXE = a[k + 1]
        del a[k : k + 2]
    sys.stdout.reconfigure(encoding="utf8")
    parts = {f.__name__: f for f in (hauteurs, accord, lache, ecrit, branche)}
    for name in [a[0]] if a else list(parts):
        print("==", name, flush=True)
        parts[name](a[1:])
    print("%d faux" % bad)
    return bad


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]) and 1)
