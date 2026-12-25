"""10_rec.py: REC by itself at Play, played by the robot in real time (about 75 s), its files read back.
Off by default (no file, the setting saved off); on: one file from the first Play to ten seconds after the last Stop
(a Stop shorter than that does not cut it), the master's level, a second file closed clean when Sylve is left while it records.
From the root of the copy: python app/tests/robot/10_rec.py"""
import glob, json, os, shutil, struct, subprocess, sys
import numpy as np

sys.stdout.reconfigure(encoding="utf8")
ROOT = os.getcwd().replace("\\", "/")
HOME = ROOT + "/build_app/robot/10_rec"
bad = 0


def check(ok, what):
    global bad
    bad += not ok
    print("  %s : %s" % ("bon" if ok else "FAUX", what))


def play(name, lines):
    """The script played in a data folder of its own. Its folder, what Sylve printed."""
    d = "%s/%s" % (HOME, name)
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    open(d + "/s.txt", "w", encoding="utf8").write("\n".join(l.replace("@", d) for l in lines) + "\n")
    r = subprocess.run([ROOT + "/build_app/dist/Sylve.exe", "--donnees", d, "--muet", "--sans-midi", "--taille", "1280x720",
                        "--robot", d + "/s.txt", "--neuve"], cwd=ROOT + "/build_app/dist", env=dict(os.environ, SYLVE_ESSAI="1"),
                       stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=170)
    out = r.stdout.decode("utf8", "replace")
    check(r.returncode == 0, "%s : fini sans erreur (code %d)" % (name, r.returncode))
    return d, out


def wavs(d):
    return sorted(glob.glob(d + "/Recordings/*.wav"), key=os.path.getmtime)


def read(f):
    """Seconds by the header, seconds by the size, the samples (1 = full scale)."""
    b = open(f, "rb").read()
    form, _, rate, _, block, bits = struct.unpack("<HHIIHH", b[20:36])
    said, there = struct.unpack("<I", b[40:44])[0], len(b) - 44
    if form == 3:
        x = np.frombuffer(b, "<f4", offset=44, count=there // 4)
    else:
        u = np.frombuffer(b, "u1", offset=44, count=there // 3 * 3).reshape(-1, 3).astype("i4")
        x = ((u[:, 0] << 8 | u[:, 1] << 16 | u[:, 2] << 24) >> 8) / 8388607.0
    return said / block / rate, there / block / rate, x.astype("f8").reshape(-1, 2), rate


def db(x):
    return 20 * np.log10(np.sqrt(np.mean(np.square(x))) + 1e-9)


SOUND = ["bpm 120", "haut Foret", "+Shift", "New", "-Shift", "attendre 300", "rythme 1"]

print("== éteint par défaut")
d, _ = play("defaut", SOUND + ["lecture 1", "attendre 3000", "lecture 0", "attendre 500", "quitter"])
check(not wavs(d), "aucun fichier")
check(json.load(open(d + "/sylve.json")).get("recSelf") is False, "le réglage est gardé éteint")

print("== allumé : lecture 6 s, arrêt 4 s, lecture 4 s, arrêt")
d, out = play("allume", ["page 2", "attendre 200", "clic 350 682", "attendre 100"] + SOUND + [  # the button of ENREGISTREMENT
    "wav @/oreille", "marque lecture", "lecture 1", "attendre 6000", "marque arret", "lecture 0", "attendre 4000",
    "lecture 1", "attendre 4000", "marque fin", "lecture 0", "attendre 12500", "wav -",
    "lecture 1", "attendre 3000", "quitter"])
w = wavs(d)
check(json.load(open(d + "/sylve.json")).get("recSelf") is True, "le bouton allume le réglage, il est gardé")
check(len(w) == 2, "deux fichiers : la partie, puis celle coupée par la fermeture (%s)" % ", ".join(map(os.path.basename, w)))
check(all("MASTER" in os.path.basename(f) for f in w), "le master seul")
if w:
    said, there, x, rate = read(w[0])
    check(abs(said - there) < 0.01, "en-tête juste (%.2f s dit, %.2f s écrit)" % (said, there))
    check(23.5 <= there <= 25.5, "durée %.2f s, attendue 24 (6 + 4 + 4 + 10 après l'arrêt)" % there)
    n = sum(l.startswith("voie") for l in open(d + "/oreille.txt", encoding="utf8"))
    at = {l.split(" ", 1)[1].strip(): int(l.split(" ", 1)[0]) for l in open(d + "/oreille.txt", encoding="utf8") if l[0].isdigit()}
    e = np.fromfile(d + "/oreille.raw", "<f4")
    e = e[:len(e) // (2 * n) * 2 * n].reshape(-1, n, 2)[:, 0].astype("f8") * 0.1  # 10 V = full scale
    a = at["lecture"]
    here, there_ = db(x[rate:5 * rate]), db(e[a + rate:a + 5 * rate])
    check(abs(here - there_) < 0.5, "niveau %.1f dB, le master à l'oreille %.1f dB" % (here, there_))
    check(here > -40, "il y a du son")
    check(np.abs(x).max() <= 1.0 and np.mean(np.abs(x) > 0.9999) < 1e-4, "pas d'écrêtage (crête %.2f)" % np.abs(x).max())
    step = np.abs(np.diff(x[:, 0]))
    print("  crête des pas entre deux échantillons : %.3f (oreille %.3f)" % (step.max(), np.abs(np.diff(e[a:a + len(x), 0])).max()))
    check(db(x[-rate:]) < -50, "la fin est retombée (%.0f dB sur la dernière seconde)" % db(x[-rate:]))
if len(w) > 1:
    said, there, x, rate = read(w[1])
    check(abs(said - there) < 0.01 and 2.0 <= there <= 4.0, "coupé par la fermeture : %.2f s dit, %.2f s écrit, attendu 3" % (said, there))
for l in out.split("\n"):
    if "FAUX" in l or "Exception" in l:
        print(l)
print("rec : %d faux" % bad)
sys.exit(bad > 0)
