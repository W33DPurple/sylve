"""joue.py EXE ESSAI... : joue les essais des défauts graves (F1, F2 du 27/12) sur un Sylve caché, et dit pour chacun
si le défaut est là.
  EXE    ancien (Sylve12_4.exe), nouveau (Sylve12_5.exe) ou le nom d'un exe de build_app/dist
  ESSAI  008-6 048-1 ... ; TOUT = tous
Un essai = ID.txt, un script du robot. "@" = son dossier de données. "==VERDICT" sépare la mise en place de la preuve :
  BON     tout est juste                          DEFAUT  un contrôle après VERDICT est faux, ou Sylve est tombée
  INVALIDE  la mise en place a échoué : l'essai ne prouve rien
Les lignes "#! juge" appellent en plus la fonction jID de juges.py (WAV, fichiers relus) : (juste, ce qu'elle a vu)...
"#! prepare" : la fonction pID(dossier, k) avant le lancement k. "#! duree N" secondes au plus ; "#! chez NOM" : %LOCALAPPDATA% = local/NOM et sans --donnees.
"#! taille LxH" : la fenêtre, 1280x720 sinon. "#! chute" : tomber est le défaut même avant VERDICT.
"=== relance" : un lancement de plus avec ce qui suit, sur les mêmes données.
Écrit dans build/tmp/graves/EXE/ID et build/tmp/graves/EXE.json. Rien d'autre."""
import importlib.util, json, os, re, shutil, subprocess, sys, time

sys.stdout.reconfigure(encoding="utf8")
HERE = os.path.dirname(os.path.abspath(__file__)).replace("\\", "/")
ROOT = os.path.abspath(HERE + "/../../../..").replace("\\", "/")
NAMES = {"ancien": "Sylve12_4.exe", "nouveau": "Sylve12_5.exe"}


def judges():
    s = importlib.util.spec_from_file_location("juges", HERE + "/juges.py")
    m = importlib.util.module_from_spec(s)
    s.loader.exec_module(m)
    return m


def launch(exe, d, script, seconds, extra="", size="1280x720"):
    """One Sylve on the hidden desktop. Its code (cache.py's: 4 he plays, 5 no room, 124 too long), what it printed."""
    env = dict(os.environ, SYLVE_ESSAI="1", LOCALAPPDATA=(d + "/local" + extra).replace("/", "\\"))
    out = script[:-4] + ".sortie.txt"
    data = [] if extra else ["--donnees", d + "/d"]
    r = subprocess.run([sys.executable, ROOT + "/../cache.py", "--pendant-attente", "--duree", str(seconds), "--dans", ROOT + "/build_app/dist", "--sortie", out,
                        exe] + data + ["--muet", "--sans-midi", "--taille", size, "--neuve", "--robot", script],
                       capture_output=True, text=True, encoding="utf-8", errors="replace", env=env)
    said = open(out, encoding="utf-8", errors="replace").read() if os.path.exists(out) else ""
    return r.returncode, said, r.stdout


def one(exe, tag, name):
    f = "%s/%s.txt" % (HERE, name)
    if not os.path.exists(f):
        f = "%s/build/tmp/graves/sondes/%s.txt" % (ROOT, name)
    src = open(f, encoding="utf8").read()
    d = "%s/build/tmp/graves/%s/%s" % (ROOT, tag, name)
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d + "/local"), os.makedirs(d + "/d")
    seconds = int((re.search(r"^#! duree (\d+)", src, re.M) or [0, 170])[1])
    extra = (re.search(r"^#! chez (.+)$", src, re.M) or ["", ""])[1]  # %LOCALAPPDATA% = local/NAME, and no --donnees
    extra = extra and "/" + extra.strip()
    os.makedirs(d + "/local" + extra, exist_ok=True)
    out, code = "", 0
    for k, part in enumerate(src.split("=== relance\n")):
        s = "%s/s%d.txt" % (d, k)
        ready = getattr(judges(), "p" + name.replace("-", "_"), None) if "#! prepare" in src else None
        if ready:  # a session changed by hand between two launches
            ready(d, k)
        open(s, "w", encoding="utf8", newline="\n").write(part.replace("@", d))
        code, said, log = launch(exe, d, s, seconds, extra, (re.search(r"^#! taille (\S+)", src, re.M) or ["", "1280x720"])[1])
        if code in (4, 5):
            return {"etat": "PAS JOUE", "dit": [log.strip()[-120:]]}
        out += said
        if "robot : fini" not in said:
            break
    at = out.find("== VERDICT")
    setup, proof = (out[:at], out[at:]) if at >= 0 else (out, "")
    bad = lambda t: [l.strip()[:260] for l in t.splitlines() if "FAUX l." in l or "» inconnu" in l]
    good = [l.strip()[:160] for l in proof.splitlines() if l.startswith("  bon")]
    done = "robot : fini" in (out if len(src.split("=== relance\n")) == 1 else said)
    r = {"code": code, "dit": []}
    if done and bad(setup):
        return dict(r, etat="INVALIDE", dit=bad(setup))
    if not done:  # it fell, or was too long
        why = "trop long (%d s)" % seconds if code == 124 else "Sylve est tombée (code %d)" % code
        return dict(r, etat="INVALIDE" if ((at < 0 or bad(setup)) and "#! chute" not in src) or code == 124 else "DEFAUT", dit=[why, out.strip().splitlines()[-1][:200] if out.strip() else ""] + bad(out))
    said = [(True, g) for g in good] + [(False, b) for b in bad(proof)]
    if "#! juge" in src:
        said += list(getattr(judges(), "j" + name.replace("-", "_"))(d, out))
    if not said:
        return dict(r, etat="INVALIDE", dit=["aucun contrôle après VERDICT"])
    if any(ok is None for ok, _ in said):  # a judge that could not judge
        return dict(r, etat="INVALIDE", dit=[w for ok, w in said if ok is None])
    return dict(r, etat="BON" if all(ok for ok, _ in said) else "DEFAUT", dit=[("bon : " if ok else "FAUX : ") + re.sub(r"^(bon : |FAUX )", "", w) for ok, w in said])


def main(a):
    tag, todo = a[0], a[1:]
    exe = "%s/build_app/dist/%s" % (ROOT, NAMES.get(tag, tag))
    if not os.path.exists(exe):
        sys.exit("pas de " + exe)
    if todo == ["TOUT"]:
        todo = sorted(f[:-4] for f in os.listdir(HERE) if f.endswith(".txt"))
    book = "%s/build/tmp/graves/%s.json" % (ROOT, tag)
    for n in todo:
        t = time.time()
        r = one(exe, tag, n)
        r["duree"], r["quand"] = round(time.time() - t), time.strftime("%H:%M")
        print("%-8s %-9s %3d s  %s" % (n, r["etat"], r["duree"], " | ".join(r["dit"])[:int(os.environ.get("LARGE", "420"))]), flush=True)
        if r["etat"] == "PAS JOUE":
            sys.exit(4)
        kept = json.load(open(book, encoding="utf8")) if os.path.exists(book) else {}
        kept[n] = r
        json.dump(kept, open(book, "w", encoding="utf8"), ensure_ascii=False, indent=1)
        if os.environ.get("PAUSE"):
            time.sleep(float(os.environ["PAUSE"]))


main(sys.argv[1:])
