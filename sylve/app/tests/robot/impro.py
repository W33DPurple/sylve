"""impro.py N OUT WAV: writes the script of a long plausible impro (three of them), its marks in the sound. run.sh plays it, clics.py reads it."""
import sys, random
n, wav = int(sys.argv[1]), sys.argv[3]
o = []; w = lambda *a: o.extend(a); R = random.Random(n)
tap = lambda b, *m: w(*["+" + x for x in m], b, *["-" + x for x in reversed(m)])
def mark(s): w("marque " + s)
def bars(k): w("mesures %d" % k)
def go(m): w("haut " + m)
def gen(m): go(m); mark("GEN " + m); tap("New", "Shift")
def mut(m): go(m); mark("MUTATE " + m); w("New")
XL = {}
def pot(r, c, d, k=1): w(*["xlmsg BF %02X %02X" % (0x4D + 8 * r + c, 0x40 + d)] * k)
def fader(c, v): w("xlmsg BF %02X %02X" % (5 + c, v))
def but(row, c): w("xlmsg B0 %02X 7F" % ((0x25, 0x2D)[row] + c), "attendre 60", "xlmsg B0 %02X 00" % ((0x25, 0x2D)[row] + c))
def sweep(m, c, up, name="cutoff"):
    mark("XL %s %s %s" % (m, name, "monte" if up else "descend"))
    for _ in range(10): pot(0, c, 5 if up else -5); w("attendre 180")
def check(): w("son", "message", "charge")
def lock(m, step, e, d):
    go(m); w("Clip"); mark("verrou %s pas %d" % (m, step + 1)); w("+pad 8 %d" % (step % 8 + 1), "enc %d %d" % (e, d), "ecran", "-pad 8 %d" % (step % 8 + 1), "Note")
SETS = {1: (146, ["Foret", "Racine", "Canopee", "Spore", "Chant", "Orage"], []),
        2: (92, ["Foret", "Racine", "Canopee", "Brume", "Rosee", "Chant", "Recolte"], ["Spore"]),
        3: (172, ["Foret", "Epine", "Racine", "Pollen", "Graine", "Friche", "Liane", "Canopee"], ["Chant"])}
bpm, ms, out = SETS[n]
w("bpm %d" % bpm)
for m in ms:
    if m not in ("Foret", "Racine", "Canopee", "Chant"): w("ajouter " + m)
for m in out: w("enlever " + m) if m in ("Chant",) else None
w("xl 1", "reel 3000", "attendre 4000", "xlmsg B6 1E 01", "attendre 200", "xletat", "memoire", "wav " + wav)
play = [m for m in ms if m not in ("Orage", "Recolte")]
col = {m: k for k, m in enumerate(play)}
# entrances
gen(play[0]); w("Play"); bars(3); w("ecran", "son")
for m in play[1:]:
    gen(m); bars(3); w("ecran")
    if R.random() < .6: sweep(m, col[m], R.random() < .5); bars(1)
check()
# the body: what a hand does in twenty minutes, shortened
for tour in range(3):
    a, b, c = R.sample(play, 3)
    mut(a); bars(2)
    sweep(b, col[b], tour % 2 == 0); bars(1)
    lock(a, R.randrange(8), 1 + R.randrange(3), R.choice((-20, 20))); bars(1)
    go(b); mark("Undo " + b); w("Undo", "ecran"); bars(1)
    mark("XL coupe " + c); but(0, col[c]); bars(2); mark("XL rend " + c); but(0, col[c]); bars(1)
    go(a); mark("motif 2 " + a); tap("scene 1") ; bars(2); mark("motif 1 " + a); w("scene 0"); bars(1)
    go(play[0]); mark("roulement"); w("Note", "+Repeat", "+pad 8 1", "attendre 900", "-pad 8 1", "-Repeat", "Clip"); bars(1)
    go(c); w("Device"); mark("pages " + c)
    for t in (1, 3, 4): w("bas %d" % t, "enc %d %d" % (1 + R.randrange(6), R.choice((-6, 6))), "attendre 250")
    w("Note"); bars(1)
    if tour == 0:
        mark("tempo"); w("bpm %d" % (bpm + 4)); bars(1)
        mark("gel " + b); w("geler %s 1" % b); bars(3); mark("degel"); w("degeler " + b); bars(1)
    if tour == 1:
        go(c); mark("GEN neuf " + c); tap("New", "Shift"); bars(2); mark("ancre " + c); tap("New", "Delete"); bars(2)
        mark("fader " + c + " a zero")
        for v in range(100, -1, -10): fader(col[c], v); w("attendre 60")
        bars(2); mark("fader " + c + " remonte")
        for v in range(0, 101, 10): fader(col[c], v); w("attendre 60")
        bars(1)
    if tour == 2:
        x = "Spore" if n == 2 else "Rosee"
        mark("ajoute " + x); w("ajouter " + x); bars(1); gen(x); bars(3); mark("enleve " + x); w("enlever " + x); bars(1)
        mark("K"); w("touche K", "attendre 600")
    check()
# the end: everything goes, one by one, then Stop
for m in play[1:]: mark("coupe " + m); but(0, col[m]); bars(1)
mark("stop"); tap("Play", "Shift"); w("attendre 6000", "wav -"); check(); w("memoire", "ecran", "quitter")
open(sys.argv[2], "w", newline="\n").write("\n".join(o) + "\n")
