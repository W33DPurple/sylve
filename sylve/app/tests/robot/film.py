"""Un film de Sylve relu : sa taille, ses images, sa durée, et le retard de l'image sur le son.
    python film.py FILM.mp4..."""
import json, subprocess, sys
import numpy as np

W, H, SR = 64, 64, 48000


def lire(p):
    s = json.loads(subprocess.run(["ffprobe", "-v", "error", "-show_streams", "-show_format", "-of", "json", p], capture_output=True, check=True).stdout)
    v = next(x for x in s["streams"] if x["codec_type"] == "video")
    a = next(x for x in s["streams"] if x["codec_type"] == "audio")
    px = subprocess.run(["ffmpeg", "-v", "error", "-i", p, "-vf", f"scale={W}:{H}", "-pix_fmt", "gray", "-f", "rawvideo", "-"], capture_output=True, check=True).stdout
    au = subprocess.run(["ffmpeg", "-v", "error", "-i", p, "-af", "pan=mono|c0=.5*c0+.5*c1", "-ar", str(SR), "-f", "f32le", "-"], capture_output=True, check=True).stdout
    return v, a, np.frombuffer(px, np.uint8).reshape(-1, H, W).astype(float), np.frombuffer(au, np.float32)


faux = 0
for p in sys.argv[1:]:
    v, a, img, son = lire(p)
    fps = eval(v["r_frame_rate"], {}, {})
    light = img.mean((1, 2))
    step = np.abs(np.diff(img, axis=0)).mean((1, 2))
    print(f"{p}\n  {v['codec_name']} {v.get('profile')} {v['width']}x{v['height']} {fps:g}/s, {len(img)} images, {int(v.get('bit_rate', 0)) / 1e6:.1f} Mb/s, {v.get('color_space')} {v.get('color_range')}")
    print(f"  {a['codec_name']} {a['sample_rate']} Hz, son {len(son) / SR:.3f} s, image {len(img) / fps:.3f} s, crête {np.abs(son).max():.2f}")
    print(f"  lumière {light.min():.0f} à {light.max():.0f}, images identiques à la précédente {int((step < 1e-9).sum())}")
    # le retard : ce qui change dans l'image contre les attaques du son
    n = int(SR / fps)
    e = np.array([np.sqrt(np.mean(son[k * n:(k + 1) * n] ** 2)) if len(son[k * n:(k + 1) * n]) else 0 for k in range(len(img))])
    x, y = np.maximum(np.diff(e), 0), step
    x, y = (x - x.mean()) / (x.std() + 1e-9), (y - y.mean()) / (y.std() + 1e-9)
    lag = range(-12, 13)
    c = [float(np.mean(x[max(0, -k):len(x) - max(0, k)] * y[max(0, k):len(y) - max(0, -k)])) for k in lag]
    k = int(np.argmax(c))
    print(f"  l'image suit le son de {lag[k] * 1000 / fps:.0f} ms (ressemblance {c[k]:.2f})")
    for ok, what in ((abs(len(img) / fps - len(son) / SR) < 0.1, "durées égales"), (np.abs(son).max() > 0.01, "du son"), (light.max() > 8, "une image"), ((step > 0.05).mean() > 0.5, "elle bouge")):
        if not ok:
            faux += 1
            print("  FAUX :", what)
print("FAUX" if faux else "bon", faux)
