"""Les pistes audio, mesurées. Fabrique des WAV connus, joue 27_audio.txt, puis lit les fichiers exportés :
la place de chaque temps à l'échantillon, la hauteur après étirement. À lancer de la racine de la copie :
    python app/tests/robot/audio.py            tout
    python app/tests/robot/audio.py mesurer    les fichiers déjà écrits
"""
import math
import os
import subprocess
import sys
import wave
from pathlib import Path

import numpy as np

SONS = Path("build_app/robot/27_sons")
SORTIE = Path("build_app/robot/27_audio")
PLAFOND = 93  # le true peak du master (CEILING, allumé d'usine) : 1,5 ms + 21 échantillons, pour les machines comme pour les pistes
QUANTUM = 32  # réglage d'usine ; le son des machines, donc des pistes, arrive deux quanta après la mesure
faux = 0


def temps(k, t):
    """Le temps numéro k d'un fichier : un son bref, chacun à sa fréquence. `t` en secondes depuis son début."""
    f = 700.0 + 130.0 * (k % 8)
    return np.where(t >= 0, np.exp(-np.maximum(t, 0) * 60.0) * np.sin(2 * math.pi * f * t), 0.0) * 0.6


def ecrire(nom, voies, rate):
    x = np.stack(voies, axis=1)
    with wave.open(str(SONS / nom), "wb") as f:
        f.setnchannels(x.shape[1])
        f.setsampwidth(2)
        f.setframerate(rate)
        f.writeframes((np.clip(x, -1, 1) * 32767).round().astype("<i2").tobytes())


def fabriquer():
    SONS.mkdir(parents=True, exist_ok=True)
    t = np.arange(4 * 48000) / 48000  # deux mesures à 120
    ecrire("clics_120bpm.wav", [sum(temps(k, t - 0.5 * k) for k in range(8))], 48000)
    t = np.arange(int(9.6 * 48000)) / 48000  # quatre mesures à 100
    ecrire("la_100bpm.wav", [0.5 * np.sin(2 * math.pi * 440 * t)], 48000)
    t = np.arange(int(3.84 * 44100)) / 44100  # deux mesures à 125
    ecrire("stereo_125bpm.wav", [0.3 * np.sin(2 * math.pi * 220 * t), 0.3 * np.sin(2 * math.pi * 330 * t)], 44100)


def lire(nom):
    d = [p for p in SORTIE.glob("*.wav") if p.stem == nom or p.stem.startswith(nom + " ") or p.stem.startswith(nom + "_")]
    if not d:
        return None, 0
    b = d[0].read_bytes()
    voies, rate = int.from_bytes(b[22:24], "little"), int.from_bytes(b[24:28], "little")
    bits, fmt = int.from_bytes(b[34:36], "little"), int.from_bytes(b[20:22], "little")
    corps = b[44:]
    if bits == 32 and fmt == 3:
        x = np.frombuffer(corps[: len(corps) // 4 * 4], "<f4").astype(float)
    else:
        q = np.frombuffer(corps[: len(corps) // 3 * 3], np.uint8).reshape(-1, 3).astype(np.int32)
        x = ((q[:, 0] << 8 | q[:, 1] << 16 | q[:, 2] << 24) / 2147483648.0).astype(float)
    return x[: len(x) // voies * voies].reshape(-1, voies), rate


def dit(quoi, ok, valeur):
    global faux
    faux += not ok
    print(f"  {quoi} : {valeur}{'' if ok else '   FAUX'}")


def ecart(x, rate, k, ou):
    """De combien d'échantillons le temps k est à côté de `ou` (secondes) : le sommet de la corrélation, interpolé."""
    n, bord = int(0.05 * rate), int(0.03 * rate)
    modele = temps(k, np.arange(n) / rate)
    a = int(round(ou * rate)) + 2 * QUANTUM + PLAFOND - bord
    bout = np.concatenate([np.zeros(max(0, -a)), x[max(0, a): a + n + 2 * bord]])
    bout = np.pad(bout, (0, max(0, n + 2 * bord - len(bout))))
    c = np.correlate(bout, modele, "valid")
    i = int(np.argmax(c))
    fin = 0.0
    if 0 < i < len(c) - 1:
        d = c[i - 1] - 2 * c[i] + c[i + 1]
        fin = 0.5 * (c[i - 1] - c[i + 1]) / d if d else 0.0
    return i + fin - bord - (ou * rate - round(ou * rate)), c[i] / float(np.dot(modele, modele))


def clics(nom, bpm, places, au_plus):
    """places : (temps de la chanson, numéro du temps du fichier), depuis le début de l'export."""
    x, rate = lire(nom)
    if x is None:
        return dit(nom, False, "pas de fichier")
    e = [ecart(x[:, 0], rate, k, b * 60.0 / bpm) for b, k in places]
    pire = max(abs(d) for d, _ in e)
    fort = min(g for _, g in e)
    dit(f"{nom} ({bpm:g} bpm), {len(e)} temps, le plus loin de sa place", pire <= au_plus * rate / 1000 + 0.01 and fort > 0.02, f"{pire:.2f} échantillons ({1000 * pire / rate:.2f} ms), force {fort:.2f}")


def mesurer():
    huit = [(4 + k, k) for k in range(8)]
    clics("memes", 120, huit, 1.0 / 48)  # à l'échantillon
    clics("encore", 120, huit, 1.0 / 48)
    clics("vite", 137, huit, 14.0)
    clics("lent", 96, huit, 14.0)
    clics("tourne", 120, [(k, k % 8) for k in range(16)], 1.0 / 48)
    x, rate = lire("muet")
    dit("muet : rien", x is not None and float(np.abs(x).max()) < 1e-4, "pas de fichier" if x is None else f"crête {float(np.abs(x).max()):.6f}")
    x, rate = lire("la")
    if x is None:
        return dit("la", False, "pas de fichier")
    y = x[int(0.5 * rate): int(7.0 * rate), 0]
    s = np.abs(np.fft.rfft(y * np.hanning(len(y)), 1 << 20))
    f = int(np.argmax(s)) * rate / (1 << 20)
    dit("un la joué 1,25 fois plus vite : sa hauteur", abs(f - 440.0) < 1.0, f"{f:.2f} Hz")


if __name__ == "__main__":
    if "mesurer" not in sys.argv:
        fabriquer()
        r = subprocess.run(["bash", "app/tests/robot/run.sh", "27_audio"], env={**os.environ, "DUREE": "400"})
        faux += r.returncode != 0
    print("pistes audio, les fichiers écrits :")
    mesurer()
    print(f"{faux} faux")
    sys.exit(faux != 0)
