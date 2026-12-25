"""12_chant.py [a|b|c|d ...]: CHANT's writer and FLOW played by the robot in the real Sylve (about two minutes).
a  Shift + New, New, their Undo; pages 3 GEN, 4 KEEP, 5 FLOW of + STYLE, every encoder: a turn, Undo, Redo, Undo; History
b  FLOW ON, PHRASE, OFF: the phrase comes back as it was; New on the loop, Shift + Record keeps it, Undo
c  a link of CANOPEE by "CHA FLOW", a knob of the XL on Lock (LEARN); saved, opened again: the same project
d  a project of before FLOW (12_avant.json, a link by each source per note, written by that Sylve): the same sources, the same phrase
From the root of the copy: python app/tests/robot/12_chant.py. SYLVE_EXE = another executable.
12_chant.py avant OLD.exe OUT.json writes the project of before again."""
import json, os, re, shutil, subprocess, sys

sys.stdout.reconfigure(encoding="utf8")
ROOT = os.getcwd().replace("\\", "/")
HOME = ROOT + "/build_app/robot/12_chant"
EXE = os.environ.get("SYLVE_EXE", ROOT + "/build_app/dist/Sylve.exe")
TAR = os.environ.get("SystemRoot", "C:/Windows") + "/System32/tar.exe"  # it reads zstd
BEFORE = ROOT + "/app/tests/robot/12_avant.json"
bad = 0


def check(ok, what):
    global bad
    bad += not ok
    print("  %s : %s" % ("bon" if ok else "FAUX", what))
    return ok


def play(name, lines, exe=EXE, wait=170):
    """The script played in a data folder of its own ("@" = that folder); its folder."""
    global bad
    d = "%s/%s" % (HOME, name)
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    open(d + "/s.txt", "w", encoding="utf8", newline="\n").write("\n".join(l.replace("@", d) for l in lines) + "\n")
    r = subprocess.run([exe, "--donnees", d, "--muet", "--sans-midi", "--taille", "1280x720", "--robot", d + "/s.txt", "--neuve"],
                       cwd=os.path.dirname(exe), env=dict(os.environ, SYLVE_ESSAI="1"), stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=wait)
    out = r.stdout.decode("utf8", "replace")
    open(d + "/out.txt", "w", encoding="utf8").write(out)
    said = [l for l in out.split("\n") if l.startswith("==") or "FAUX" in l or "Exception" in l or "robot :" in l or "inconnu" in l]
    print("\n".join(said))
    bad += out.count("FAUX l.")
    log = open(d + "/log.txt", encoding="utf8", errors="replace").read() if os.path.exists(d + "/log.txt") else ""
    check("robot : fini" in out and "fatal" not in log, "%s : allé au bout (code %d)" % (name, r.returncode))
    return d


def project(f):
    """A saved project as Python has it: a .vcv is an archive, an old one plain JSON."""
    b = open(f, "rb").read()
    if b[:1] != b"{":
        b = subprocess.run([TAR, "-xOf", f, "./patch.json"], stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout \
            or subprocess.run([TAR, "-xOf", f, "patch.json"], stdout=subprocess.PIPE).stdout
    return json.loads(b.decode("utf8"))


def machine(p, model):
    return next(m for m in p["modules"] if m["model"] == model)


def gaps(x, y, at=""):
    """Where two saves differ."""
    if isinstance(x, (int, float)) and isinstance(y, (int, float)):
        return [] if abs(x - y) <= 1e-5 * max(1, abs(y)) else [(at, x, y)]
    if type(x) != type(y):
        return [(at, x, y)]
    if isinstance(x, dict):
        return [g for k in sorted(set(x) | set(y)) for g in gaps(x.get(k), y.get(k), at + "/" + k)]
    if isinstance(x, list):
        n = max(len(x), len(y))
        return [g for i in range(n) for g in gaps(x[i] if i < len(x) else None, y[i] if i < len(y) else None, "%s/%d" % (at, i))]
    return [] if x == y else [(at, x, y)]


def same(a, b, what, but=()):
    g = [q for q in gaps(a, b) if not any(k in q[0] for k in but)]
    return check(not g, what + "".join("\n      %s : %s > %s" % (p, str(x)[:90], str(y)[:90]) for p, x, y in g[:8]))


def shift(b):
    return ["+Shift", b, "-Shift"]


GEN = shift("New")
UNDO, REDO = ["Undo", "attendre 100"], shift("Undo") + ["attendre 100"]


def tried(page, e, n):
    """A turn of encoder e, Undo, Redo, Undo."""
    return ["dire page %d, encodeur %d" % (page, e), "onglet 8 %d" % page, "attendre 60", "photo a", "enc %d %d" % (e, n), "attendre 100",
            "attendu change a", "photo b"] + UNDO + ["attendu egal a"] + REDO + ["attendu egal b"] + UNDO + ["attendu egal a"]


def a():
    print("== a : GEN, les pages, Undo")
    l = ["bpm 140", "haut Chant", "attendre 200"]
    for k in range(5):
        l += ["photo g"] + GEN + ["attendre 150", "attendu change g", "sauver @/g%d.vcv" % k]
    l += ["New", "attendre 150"]
    for k in range(4, -1, -1):  # the seed goes on, or the next GEN would write the one undone again
        l += UNDO + ["sauver @/u%d.vcv" % k]
    l += ["dire GEN en marche", "lecture 1"]
    for k in range(6):
        l += ["photo m"] + GEN + ["mesures 1.2", "attendu change m"]
    l += ["ecran GEN en marche", "lecture 0", "attendre 200"]
    for e in range(1, 9):
        l += tried(3, e, 4)
    for e in (1, 2, 3, 4, 5):
        l += tried(4, e, 2)
    l += ["dire History", "onglet 8 4", "sauver @/h0.vcv", "enc 8 -2", "attendre 100", "ecran History", "sauver @/h1.vcv"] + UNDO + ["sauver @/h2.vcv"] + REDO + ["sauver @/h3.vcv"] + UNDO
    for flow in (0, 1):
        l += ["dire FLOW %s, à l'arrêt" % ("ON" if flow else "OFF"), "onglet 8 5"] + (["enc 1 1", "attendu ecran ON"] if flow else tried(5, 1, 1))
        for e, n in ((2, -4), (3, 3), (4, -4), (5, -4), (6, 4), (7, -4), (8, 4)):
            l += tried(5, e, n)
    l += ["ecran FLOW"]
    d = play("a", l)
    g, u = ([notes(machine(project("%s/%s%d.vcv" % (d, n, k)), "Chant")["data"]) for k in range(5)] for n in "gu")
    h = [machine(project("%s/h%d.vcv" % (d, k)), "Chant")["data"] for k in range(4)]
    h = [(notes(x), x.get("genSet")) for x in h]
    check(h[0] != h[1] and h[2] == h[0] and h[3] == h[1], "History : une phrase d'avant, Undo, Redo")
    check(all(g[i] != g[j] for i in range(5) for j in range(i)), "cinq Shift + New : cinq phrases")
    check(g == u, "New puis cinq GEN défaits un à un : chaque phrase revient")


def b():
    print("== b : ON, PHRASE, OFF, garder")
    l = ["bpm 140", "haut Chant"] + GEN + ["attendre 200", "onglet 8 5", "lecture 1", "mesures 1", "sauver @/0.vcv",
         "enc 1 1", "attendu ecran ON", "mesures 4", "ecran ON", "leds", "sauver @/on.vcv",
         "enc 1 1", "attendu ecran PHRASE", "mesures 4", "ecran PHRASE", "sauver @/ph.vcv",
         "enc 1 -2", "attendu ecran OFF", "mesures 2", "ecran OFF", "sauver @/off.vcv",
         "dire garder", "enc 1 1", "enc 2 100", "attendre 100", "mesures 5", "sauver @/lock.vcv"]
    l += shift("Rec") + ["attendre 60", "ecran gardé", "attendu ecran KEPT", "mesures 1", "sauver @/kept.vcv"] + UNDO + ["mesures 1", "sauver @/undo.vcv",
         "dire New sur la boucle", "photo n", "New", "mesures 1", "attendu change n", "sauver @/new.vcv"] + GEN + ["mesures 1", "sauver @/gen.vcv",
         "ecran GEN"] + UNDO + UNDO + ["lecture 0", "attendre 200", "sauver @/back.vcv"]
    d = play("b", l)
    c = {n: machine(project("%s/%s.vcv" % (d, n)), "Chant")["data"] for n in ("0", "on", "ph", "off", "lock", "kept", "undo", "new", "gen", "back")}
    for n in ("on", "ph", "off", "lock", "undo", "new", "gen", "back"):
        same(notes(c["0"]), notes(c[n]), "phrase intacte : " + n)
    same(c["0"], c["off"], "OFF : tout CHANT comme avant", ("flowLoops", "/editor", "/live"))
    cells = lambda q, at=0: next((x["cells"] for x in q.get("flowLoops", []) if x["at"] % 2 == at), None)
    check(cells(c["on"]) and cells(c["ph"], 1), "les deux boucles sont gardées")
    check(notes(c["kept"]) != notes(c["0"]), "Shift + Record a écrit la phrase")
    check(cells(c["lock"]) == cells(c["undo"]), "Lock 100 : la boucle ne bouge plus")
    check(cells(c["new"]) != cells(c["undo"]) and cells(c["gen"]) != cells(c["new"]), "New et Shift + New changent la boucle")
    check(cells(c["back"]) == cells(c["undo"]), "deux Undo rendent la boucle")


def notes(d):
    """The phrases of the scenes, without their settings."""
    return dict(re.findall(r" P(\d+),(.*?)(?= [A-Z]\d|$)", d["chant"], re.S))


def c():
    print("== c : lien, XL, projet rouvert")
    l = ["bpm 138", "haut Canopee", "Note", "+AddTrk", "enc 1 60", "-AddTrk", "onglet 5 8", "jusqua 1 CHA FLOW", "ecran lien",
        "haut Chant"] + GEN + ["attendre 200", "onglet 8 3", "enc 1 3", "enc 4 -5", "enc 8 7", "onglet 8 4", "enc 3 1",
        "onglet 8 5", "enc 1 1", "enc 3 -4", "enc 6 3", "enc 8 5",
        "dire la XL apprend Lock", "xl 1", "reel 3000", "attendre 4000", "xlmsg B6 1E 01", "attendre 200", "xlmsg B0 76 7F", "xlmsg B0 76 00", "xletat",
        "xlmsg BF 4D 45", "attendre 100", "onglet 8 5", "enc 2 -3", "attendre 100", "xlmsg B0 76 7F", "xlmsg B0 76 00", "attendre 1500", "xletat", "ecran FLOW",
        "dire la XL tourne Lock", "photo x", "xlmsg BF 4D 30", "attendre 100", "xlmsg BF 4D 30", "attendre 300", "attendu change x", "diff x", "ecran XL"] + [
        "dire le lien bouge la CANOPÉE", "lecture 1", "haut Canopee", "Note"] + ["mesures 0.3", "ecran NOTE"] * 5 + [
        "vue liens", "attendre 300", "capture @/liens.png", "vue machine", "haut Chant", "onglet 8 5", "enc 2 100", "mesures 3", "lecture 0", "attendre 300",
        "sauver @/un.vcv", "quitter"]
    one = play("c", l) + "/un.vcv"
    two = play("c2", ["ouvrir " + one, "attendre 500", "sauver @/deux.vcv", "haut Chant", "onglet 8 5", "ecran rouvert", "lecture 1", "mesures 4", "lecture 0",
                      "attendre 200", "sauver @/joue.vcv"])
    p, q, r = project(one), project(two + "/deux.vcv"), project(two + "/joue.vcv")
    check(any(k[1] == "CHANT.FLOW" for k in links(p)), "le lien est gardé sous CHANT.FLOW : %s" % links(p))
    for m in p["modules"]:
        same(m, machine(q, m["model"]), "rouvert : " + m["model"], ("/pos", "/genLevel", "/turing", "/launchXl/in/", "/launchXl/out/"))  # measured, drawn, the XL not plugged
    x, y = machine(q, "Chant")["data"], machine(r, "Chant")["data"]
    check(bool(x.get("flowLoops")), "la boucle est dans le projet")
    same(x.get("flowLoops"), y.get("flowLoops"), "Lock 100, quatre mesures plus tard : la même boucle")
    same(notes(x), notes(y), "et la même phrase dessous")


def d():
    print("== d : un projet d'avant FLOW")
    p = project(BEFORE)
    f = play("d", ["ouvrir " + BEFORE, "attendre 500", "sauver @/relu.vcv", "haut Canopee", "onglet 5 8", "ecran ROUTES", "haut Chant", "onglet 8 5", "ecran FLOW", "attendu ecran OFF"])
    q = project(f + "/relu.vcv")
    check({"NENV", "NLFO", "NVEL", "NKEY", "NPRESS", "NRND"} <= {k[1] for k in links(p)}, "le projet a les six sources par note")
    same(links(p), links(q), "liaisons relues : %s" % ", ".join(k[1] for k in links(q)))
    for m in p["modules"]:
        same(m, machine(q, m["model"]), "relu : " + m["model"], ("/pos", "/version", "/genLevel", "/turing", "/answer/flow"))
    new = {k: round(v, 3) for k, v in machine(q, "Chant")["data"]["answer"].items() if k.startswith("flow")}
    same({"flow": 0, "flowlock": .5, "flowsteps": 16, "flowfill": .5, "flowspread": .5, "flowbias": 0, "flowchord": .5, "flowjump": .25}, new, "FLOW éteint, ses réglages à leur défaut")


def before(exe, out):
    """The project of before: six links of CANOPEE by its sources per note, two plain ones, a phrase and pages 3 and 4 of CHANT."""
    l = ["bpm 138", "haut Canopee"] + GEN + ["attendre 300", "onglet 1 1", "jusqua 3 Vector", "Note", "attendre 500"]
    for k in range(1, 7):
        l += ["+AddTrk", "+pad 5 %d" % k, "enc %d %d" % ((k - 1) % 3 + 1, 3 + k), "-pad 5 %d" % k, "-AddTrk", "attendre 60"]
    l += ["+AddTrk", "enc 7 5", "-AddTrk", "+AddTrk", "+pad 8 3", "enc 8 -4", "-pad 8 3", "-AddTrk", "ecran", "haut Chant"] + GEN + [
        "attendre 200", "onglet 8 3", "enc 1 4", "enc 3 -5", "enc 8 6", "onglet 8 4", "enc 3 1", "attendre 200", "sauver @/avant.vcv"]
    p = project(play("avant", l, exe) + "/avant.vcv")
    p.pop("path", None)
    json.dump(p, open(out, "w", encoding="utf8", newline="\n"), ensure_ascii=False, separators=(",", ":"))
    print("  liaisons :", links(p), "%d octets" % os.path.getsize(out))


def links(p, model="Canopee"):
    return [(r["target"], r["source"], round(r["amount"], 4)) for r in machine(p, model)["data"].get("modRoutes", [])]


if __name__ == "__main__":
    if sys.argv[1:2] == ["avant"]:
        before(sys.argv[2].replace("\\", "/"), sys.argv[3])
        sys.exit(bad > 0)
    which = sys.argv[1:] or ["a", "b", "c", "d"]
    for w in which:
        globals()[w]()
    print("chant : %d faux" % bad)
    sys.exit(bad > 0)
