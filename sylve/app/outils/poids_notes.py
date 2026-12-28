"""Writes src/machines/confluence/NotesWeights.cpp from Basic Pitch's own file (Spotify, Apache 2.0):
    python -I app/outils/poids_notes.py .../basic_pitch/saved_models/icassp_2022/nmp.onnx src/machines/confluence/NotesWeights.cpp
Its outputs were held against onnxruntime's on six windows: notes within 7e-5, starts within 2e-4.
Only what was learnt is kept: the constant-Q filters are computed by NotesNet.cpp."""

import struct
import sys


def number(b, i):
    v = s = 0
    while True:
        c = b[i]
        i += 1
        v |= (c & 127) << s
        s += 7
        if c < 128:
            return v, i


def fields(b):
    i, out = 0, []
    while i < len(b):
        t, i = number(b, i)
        kind = t & 7
        if kind == 0:
            v, i = number(b, i)
        elif kind == 2:
            n, i = number(b, i)
            v, i = b[i : i + n], i + n
        else:
            n = 4 if kind == 5 else 8
            v, i = b[i : i + n], i + n
        out.append((t >> 3, v))
    return out


def one(m, k):
    return next(v for f, v in m if f == k)


def main():
    graph = one(fields(open(sys.argv[1], "rb").read()), 7)
    data, convs, scale = {}, [], []
    for f, v in fields(graph):
        m = fields(v) if f in (1, 5) else None
        if f == 5 and one(m, 2) == 1:  # float
            data[one(m, 8).decode()] = one(m, 9)
        if f == 1:
            op, ins = one(m, 4).decode(), [x.decode() for k, x in m if k == 1]
            if op == "Conv":
                convs.append(ins[1:3])
            if op in ("Mul", "Add") and "batch_normalization/" in ins[1]:
                scale.append(ins[1])
    sizes = {8 * 8 * 3 * 39: "contour1", 8 * 5 * 5: "contour2", 32 * 7 * 7: "note1", 32 * 7 * 3: "note2", 32 * 8 * 5 * 5: "onset1", 33 * 3 * 3: "onset2"}
    named = {}
    for w, b in convs:
        k = sizes.get(len(data[w]) // 4)
        if k:
            named[k], named[k + "Bias"] = data[w], data[b]
    named["scale"] = b"".join(data[s] for s in scale)
    order = [k + s for k in sizes.values() for s in ("", "Bias")] + ["scale"]
    assert len(scale) == 2 and all(k in named for k in order), sorted(named)
    out = [
        "// What Basic Pitch learnt (Spotify, 2022, Apache License 2.0: LICENSE-3rdparty.md), %d numbers, as they are" % sum(len(named[k]) // 4 for k in order),
        "// in its file nmp.onnx: written by app/outils/poids_notes.py. Kernels: [out][in][time][pitch]; `scale`: gain, offset.",
        "#include <cstdint>",
        "namespace confluence { namespace notes {",
    ]
    for k in order:
        x = struct.unpack("<%dI" % (len(named[k]) // 4), named[k])
        out.append("extern const uint32_t k%s[%d];" % (k[0].upper() + k[1:], len(x)))
        out.append("const uint32_t k%s[%d] = {" % (k[0].upper() + k[1:], len(x)))
        out += ["\t" + ",".join("0x%x" % v for v in x[i : i + 16]) + "," for i in range(0, len(x), 16)]
        out.append("};")
    out += ["}}", ""]
    open(sys.argv[2], "w", encoding="utf8", newline="\n").write("\n".join(out))


main()
