"""Joue la source Navigateur d'OBS devant Sylve (33_film.txt) : la page, les images, les refus.
    python obs.py [SECONDES D'ATTENTE] [FICHIER.png]"""
import http.client, struct, sys, time
import numpy as np

PORT = 47910
wait = float(sys.argv[1]) if len(sys.argv) > 1 else 120
faux = 0


def check(ok, what):
    global faux
    faux += not ok
    print("  bon " if ok else "  FAUX", what)


def get(path, **h):
    c = http.client.HTTPConnection("127.0.0.1", PORT, timeout=5)
    c.request("GET", path, headers=h)
    return c, c.getresponse()


end = time.time() + wait
while True:
    try:
        c, r = get("/")
        break
    except OSError:
        if time.time() > end:
            sys.exit("personne ne répond")
        time.sleep(0.1)
page = r.read().decode()
check(r.status == 200 and "webgl" in page, "la page")
check(get("/over")[1].status == 200, "la page par-dessus")
check(get("/autre")[1].status == 404, "rien d'autre")
check(get("/image", Host="exemple.com")[1].status == 403, "un autre nom : refusé")
check(get("/image", **{"Sec-Fetch-Site": "cross-site"})[1].status == 403, "la page d'un autre site : refusée")
c, r = get("/image?w=640&h=360")
images, at = [], []
t0 = time.time()
while (len(images) < 60 or time.time() - t0 < 4) and time.time() < end:
    head = r.read(16)
    if len(head) < 16:
        break
    tag, w, h, n = struct.unpack("<4I", head)
    px = r.read(w * h * 3 // 2)
    check(tag == 0x564C5953 and len(px) == w * h * 3 // 2, f"image {n}") if tag != 0x564C5953 or len(px) != w * h * 3 // 2 else None
    images.append((w, h, px)), at.append(time.time())
check(len(images) >= 60, f"{len(images)} images")
if len(images) > 2:
    w, h, px = images[-1]
    y = np.frombuffer(px, np.uint8)[: w * h]
    print(f"  {w} x {h}, {(len(at) - 1) / (at[-1] - at[0]):.1f} images par seconde, lumière {y.min()} à {y.max()}")
    check((w, h) == (640, 360), "la taille demandée")
    check(y.max() > 40, "une image")
    check(images[0][2] != px, "elle bouge")
    if len(sys.argv) > 2:
        import subprocess
        subprocess.run(["ffmpeg", "-y", "-v", "error", "-f", "rawvideo", "-pix_fmt", "nv12", "-s", f"{w}x{h}", "-i", "-", "-frames:v", "1", sys.argv[2]], input=px, check=True)
print("FAUX" if faux else "bon", faux)
