"""Deux morceaux fabriqués pour 31_platines.txt : grosse caisse, charley, basse, une introduction sans basse.
    python platines.py DOSSIER"""
import struct, sys, wave
import numpy as np
SR = 44100


def morceau(bpm, note, bars, first, seed):
    r = np.random.default_rng(seed)
    beat = 60 / bpm
    n = int((first + bars * 4 * beat + 1) * SR)
    x = np.zeros(n)
    def put(at, y, g):
        i = int(round(at * SR)); y = y[:max(0, n - i)]; x[i:i + len(y)] += g * y
    t = np.arange(int(0.25 * SR)) / SR
    kick = np.sin(2 * np.pi * (50 * t + 9 * (1 - np.exp(-t * 32)))) * np.exp(-t * 14)
    t2 = np.arange(int(0.05 * SR)) / SR
    hat = np.diff(r.standard_normal(len(t2) + 1)) * np.exp(-t2 * 90)
    t3 = np.arange(int(beat / 4 * 0.9 * SR)) / SR
    for b in range(bars * 4):
        at = first + b * beat
        put(at, kick, 0.8), put(at + beat / 2, hat, 0.25)
        if b % 4 in (1, 3): put(at, hat, 0.3)
        if b >= 16:
            for k in (1, 2, 3):
                f = 55 * 2 ** (note / 12) * (1 if b % 4 < 3 else 1.189207)
                put(at + k * beat / 4, np.sign(np.sin(2 * np.pi * f * t3)) * np.exp(-t3 * 12), 0.22)
    x /= max(1, np.abs(x).max() * 1.05)
    return x


def ecrire(p, x, title, artist, genre):
    tags = b"INFO"
    for k, v in ((b"INAM", title), (b"IART", artist), (b"IGNR", genre)):
        v = v.encode() + b"\0"
        tags += k + struct.pack("<I", len(v)) + v + b"\0" * (len(v) & 1)
    with wave.open(p, "wb") as w:
        w.setnchannels(2), w.setsampwidth(2), w.setframerate(SR)
        w.writeframes((np.repeat(x[:, None], 2, 1) * 32767).astype("<i2").tobytes())
    with open(p, "r+b") as f:  # what it says of itself, after the sound
        f.seek(0, 2), f.write(b"LIST" + struct.pack("<I", len(tags)) + tags)
        size = f.tell() - 8
        f.seek(4), f.write(struct.pack("<I", size))


d = sys.argv[1]
ecrire(d + "/nord.wav", morceau(128.0, 0, 40, 0.35, 1), "Nord", "Robot", "Dub")
ecrire(d + "/sud.wav", morceau(140.0, 7, 40, 1.10, 2), "Sud", "Robot", "Psy")
with open(d + "/faux.wav", "wb") as f:  # a name of a sound, and none in it (34_stems.txt)
    f.write(b"not a sound " * 400)
