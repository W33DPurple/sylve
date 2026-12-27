"""lot6.py WHAT [EXE_FOLDER]: the effects of lot 6 on the real application, on the hidden desktop (cache.py), measured in its sound.
WHAT: voisins Racine|Canopee|Foret 1..8 [E:STEPS...]  one new insert (its encoders turned first) and its neighbours: level against the dry, how far apart
      gestes NAME...                         clicks while its settings jump, silence after Stop, load (on a pad)
      lastbar | orage | gel | seve | liane   what each promises
From the root of the copy. The takes go to build_app/robot/lot6 and are thrown away once read (GARDE=1 keeps them)."""

import os
import re
import shutil
import subprocess
import sys

import numpy as np
from scipy.signal import lfilter

SR, BAR = 48000, 96000  # 120 BPM
NEW = {
    "FLIP DYN": ["COMP", "HAMMER", "HARDGATE"],
    "LAST BAR": ["WEARLOOP", "SYNC DLY"],
    "TENSION": ["PITCH", "SHIMMER"],
    "REEL": ["TIMEBEND", "VINYL", "REVERSE"],
    "SWEEPSYN": ["AUTO WAH", "SHERMAN", "SUBWOOF"],
    "TRI ECHO": ["DUOSHIFT", "ECHOPHN"],
    "DIVE": ["PITCH", "TIMEBEND"],
    "BIT SEQ": ["CRUSH", "BISCUIT", "MURF"],
}
ROOT = os.getcwd()
OUT = os.path.join(ROOT, "build_app", "robot", "lot6")
CACHE = os.path.join(ROOT, "..", "cache.py")


def play(name, lines, dist, seconds=108):
    """Runs a script; what it says, and its take (names, marks, sound)."""
    shutil.rmtree(
        os.path.join(OUT, name), ignore_errors=True
    )  # a session of before would open again
    os.makedirs(os.path.join(OUT, name), exist_ok=True)
    base = os.path.join(OUT, name).replace("\\", "/")
    # An encoder on its way sometimes misses its word: asked twice, the second is still when the first was right.
    lines = [y for x in lines for y in ([x, x] if x.startswith("jusqua") else [x])]
    text = "\n".join(lines).replace("@WAV", base + "/prise")
    with open(base + "/script.txt", "w", newline="\n", encoding="utf-8") as f:
        f.write(text + "\n")
    env = dict(os.environ, SYLVE_ESSAI="1")
    c = subprocess.call(
        [
            sys.executable,
            CACHE,
            "--duree",
            str(seconds),
            "--dans",
            dist,
            "--sortie",
            base + "/dit.txt",
            "Sylve.exe",
        ]
        + [
            "--donnees",
            base + "/donnees",
            "--muet",
            "--sans-midi",
            "--taille",
            "1280x720",
            "--robot",
            base + "/script.txt",
        ],
        env=env,
    )
    said = open(base + "/dit.txt", encoding="utf-8", errors="replace").read()
    for x in said.splitlines():
        if "FAUX" in x or "inconnu" in x or "robot : fini" in x or "NaN" in x:
            print("   " + x.strip())
    if c in (4, 5, 124):
        print(
            "   code %d (4 = une partie en cours, 5 = pas de place, 124 = trop long)"
            % c
        )
    names, marks = [], []
    if c in (4, 5, 124) or not os.path.exists(base + "/prise.txt"):
        return said, None
    for x in open(base + "/prise.txt", encoding="utf-8", errors="replace"):
        a, _, b = x.strip().partition(" ")
        if a == "voie":
            names.append(b)
        elif a.isdigit():
            marks.append((int(a), b))
    x = np.fromfile(base + "/prise.raw", dtype="<f4")
    x = x[: len(x) // (2 * len(names)) * 2 * len(names)].reshape(-1, len(names), 2)
    if not os.environ.get("GARDE"):
        os.remove(base + "/prise.raw")
    return said, (names, marks, x)


def loud(x):
    """K-weighted level (BS.1770, no gate) of a stereo stretch, 0 = 5 V."""
    if len(x) < 100:
        return -120.0
    y = lfilter(
        [1.53512485958697, -2.69169618940638, 1.19839281085285],
        [1.0, -1.69065929318241, 0.73248077421585],
        x,
        axis=0,
    )
    y = lfilter([1.0, -2.0, 1.0], [1.0, -1.99004745483398, 0.99007225036621], y, axis=0)
    return 10 * np.log10(np.mean(np.square(y, dtype="f8")) / 25 + 1e-12)


def look(x):
    """24 bands, frames of 21 ms, dB under the mean, the level taken out."""
    m = x.mean(1)
    n = len(m) // 1024
    f = (
        np.abs(
            np.fft.rfft(m[: n * 1024].reshape(n, 1024) * np.hanning(1024), axis=1)[
                :, :512
            ]
        )
        ** 2
    )
    e = [max(i + 1, int(512 ** (i / 24) + 0.5)) if i else 1 for i in range(25)]
    b = np.stack([f[:, e[i] : max(e[i] + 1, e[i + 1])].sum(1) for i in range(24)], 1)
    return np.maximum(-50, 10 * np.log10(b / (b.mean() + 1e-20) + 1e-12))


def apart(a, b):
    n = min(len(a), len(b))
    a, b = a[:n], b[:n]
    k = (a > -49) | (b > -49)
    return float(np.abs(a - b)[k].mean()) if k.any() else 0.0


def corner(v):
    return np.abs(v[2:-2] - (4 * (v[1:-3] + v[3:-1]) - v[:-4] - v[4:]) / 6)


def clicks(x, at, still):
    """The sharpest corner in the 80 ms after `at` over the sharpest of the still stretch."""
    v = x[max(0, at - 200) : at + 3840].sum(1)
    return float(corner(v).max() / (still + 1e-3)) if len(v) > 100 else 0.0


START = [
    "bpm 120",
    "enlever Chant",
    "reel 1500",
    "attendre 1500",
    "gen Foret TEKNO 3",
    "gen Racine ACID 5",
    "gen Canopee PSYCHILL 7",
    "attendre 300",
]
PAGE = {"Racine": "onglet 4 2", "Canopee": "onglet 4 2", "Foret": "onglet 4 2"}


def begin(machine):
    others = [m for m in ("Foret", "Racine", "Canopee") if m != machine]
    return (
        START
        + ["enlever " + m for m in others]
        + [
            "haut " + machine,
            PAGE[machine],
            "jusqua 1 none",
            "ecran",
            "wav @WAV",
            "Play",
            "barre 1",
            "marque GRILLE",
        ]
    )


def grid(marks):
    """Where the bars fall in the take: `barre` stops a block (256) late at most."""
    p = [f % BAR for f, w in marks if w == "GRILLE"]
    return min(p) if max(p) - min(p) < 4096 else sorted(p)[0]


def bars(x, marks, at, n):
    """The next `n` bars from a line of four bars after frame `at`: a pad of four bars met on another bar is 10 dB from itself."""
    g = grid(marks)
    s = g + int(np.ceil((at - g) / (4 * BAR))) * 4 * BAR
    return x[s : s + n * BAR]


LOADED = ["mesures 1", "charge"] * 7


def loads(said, machine):
    """The lowest of the readings of each stretch ("==NAME", then a `charge` a bar): the rest is the PC, busy elsewhere."""
    tag = {"Racine": "RACINE", "Canopee": "CANOP", "Foret": "FOR"}[machine]
    out, now = {}, None
    for x in said.splitlines():
        if x.startswith("=="):
            now = x[2:].strip()
        elif "calcul" in x and now:
            q = re.search(tag + r"\S* ([\d.]+)", x)
            if q:
                out.setdefault(now, []).append(float(q[1]))
    return {k: min(v) for k, v in out.items()}


def neighbours(machine, part, dist, tweak=()):
    todo = list(NEW.items())
    todo = todo if not part else todo[part - 1 : part]
    lines = begin(machine) + ["dire none"] + LOADED
    for n in [k for k, v in todo] + sorted({w for k, v in todo for w in v}):
        lines += (
            [
                "jusqua 1 " + n,
                "tourne 2 160",
                *(tweak if n in NEW else []),
                "ecran",
                "attendre 60",
                "marque ON " + n,
                "dire " + n,
            ]
            + LOADED
            + ["barre 1", "marque GRILLE"]
        )
    lines += [
        "ecran",
        "jusqua 1 none",
        "marque ON none",
        "mesures 7",
        "barre 1",
        "wav -",
    ]
    said, t = play("voisins_%s_%d" % (machine, part), lines, dist)
    if not t:
        return
    names, marks, x = t
    v = x[:, names.index(machine)]
    first = next(f for f, w in marks if w == "GRILLE")
    take = {w[3:]: bars(v, marks, f, 2) for f, w in marks if w.startswith("ON ")}
    dry = bars(v, marks, first, 2)
    d0, l0 = look(dry), loud(dry)
    if "none" in take:
        print(
            "%s sans insert %.1f LUFS ; la meme boucle deux fois : %.1f dB d'ecart"
            % (machine, l0, apart(d0, look(take["none"])))
        )
    see = {k: look(y) for k, y in take.items()}
    load = loads(said, machine)
    for k, near in todo:
        if k not in take:
            continue
        y = take[k]
        print(
            "%-9s niveau %+5.1f dB, crete %.1f V, du son direct %4.1f dB | des voisins : %s | charge %+.1f %%"
            % (
                k,
                loud(y) - l0,
                np.abs(y).max(),
                apart(d0, see[k]),
                ", ".join(
                    "%s %.1f" % (w, apart(see[k], see[w])) for w in near if w in see
                ),
                load.get(k, 0) - load.get("none", 0),
            )
        )


def gestures(which, dist):
    for n in which:
        lines = begin("Canopee") + [
            "jusqua 1 " + n,
            "tourne 2 160",
            "ecran " + n,
            "mesures 2",
            "marque IMMOBILE",
            "mesures 4",
        ]
        for e in (4, 5, 6, 7, 8):
            for d in (40, -80, 80, -40):
                lines += [
                    "marque TOURNE %d" % e,
                    "tourne %d %d" % (e, d),
                    "attendre 220",
                ]
        lines += [
            "marque CHANGE",
            "jusqua 1 " + n,
            "attendre 300",
            "tourne 1 1",
            "attendre 400",
            "marque CHANGE",
            "tourne 1 -1",
            "attendre 400",
        ]
        lines += [
            "marque STOP",
            "lecture 0",
            "attendre 14000",
            "marque FIN",
            "charge",
            "wav -",
        ]
        said, t = play("gestes_" + n.replace(" ", "_"), lines, dist)
        if not t:
            continue
        names, marks, x = t
        v = x[:, names.index("Canopee")]
        s = next(f for f, w in marks if w == "IMMOBILE")
        c = corner(v[s : s + 4 * BAR].sum(1))
        still = np.percentile(c, 99.995)
        worst = {}
        for f, w in marks:
            if w.startswith("TOURNE") or w == "CHANGE":
                worst[w] = max(worst.get(w, 0), clicks(v, f, still))
        stop, end = (
            next(f for f, w in marks if w == "STOP"),
            next(f for f, w in marks if w == "FIN"),
        )
        tail = [
            "%.0f"
            % (
                10
                * np.log10(
                    np.mean(
                        np.square(
                            v[stop + int(q * SR) : stop + int((q + 0.5) * SR)],
                            dtype="f8",
                        )
                    )
                    / 25
                    + 1e-12
                )
            )
            for q in (1, 3, 6, 9, 13)
        ]
        print(
            "%-9s coin le plus vif (1 = l'immobile, %.3f V) : %s | apres Stop, a 1, 3, 6, 9, 13 s : %s dB | fini %s"
            % (
                n,
                still,
                ", ".join(
                    "%s x%.1f" % (k.replace("TOURNE ", "enc "), q)
                    for k, q in worst.items()
                ),
                " ".join(tail),
                bool(np.isfinite(v).all()),
            )
        )
        assert end > stop


def chord(dist):
    """TRI ECHO, CHORD from TRIAD to UNDER and back, 24 times: the pitches cross zero, the reader changes its window."""
    lines = begin("Canopee") + [
        "jusqua 1 TRI ECHO",
        "tourne 2 160",
        "mesures 2",
        "marque IMMOBILE",
        "mesures 4",
    ]
    for k in range(24):
        lines += (
            ["marque CHORD %d" % k, "tourne 5 %d" % (-3 if k % 2 else 3)]
            + (["ecran"] if k < 2 else [])
            + ["attendre %d" % (230 + 17 * (k % 5))]
        )
    said, t = play("chord", lines + ["marque FIN", "wav -"], dist)
    print("\n".join(x for x in said.splitlines() if "TRI ECHO " in x))
    if not t:
        return
    names, marks, x = t
    v = x[:, names.index("Canopee")].sum(1)
    c = corner(v)
    s = next(f for f, w in marks if w == "IMMOBILE")
    at = [f for f, w in marks if w.startswith("CHORD")] + [
        f for f, w in marks if w == "FIN"
    ]
    top = [float(c[a:b].max()) for a, b in zip(at, at[1:])]
    print(
        "TRI ECHO, CHORD : coin immobile %.3f V ; aux 24 passages %s V ; %d au-dessus de 0.1 V"
        % (
            c[s : s + 4 * BAR].max(),
            " ".join("%.2f" % z for z in top),
            sum(z > 0.1 for z in top),
        )
    )


def lastbar(dist):
    for insert in ("none", "LAST BAR"):
        stopped(insert, dist)


def stopped(insert, dist):
    """The machine stopped on the bar (Delete + its button: PushCore commonStop), then back; then Stop."""
    lines = START + [
        "enlever Foret",
        "enlever Canopee",
        "haut 1",
        "haut Racine",
        "onglet 4 2",
        "jusqua 1 " + insert,
        "tourne 2 160",
        "ecran",
        "wav @WAV",
        "Play",
        "barre 1",
        "marque GRILLE",
        "mesures 4",
        "barre 1",
    ]
    lines += [
        "marque ARRET",
        "+Delete",
        "haut 0",
        "-Delete",
        "ecran",
        "mesures 6",
        "ecran",
        "barre 1",
        "marque REPRISE",
        "+Delete",
        "haut 0",
        "-Delete",
        "ecran",
        "mesures 4",
        "marque STOP",
        "lecture 0",
        "attendre 6000",
        "wav -",
    ]
    said, t = play("lastbar_" + insert.replace(" ", "_"), lines, dist)
    if not t:
        return
    names, marks, x = t
    v = x[:, names.index("Racine")]
    g = grid(marks)
    for w in ("ARRET", "REPRISE", "STOP"):
        f = next(f for f, k in marks if k == w)
        b = g + round((f - g) / BAR) * BAR
        print(
            "%s, %s : par demi-mesure %s dB ; ressemblance avec la mesure d'avant %s"
            % (
                insert,
                w,
                " ".join(
                    "%.0f" % loud(v[b + k * BAR // 2 : b + (k + 1) * BAR // 2])
                    for k in range(-4, 12)
                    if b + (k + 1) * BAR // 2 <= len(v)
                ),
                " ".join(
                    "%.2f"
                    % np.corrcoef(
                        v[b - BAR : b].mean(1),
                        v[b + k * BAR : b + (k + 1) * BAR].mean(1)
                        + 1e-9 * np.arange(BAR),
                    )[0, 1]
                    for k in range(6)
                    if b + (k + 1) * BAR <= len(v)
                ),
            )
        )


def band(x, lo, hi):
    f = np.fft.rfft(x.mean(1))
    h = np.fft.rfftfreq(len(x), 1 / SR)
    f[(h < lo) | (h > hi)] = 0
    return np.fft.irfft(f, len(x))


def rms(q):
    return 20 * np.log10(np.sqrt(np.mean(np.square(q))) / 5 + 1e-6)


def orage(dist):
    """KILL LO held while RACINE takes another bass: CUT, Old at 1 BAR, then with Fade; FREEZE at 1/8 and at SPECTRUM, held while all stops."""
    kills = ((0, 0), (1, 0), (1, 0.6))
    lines = START + [
        "ajouter Orage",
        "enlever Foret",
        "attendre 500",
        "haut Orage",
        "Note",
        "wav @WAV",
        "Play",
        "barre 1",
        "marque GRILLE",
    ]
    for n, (old, fade) in enumerate(kills):
        lines += [
            "gen Racine ACID 5",
            "param Orage KILL_LO_KL_Old %d" % old,
            "param Orage KILL_LO_KL_Fade %g" % fade,
            "valeur Orage KILL_LO_KL_Old",
            "mesures 3",
            "barre 1",
            "attendre 1700",
        ]
        lines += [
            "marque TENU %d" % n,
            "+pad 3 1",
            "ecran",
            "attendre 300",
            "gen Racine TEKNO 11",
            "marque AUTRE %d" % n,
            "mesures 4",
            "barre 1",
            "marque LACHE %d" % n,
            "-pad 3 1",
            "mesures 2",
        ]
    for grab in (1, 3):
        lines += [
            "lecture 1",
            "param Orage FREEZE_Frz_Grab %d" % grab,
            "valeur Orage FREEZE_Frz_Grab",
            "mesures 3",
            "barre 1",
            "marque GEL %d" % grab,
            "+pad 6 4",
            "attendre 700",
            "ecran",
            "lecture 0",
            "attendre 6500",
            "-pad 6 4",
            "attendre 4000",
        ]
    said, t = play("orage", lines + ["wav -", "charge"], dist)
    if not t:
        return
    names, marks, x = t
    m = x[:, names.index("MASTER")]
    g = grid(marks)
    at = {w: f for f, w in marks}
    lo = band(m, 30, 130)
    for n, (old, fade) in enumerate(kills):
        b = g + round((at["AUTRE %d" % n] - g) / BAR) * BAR
        before = lo[b - BAR : b]
        held = [lo[b + k * BAR : b + (k + 1) * BAR] for k in range(4)]
        same = [
            float(np.corrcoef(before[: BAR - 9600], h[: BAR - 9600])[0, 1])
            for h in held
        ]
        after = g + round((at["LACHE %d" % n] - g) / BAR) * BAR
        still = np.percentile(corner(m[b - 3 * BAR : b - BAR].sum(1)), 99.995)
        print(
            "KILL LO, Old = %s, Fade %.1f : grave avant %.1f dB, tenu %s dB, ressemblance avec la mesure d'avant %s, au lacher %.1f dB ; coin a l'appui x%.1f, au lacher x%.1f"
            % (
                ["CUT", "1 BAR"][old],
                fade,
                rms(before),
                " ".join("%.1f" % rms(h) for h in held),
                " ".join("%.2f" % s for s in same),
                rms(lo[after + BAR // 2 : after + BAR + BAR // 2]),
                clicks(m, at["TENU %d" % n], still),
                clicks(m, at["LACHE %d" % n], still),
            )
        )
    for grab in (1, 3):
        f = at["GEL %d" % grab]
        held = [loud(m[f + int(q * SR) : f + int((q + 1) * SR)]) for q in (3, 4.5, 6)]
        print(
            "FREEZE %s : direct %.1f LUFS, tenu a 3, 4.5, 6 s %s"
            % (
                {1: "1/8", 3: "SPECTRUM"}[grab],
                loud(m[f - 2 * BAR : f]),
                " ".join("%.1f" % h for h in held),
            )
        )


def freeze(dist):
    """FREEZE held while everything stops: the hall of 1/8, the spectrum; then let go."""
    for grab in (1, 3):
        lines = START + [
            "ajouter Orage",
            "enlever Foret",
            "enlever Racine",
            "attendre 500",
            "param Orage FREEZE_Frz_Grab %d" % grab,
            "valeur Orage FREEZE_Frz_Grab",
            "haut Orage",
            "Note",
            "wav @WAV",
            "Play",
            "barre 1",
            "marque GRILLE",
            "mesures 4",
            "barre 1",
        ]
        lines += [
            "marque TENU",
            "+pad 6 4",
            "attendre 700",
            "ecran",
            "lecture 0",
            "attendre 8000",
            "marque LACHE",
            "-pad 6 4",
            "attendre 9000",
            "marque FIN",
            "wav -",
            "charge",
        ]
        said, t = play("gel_%d" % grab, lines, dist)
        if not t:
            continue
        names, marks, x = t
        m = x[:, names.index("MASTER")]
        at = {w: f for f, w in marks}
        dry = loud(m[at["TENU"] - 2 * BAR : at["TENU"]])
        held = [
            loud(m[at["TENU"] + int(s * SR) : at["TENU"] + int((s + 1) * SR)])
            for s in (3, 5, 7)
        ]
        gone = [
            loud(m[at["LACHE"] + int(s * SR) : at["LACHE"] + int((s + 1) * SR)])
            for s in (1, 4, 7)
        ]
        q = m[at["TENU"] + 4 * SR : at["TENU"] + 7 * SR].mean(1)
        s = np.abs(np.fft.rfft(q * np.hanning(len(q)))) ** 2 + 1e-9
        flat = np.exp(np.mean(np.log(s[90:15000]))) / np.mean(s[90:15000])
        c = corner(
            m[at["TENU"] - 2 * BAR : at["TENU"]].sum(1)
        )  # what played sets the measure, not the smooth hold
        print(
            "FREEZE, Frz Grab %s : direct %.1f LUFS, tenu a 3, 5, 7 s %s, lache a 1, 4, 7 s %s ; platitude du spectre %.1f dB ; coin a l'appui x%.1f, au lacher x%.1f"
            % (
                {1: "1/8", 3: "SPECTRUM"}[grab],
                dry,
                " ".join("%.1f" % h for h in held),
                " ".join("%.1f" % h for h in gone),
                10 * np.log10(flat),
                clicks(m, at["TENU"], c.max()),
                clicks(m, at["LACHE"], c.max()),
            )
        )


def seve(dist):
    """Source 1 a square of one bar, source 2 SLOPE on it, taught to RACINE's Cutoff: its light, eighth by eighth, at three RISEs."""
    lines = START + [
        "enlever Foret",
        "enlever Canopee",
        "haut Seve",
        "Note",
        "pad 8 1",
        "jusqua 1 LFO",
        "jusqua 3 SQU",
        "tourne 4 160",
        "ecran",
    ]
    lines += [
        "pad 8 2",
        "jusqua 1 SLOPE",
        "jusqua 7 SEVE 1",
        "tourne 4 160",
        "tourne 3 -160",
        "tourne 2 -160",
        "attendu ecran SLOPE",
        "attendu ecran RISE",
        "attendu ecran FALL",
    ]
    lines += [
        "+pad 8 2",
        "+Device",
        "-Device",
        "-pad 8 2",
        "haut Racine",
        "onglet 2 1",
        "enc 2 -20",
        "enc 2 45",
        "ecran",
        "haut Seve",
        "wav @WAV",
        "Play",
        "barre 1",
        "marque GRILLE",
    ]
    rises = ("RISE 0", "RISE 0 encore", "RISE +17", "RISE +21")
    for k, r in enumerate(rises):
        lines += ([[], [], ["tourne 2 17"], ["tourne 2 4"]][k]) + [
            "ecran",
            "marque ON " + r,
            "mesures 8",
            "barre 1",
        ]
    said, t = play("seve", lines + ["wav -"], dist)
    print(
        "\n".join(
            x
            for x in said.splitlines()
            if "|" in x
            and any(w in x for w in ("SLOPE", "LFO", "SEVE  ", "RACINE  A", "WASP"))
        )
    )
    if not t:
        return
    names, marks, x = t
    v = x[:, names.index("Racine")]
    n, ref = BAR // 8, None
    for f0, w in marks:
        if not w.startswith("ON "):
            continue
        q = bars(v, marks, f0, 4).mean(1)
        f = (
            np.abs(
                np.fft.rfft(q[: len(q) // n * n].reshape(-1, n) * np.hanning(n), axis=1)
            )
            ** 2
        )
        h = np.fft.rfftfreq(n, 1 / SR)
        top = 10 * np.log10(f[:, h > 400].sum(1) + 1e-6).reshape(-1, 16).mean(0)
        ref = top if ref is None else ref
        print(
            "%s : au-dessus de 400 Hz, croche par croche sur deux mesures, contre RISE 0 (dB) %s"
            % (w[3:], " ".join("%+.0f" % z for z in top - ref))
        )


def liane(dist):
    """Liane 2 with Link at each of the notes' links: PASS against the others."""
    lines = START + [
        "enlever Foret",
        "enlever Canopee",
        "enlever Racine",
        "ajouter Liane",
        "attendre 500",
        "gen Liane POLY 5",
        "haut Liane",
        "onglet 6 2",
        "tourne 2 -20",
        "tourne 2 1",
        "ecran",
        "onglet 6 3",
        "ecran",
        "wav @WAV",
        "Play",
        "barre 1",
        "marque GRILLE",
    ]
    for k in ("FREE", "TUNE", "ADD", "PASS"):
        lines += ["jusqua 3 " + k, "ecran", "marque ON " + k, "mesures 6"]
    lines += ["wav -"]
    said, t = play("liane", lines, dist)
    print("\n".join(x for x in said.splitlines() if "|" in x)[-1300:])
    if not t:
        return
    names, marks, x = t
    v = x[:, names.index("Liane")]
    see = {w[3:]: look(bars(v, marks, f, 4)) for f, w in marks if w.startswith("ON ")}
    print(
        "LIANE, Link PASS : "
        + ", ".join(
            "de %s %.1f dB" % (k, apart(see["PASS"], s))
            for k, s in see.items()
            if k != "PASS"
        )
    )


def main(a):
    if not a:
        sys.exit(__doc__)
    dist = os.environ.get("DIST", os.path.join(ROOT, "build_app", "dist12"))
    w = a.pop(0)
    if w == "voisins":
        neighbours(
            a[0],
            int(a[1]) if len(a) > 1 else 0,
            dist,
            ["tourne " + q.replace(":", " ") for q in a[2:]],
        )
    elif w == "gestes":
        gestures([n.replace("+", " ") for n in a] or list(NEW), dist)
    else:
        {
            "lastbar": lastbar,
            "chord": chord,
            "orage": orage,
            "gel": freeze,
            "seve": seve,
            "liane": liane,
        }[w](dist)


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8")
    main(sys.argv[1:])
