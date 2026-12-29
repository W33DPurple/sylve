"""Les images de la page GitHub, à partir des captures du robot. Appelé par images_page.sh.

    images_page.py ecran              dit la taille et l'échelle des captures que cet écran permet
    images_page.py sons DOSSIER       six morceaux faits par nos outils, pour les platines
    images_page.py images TRAVAIL     captures de TRAVAIL/brut et TRAVAIL/gif -> app/images
    images_page.py controle [DEPUIS]  chaque image citée par les trois pages existe, a sa taille, a été refaite, ne pèse pas trop
"""

import glob, os, re, subprocess, sys

APP = os.path.dirname(os.path.dirname(os.path.abspath(__file__))).replace("\\", "/")
IMAGES = APP + "/images"
MACHINES = "foret rosee liane epine racine spore canopee chant source pollen brume friche atelier lisiere graine recolte orage ecorce seve sentier luciole confluence".split()
FENETRES = ("sylve", "links", "amp", "mixer")  # la fenêtre entière, 1280 x 720 à l'échelle 2 ou 1.5
SANS_LIGNE = "chant atelier lisiere recolte sentier luciole seve confluence".split()  # pas de ligne ALL SCENES au-dessus de la page
GIF = ("foret", "racine", "canopee", "spore", "chant", "luciole")  # l'ordre de l'animation
PAGES = ((APP + "/README.md", APP + "/.."), (APP + "/README-FR.md", APP), (APP + "/MACHINES.md", APP))
LARGE_GUIDE = 1920  # app/docs/quick-guide.jpg
VIGNETTE = 880  # deux par ligne dans la page : 400 à l'écran, le double sur un écran fin
KO = {"machines/": 170, "machines/large/": 700, "": 1900, "gif": 5000}


def ecran():
    import ctypes

    u = ctypes.windll.user32
    u.SetProcessDPIAware()
    print("2560x1440 2 1820x1440 1.4" if u.GetSystemMetrics(0) >= 2560 and u.GetSystemMetrics(1) >= 1440 else "1920x1080 1.5 1300x1000 1")


def sons(d):
    argv, sys.argv = sys.argv, ["platines.py", d]
    sys.path.insert(0, APP + "/tests/robot")
    os.makedirs(d, exist_ok=True)
    import platines  # il écrit aussi les siens

    sys.argv = argv
    for k, (nom, bpm, note, genre) in enumerate((("tide", 122, 0, "Dub"), ("cedar", 124, 3, "House"), ("ember", 126, 5, "Techno"), ("slate", 128, 7, "Techno"), ("moss", 124, 2, "Dub"), ("lantern", 122, 9, "House"))):
        platines.ecrire("%s/%s.wav" % (d, nom), platines.morceau(float(bpm), note, 56, 0.2 + 0.1 * k, k + 3), nom.capitalize(), "Sylve", genre)
    for f in ("nord", "sud", "faux"):
        os.remove("%s/%s.wav" % (d, f))


def lit(p):
    import cv2, numpy as np

    i = cv2.imdecode(np.fromfile(p, np.uint8), 1) if os.path.exists(p) else None
    return i


def ecrit(p, i, *q):
    import cv2

    os.makedirs(os.path.dirname(p), exist_ok=True)
    ok, b = cv2.imencode(p[p.rindex(".") :], i, list(q))
    b.tofile(p)


def la_page(i, nom):
    """La page de la machine, entière : à droite de la liste, sous la barre, au-dessus des onglets du bas."""
    e = i.shape[1] / 1280
    return i[round((54 if nom in SANS_LIGNE else 84) * e) : round(i.shape[0] - 58 * e), round(236 * e) :]


def images(t):
    import cv2, numpy as np

    faux, vues = [], {}
    for n in FENETRES + ("arrangement",):
        i = lit("%s/brut/%s.png" % (t, n))
        if i is None:
            faux.append("pas de capture : " + n)
            continue
        p = "%s/%s.png" % (IMAGES, n)
        ecrit(p, i, 16, 9)
        if os.path.getsize(p) > KO[""] * 1000:  # trop lourde : 1920 de large
            ecrit(p, cv2.resize(i, (1920, round(i.shape[0] * 1920 / i.shape[1])), interpolation=cv2.INTER_AREA), 16, 9)
    for n in MACHINES:
        i = lit("%s/brut/%s.png" % (t, n))
        if i is None:
            faux.append("pas de capture : " + n)
            continue
        i = la_page(i, n)
        petite = cv2.resize(i, (640, round(i.shape[0] * 640 / i.shape[1])), interpolation=cv2.INTER_AREA)
        if petite.std() < 12:
            faux.append("page presque vide : " + n)
        for m, v in vues.items():
            if v.shape == petite.shape and np.abs(v.astype(int) - petite).mean() < 3:
                faux.append("%s et %s sont la même image" % (m, n))
        vues[n] = petite
        ecrit("%s/machines/%s.jpg" % (IMAGES, n), cv2.resize(i, (VIGNETTE, round(i.shape[0] * VIGNETTE / i.shape[1])), interpolation=cv2.INTER_AREA), 1, 86)
        ecrit("%s/machines/large/%s.jpg" % (IMAGES, n), i, 1, 88)
    g = lit(t + "/brut/guide.png")  # la capture numérotée du guide rapide, à la taille qu'elle a
    if g is None:
        faux.append("pas de capture : guide")
    else:
        ecrit(APP + "/docs/quick-guide.jpg", cv2.resize(g, (LARGE_GUIDE, round(g.shape[0] * LARGE_GUIDE / g.shape[1])), interpolation=cv2.INTER_AREA), 1, 88)
    faux += anime(t)
    planche(t, vues)
    for f in faux:
        print("  FAUX", f)
    return len(faux)


def anime(t):
    """Dix images par seconde, une machine après l'autre ; plus petite et avec moins de couleurs tant qu'elle pèse trop."""
    d, k, faux = t + "/suite", 0, []
    os.makedirs(d, exist_ok=True)
    for f in glob.glob(d + "/*.png"):
        os.remove(f)
    import cv2

    for n in GIF:
        l = sorted(glob.glob("%s/gif/%s_*.png" % (t, n)), key=lambda p: [int(x) for x in re.findall(r"_(\d+)", os.path.basename(p))])
        if len(l) < 24:
            faux.append("animation, %s : %d images" % (n, len(l)))
        for p in l:
            i = la_page(lit(p), n)
            i = cv2.resize(i, (960, round(i.shape[0] * 960 / i.shape[1])), interpolation=cv2.INTER_AREA)
            v = 570 - i.shape[0]  # la même hauteur pour toutes : un bord de la couleur du coin
            i = cv2.copyMakeBorder(i, max(0, v // 2), max(0, v - v // 2), 0, 0, cv2.BORDER_CONSTANT, value=[int(c) for c in i[2, 2]])
            ecrit("%s/%04d.png" % (d, k), i[:570])
            k += 1
    if not k:
        return faux
    for large, couleurs in ((960, 128), (880, 112), (800, 96), (720, 64)):
        f = "[0:v]scale=%d:-2:flags=lanczos,split[a][b];[a]palettegen=max_colors=%d:stats_mode=diff[p];[b][p]paletteuse=dither=none:diff_mode=rectangle" % (large, couleurs)
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-threads", "3", "-framerate", "10", "-i", d + "/%04d.png", "-filter_complex", f, IMAGES + "/play.gif"], check=True)
        if os.path.getsize(IMAGES + "/play.gif") < KO["gif"] * 1000:
            break
    return faux


def planche(t, vues):
    """Toutes les vignettes sur une image, à regarder avant de publier."""
    import cv2, numpy as np

    l = []
    for n, i in vues.items():
        c = np.zeros((400, 640, 3), np.uint8)
        c[: min(376, i.shape[0])] = i[:376]
        cv2.putText(c, n, (8, 394), 0, 0.6, (255, 255, 255), 1, cv2.LINE_AA)
        l.append(c)
    while len(l) % 4:
        l.append(np.zeros((400, 640, 3), np.uint8))
    if l:
        ecrit(t + "/planche.jpg", np.vstack([np.hstack(l[k : k + 4]) for k in range(0, len(l), 4)]), 1, 85)


def citees():
    r = {}
    for p, base in PAGES:
        s = open(p, encoding="utf8").read()
        for q in re.findall(r'(?:src|href)="([^"]+)"', s) + re.findall(r"\]\(([^)\s]+)\)", s):
            if q.startswith(("http", "#", "mailto:")):
                continue
            r.setdefault(os.path.normpath(os.path.join(base, q.split("#")[0])).replace("\\", "/"), set()).add(os.path.basename(p))
    return r


def controle(depuis=0.0):
    faux, poids, C = [], 0, citees()
    ici = IMAGES + "/"
    for p in sorted(C):
        n, ou = p[len(ici) :] if p.startswith(ici) else "", ", ".join(sorted(C[p]))
        if not os.path.exists(p):
            faux.append("%s n'existe pas (%s)" % (p[len(APP) - 4 :], ou))
            continue
        if not n:
            continue
        ko = os.path.getsize(p) / 1000
        i = lit(p) if not n.endswith(".gif") else None
        h, w = i.shape[:2] if i is not None else (0, 0)
        d = n[: n.rfind("/") + 1]
        if ko > KO["gif" if n.endswith(".gif") else d]:
            faux.append("%s pèse %d ko" % (n, ko))
        if d == "machines/" and not (w == VIGNETTE and 0.53 <= h / w <= 0.625):
            faux.append("%s fait %dx%d, pas %d de large" % (n, w, h, VIGNETTE))
        if d == "machines/large/" and w < 1500:
            faux.append("%s fait %dx%d" % (n, w, h))
        if not d and n.endswith(".png") and n != "download.png" and w < 1800 and n != "arrangement.png":
            faux.append("%s fait %dx%d" % (n, w, h))
        if n != "download.png" and os.path.getmtime(p) < depuis:
            faux.append("%s n'a pas été refaite" % n)
        if "README.md" in C[p] and d != "machines/large/":
            poids += ko
    for n in MACHINES:
        if "%smachines/%s.jpg" % (ici, n) not in C:
            faux.append("%s n'est citée nulle part" % n)
    for f in glob.glob(IMAGES + "/**/*.*", recursive=True):
        if f.replace("\\", "/") not in C:
            print("  plus citée par aucune page :", f.replace("\\", "/")[len(ici) :])
    for f in faux:
        print("  FAUX", f)
    print("contrôle : %d fichiers cités, README.md charge %.1f Mo, %d faux" % (len(C), poids / 1000, len(faux)))
    return len(faux)


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf8")
    a = sys.argv[1:]
    if a[:1] == ["ecran"]:
        ecran()
    elif a[:1] == ["sons"]:
        sons(a[1])
    elif a[:1] == ["images"]:
        sys.exit(1 if images(a[1]) else 0)
    elif a[:1] == ["controle"]:
        sys.exit(1 if controle(os.path.getmtime(a[1]) if len(a) > 1 else 0.0) else 0)
    else:
        sys.exit(__doc__)
