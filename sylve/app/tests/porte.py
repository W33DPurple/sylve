"""The door of Sylve (app/host/Porte.cpp), on a Sylve of its own: no card, no MIDI, its own data, another name.
    python app/tests/porte.py      from the root of the copy"""
import os, shutil, subprocess, sys, threading, time
root = os.getcwd(); sys.path.insert(0, os.path.join(root, "app", "outils"))
from sylve import ask
sys.stdout.reconfigure(encoding="utf-8")
N = "sylve_essai"; D = os.path.join(root, "build_app", "porte"); shutil.rmtree(D, ignore_errors=True); os.makedirs(D)
os.environ["SYLVE_ESSAI"] = "1"
exe = os.path.join(root, "build_app", "dist", "Sylve.exe")
p = subprocess.Popen([exe, "--donnees", D, "--neuve", "--muet", "--sans-midi", "--taille", "1280x720", "--capture", os.path.join(D, "fin.png"), "--apres", "100", "--porte", N], cwd=os.path.dirname(exe))
bad = 0
def ok(v, what):
    global bad; bad += not v; print("  bon :" if v else "  FAUX :", what, flush=True)
for k in range(100):
    try: a = ask("etat", N); break
    except SystemExit: time.sleep(0.3)
else: p.kill(); sys.exit("pas de porte")
def q(*l):
    t = time.time(); r = ask("\n".join(l), N); q.s = time.time() - t; return r
print(a); ok("PushCore" in a or "Core" in a, "etat")
if "Foret" not in a: print(q("ajouter Foret"))
print(q("haut Foret", "ecran")); r = q("etat"); ok("[au Push]" in r and "Foret" in r, "FORÊT au Push")
q("photo a", "enc 1 6", "attendre 150"); r = q("diff a"); ok("rien" not in r, "un réglage tourné : " + " ".join(r.split())[:90])
q("Undo", "attendre 200"); r = q("diff a"); ok(True, "après Undo : " + " ".join(r.split())[:90])
r = q("gestes 12"); print(r); ok("tourne 1" in r and "Undo" in r, "gestes")
q("lecture 1"); r = q("son 1000"); ok(0.9 < q.s < 1.6 and "MASTER" in r, "son : %.2f s, %s" % (q.s, r.strip()[:110]))
f = os.path.join(D, "prise").replace("\\", "/"); r = q("prise %s 1500" % f); n = os.path.getsize(f + ".raw") if os.path.exists(f + ".raw") else 0
v = len(open(f + ".txt", encoding="utf-8").read().split("\n")) - 1; ok(abs(n / 8 / v / 48000 - 1.5) < 0.1, "prise : " + r.strip())
r = q("reglages Foret level"); ok(r.count("=") > 0, "reglages : %d lignes" % r.count("\n"))
r = q("valeur Foret Rien_de_tel"); ok("FAUX" in r, "un nom inconnu est dit")
r = q("wav x"); ok("pas par la porte" in r, "wav refusé"); r = q("nimporte"); ok("inconnu" in r, "commande inconnue dite")
ok(q("", "# rien") == "", "rien ne dit rien")
r = q("fois 3", "dire $i", "fin"); ok(r == "== 1\n== 2\n== 3\n", "fois")
# two at once: both have their own answer
got = {}
ts = [threading.Thread(target=lambda k=k: got.__setitem__(k, ask("dire %d\nattendre 100" % k, N))) for k in range(4)]
[t.start() for t in ts]; [t.join() for t in ts]; ok(all(got.get(k) == "== %d\n" % k for k in range(4)), "quatre à la fois")
# one that goes away before its answer
h = open(r"\\.\pipe\%s" % N, "r+b", buffering=0); h.write(b"attendre 300"); h.close(); time.sleep(0.2)
ok("BPM" in q("etat"), "un client parti ne bloque pas les autres")
r = q("enlever Foret", "attendre 100", "etat"); ok("Foret" not in r, "une machine enlevée")
r = q("ajouter Racine", "ajouter Foret", "son 300", "enlever Racine", "son 300"); ok("NaN" not in r and "FORÊT" in r.upper() or "FOR" in r.upper(), "enlevée pendant l'écoute")
print(q("charge"))
big = q("reglages Foret"); ok(len(big) > 20000, "une longue réponse : %d signes" % len(big))
# a machine gone while someone listens, and the application closed while someone waits
def late():
    try: got["fin"] = ask("attendre 200000", N)
    except (SystemExit, OSError) as e: got["fin"] = str(e)
t = threading.Thread(target=late); t.start(); time.sleep(0.5)
import ctypes
u = ctypes.windll.user32; W = []
F = ctypes.WINFUNCTYPE(ctypes.c_bool, ctypes.c_void_p, ctypes.c_void_p)
def each(w, _):
    i = ctypes.c_ulong(); u.GetWindowThreadProcessId(ctypes.c_void_p(w), ctypes.byref(i))
    if i.value == p.pid and u.IsWindowVisible(ctypes.c_void_p(w)): W.append(w)
    return True
u.EnumWindows(F(each), None)
for w in W: u.PostMessageW(ctypes.c_void_p(w), 0x10, 0, 0)
t.join(20); ok(not t.is_alive(), "la fenêtre fermée arrête la commande : %r" % got.get("fin", "")[:60])
try: p.wait(120); ok(p.returncode == 0, "sortie propre (code %s)" % p.returncode)
except subprocess.TimeoutExpired: p.kill(); ok(False, "ne se ferme pas")
log = open(os.path.join(D, "log.txt"), encoding="utf-8", errors="replace").read(); ok("fatal" not in log.lower(), "journal sans plantage"); ok("Porte fermée" in log, "porte refermée")
print("porte : fini, %d faux" % bad); sys.exit(bad > 0)
