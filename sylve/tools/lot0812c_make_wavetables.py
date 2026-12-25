"""(lot 0812C genre) The factory wavetables of NEURO / SOURCE:TABLE (RACINE,
SPORE): twelve tables made here, written into res/wavetables of the plugin,
offered by the Push even when Documents/PushRack/Wavetables is empty
(machines/neurotable/UserTable.hpp: the shelf walks his files, then these).

Each table: 32 cycles of 2048 samples, 16-bit mono WAV with Serum's 'clm '
chunk ("<!>2048"), every cycle without its mean and cut to 256 harmonics
(what NEURO keeps), one gain for the table (its highest peak at -0.5 dBFS), every cycle at the
table's mean RMS (a sweep of Position changes the colour, not the level).
Position 0 % = the first cycle, 100 % = the last: a sweep of Position is the
morph written below. Nothing is random: the same files every run.

    python tools/lot0812c_make_wavetables.py            (writes res/wavetables)
"""

import os
import struct
import sys

import numpy as np

N = 2048  # samples a cycle
FRAMES = 32  # cycles a table
HARM = 256  # harmonics kept
OUT = os.path.join(
    os.path.dirname(os.path.abspath(__file__)), "..", "res", "wavetables"
)

t = np.arange(N) / N  # one cycle, 0..1
k = np.arange(1, HARM + 1)


def additive(amps, phases=None):
    """A cycle from the amplitudes of harmonics 1..len(amps)."""
    amps = np.asarray(amps, dtype=float)[:HARM]
    if phases is None:
        phases = np.zeros_like(amps)
    spec = np.zeros(N // 2 + 1, dtype=complex)
    spec[1 : len(amps) + 1] = amps * np.exp(
        1j * (np.asarray(phases)[: len(amps)] - np.pi / 2)
    )
    return np.fft.irfft(spec, N) * N / 2


def bandlimit(x):
    """A cycle drawn in time, its mean and its harmonics above 256 taken out."""
    spec = np.fft.rfft(x)
    spec[0] = 0
    spec[HARM + 1 :] = 0
    return np.fft.irfft(spec, N)


def formants(f0, peaks, tilt=1.0):
    """Harmonic amplitudes of a pulse at f0 through resonances (freq, width, gain)."""
    f = k * f0
    a = np.zeros(HARM)
    for fc, bw, g in peaks:
        a += g / (1.0 + ((f - fc) / bw) ** 2)
    return a / k ** (0.5 * tilt)


def lerp(a, b, x):
    return a + (b - a) * x


# The vowels (F1, F2, F3 in Hz), a male voice: the path of the morph.
VOWELS = {
    "a": (730, 1090, 2440),
    "e": (530, 1840, 2480),
    "i": (270, 2290, 3010),
    "o": (570, 840, 2410),
    "u": (300, 870, 2240),
}


def vowel_path(order, x):
    """The formants at x (0..1) along the vowels of `order`."""
    seg = x * (len(order) - 1)
    i = min(int(seg), len(order) - 2)
    f = seg - i
    a, b = VOWELS[order[i]], VOWELS[order[i + 1]]
    return tuple(lerp(a[j], b[j], f) for j in range(3))


def t_vowels(x):  # voice: A E I O U
    f1, f2, f3 = vowel_path("aeiou", x)
    return additive(formants(110.0, [(f1, 90, 1.0), (f2, 110, 0.6), (f3, 160, 0.3)]))


def t_choir(x):  # a choir: soft vowels O A E, wider, breath of the even harmonics
    f1, f2, f3 = vowel_path("oae", x)
    a = formants(220.0, [(f1, 160, 1.0), (f2, 200, 0.5), (f3, 300, 0.25)], tilt=1.6)
    a[1::2] *= 0.7
    return additive(a)


def t_yoy(x):  # the talking bass: oo -> yah -> oo, a saw at 55 Hz
    s = np.sin(np.pi * x)
    f1, f2 = lerp(300, 800, s), lerp(700, 1600, s)
    a = formants(55.0, [(f1, 70, 1.0), (f2, 120, 0.8), (2600, 200, 0.15)], tilt=0.6)
    a += 0.4 / k  # the saw under it: the fundamental stays
    return additive(a)


def t_throat(x):  # overtone singing: a narrow whistle walking harmonics 6 to 16
    h = lerp(6, 16, x)
    a = 0.6 / k**1.2 + 1.2 * np.exp(-(((k - h) / 0.7) ** 2))
    a += formants(110.0, [(400, 100, 0.4)])
    return additive(a)


def t_bells(x):  # metal of bells: few high partials, brighter along the table
    set_ = [1, 2, 3, 5, 7, 9, 12, 15, 19, 24, 31, 40]
    a = np.zeros(HARM)
    for n, h in enumerate(set_):
        a[h - 1] = np.exp(-n * lerp(0.6, 0.12, x)) * (1.0 if n % 2 == 0 else 0.7)
    ph = np.array(
        [(h * 2.3) % (2 * np.pi) for h in k]
    )  # spread phases: a struck, not a buzz
    return additive(a, ph)


def t_metal(x):  # FM 1:sqrt(2)-ish (ratio 7:5 cycles), index 0 -> 7
    i = 7.0 * x
    return bandlimit(np.sin(2 * np.pi * 5 * t + i * np.sin(2 * np.pi * 7 * t)))


def t_ring(x):  # ring modulation: a carrier times a modulator from 2 to 19
    m = lerp(2, 19, x)
    lo, hi = int(np.floor(m)), int(np.floor(m)) + 1
    f = m - lo
    car = np.sin(2 * np.pi * t)
    mod = (1 - f) * np.sin(2 * np.pi * lo * t) + f * np.sin(2 * np.pi * hi * t)
    return bandlimit(0.4 * car + car * mod)


def t_sync(x):  # hard sync: a saw slave at 1 to 8 times the master
    r = lerp(1.0, 8.0, x)
    ph = (t * r) % 1.0
    return bandlimit(1.0 - 2.0 * ph)


def t_acid(x):  # the 303 sweep: a saw through a resonant peak from harmonic 2 to 48
    h = lerp(2, 48, x**1.5)
    q = 0.12
    a = 1.0 / k * (1.0 / np.sqrt((1 - (k / h) ** 2) ** 2 + (q * k / h) ** 2))
    a[k > 2.5 * h] *= np.exp(-(k[k > 2.5 * h] - 2.5 * h) / (0.5 * h))
    return additive(a)


def t_zap(x):  # the psy zap: FM 1:1, the index from 12 down to 0 along the table
    i = 12.0 * (1 - x) ** 1.3
    return bandlimit(np.sin(2 * np.pi * t + i * np.sin(2 * np.pi * t)))


def t_fold(x):  # a sine folded by a gain of 1 to 9
    g = lerp(1.0, 9.0, x)
    return bandlimit(np.sin(np.pi / 2 * g * np.sin(2 * np.pi * t)))


def t_growl(x):  # neuro growl: a saw, a formant sweeping, driven
    f1, f2, _ = vowel_path("uoaeo", x)
    a = formants(55.0, [(f1, 80, 1.0), (f2 * 1.2, 120, 0.9)], tilt=0.4) + 0.3 / k
    c = additive(a)
    c /= np.max(np.abs(c)) + 1e-9
    return bandlimit(np.tanh(lerp(1.5, 5.0, x) * c))


TABLES = [
    ("01 Vowels", t_vowels),
    ("02 Choir", t_choir),
    ("03 Yoy Talk", t_yoy),
    ("04 Throat", t_throat),
    ("05 Bells", t_bells),
    ("06 Metal FM", t_metal),
    ("07 Ring Mod", t_ring),
    ("08 Hard Sync", t_sync),
    ("09 Acid Sweep", t_acid),
    ("10 Psy Zap", t_zap),
    ("11 Fold", t_fold),
    ("12 Growl", t_growl),
]


def write_wav(path, x):
    pcm = np.clip(np.round(x * 32767.0), -32768, 32767).astype("<i2").tobytes()
    clm = b"<!>2048 01000000 wavetable PushRack"
    if len(clm) % 2:
        clm += b"\0"
    fmt = struct.pack("<HHIIHH", 1, 1, 44100, 44100 * 2, 2, 16)
    body = (
        b"WAVE"
        + b"fmt "
        + struct.pack("<I", len(fmt))
        + fmt
        + b"clm "
        + struct.pack("<I", len(clm))
        + clm
        + b"data"
        + struct.pack("<I", len(pcm))
        + pcm
    )
    with open(path, "wb") as f:
        f.write(b"RIFF" + struct.pack("<I", len(body)) + body)


def main():
    os.makedirs(OUT, exist_ok=True)
    total = 0
    for name, fn in TABLES:
        cycles = []
        for i in range(FRAMES):
            c = bandlimit(np.asarray(fn(i / (FRAMES - 1)), dtype=float))
            cycles.append(c)
        # every cycle at the table's mean RMS: Position moves the colour, not the level
        rms = [np.sqrt(np.mean(c**2)) + 1e-12 for c in cycles]
        mean = float(np.mean(rms))
        cycles = [c * (mean / r) for c, r in zip(cycles, rms)]
        x = np.concatenate(cycles)
        x *= 10 ** (-0.5 / 20) / (np.max(np.abs(x)) + 1e-12)  # one gain for the table
        path = os.path.join(OUT, name + ".wav")
        write_wav(path, x)
        total += os.path.getsize(path)
        print("%-16s %d x %d  %d bytes" % (name, FRAMES, N, os.path.getsize(path)))
    print("total %d bytes" % total)
    return 0


if __name__ == "__main__":
    sys.exit(main())
