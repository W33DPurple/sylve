"""police_push.py : dessine la police de l'écran du Push 2 et 3 dans src/push/ScreenFont.inc.

Une image par caractère (ASCII 32 à 126), 16 niveaux de gris écrits de a à p.
La police est celle de Sylve (Barlow Semi Condensed, licence SIL OFL, res/fonts).
À relancer seulement si une taille change :  python -X utf8 app/outils/police_push.py
"""

from PIL import Image, ImageDraw, ImageFont

FACES = [("Small", "SemiBold", 16), ("Label", "Medium", 20), ("Strong", "SemiBold", 20), ("Head", "SemiBold", 22), ("Value", "SemiBold", 28)]

out = ["// Written by app/outils/police_push.py: Barlow Semi Condensed (SIL Open Font License), ASCII 32 to 126.", ""]
for name, weight, size in FACES:
    font = ImageFont.truetype(f"res/fonts/BarlowSemiCondensed-{weight}.ttf", size)
    base = font.getmetrics()[0]
    glyphs, pixels = [], ""
    for code in range(32, 127):
        c = chr(code)
        box = font.getbbox(c)
        w, h = box[2] - box[0], box[3] - box[1]
        if c == " " or w <= 0 or h <= 0:
            glyphs.append((0, 0, 0, 0, round(font.getlength(c) * 16), len(pixels)))
            continue
        img = Image.new("L", (w + 2, h + 2), 0)
        ImageDraw.Draw(img).text((1 - box[0], 1 - box[1]), c, font=font, fill=255)
        cut = img.getbbox()
        img = img.crop(cut)
        x, y = box[0] - 1 + cut[0], box[1] - 1 + cut[1] - base
        glyphs.append((img.width, img.height, x, y, round(font.getlength(c) * 16), len(pixels)))
        pixels += "".join(chr(97 + (v + 8) // 17) for v in img.tobytes())
    out.append(f"static const Glyph k{name}Glyphs[95] = {{")
    for k in range(0, 95, 6):
        out.append("\t" + " ".join("{%d, %d, %d, %d, %d, %d}," % g for g in glyphs[k : k + 6]))
    out.append("};")
    out.append(f"static const char k{name}Pixels[] =")
    for k in range(0, len(pixels), 160):
        out.append(f'\t"{pixels[k : k + 160]}"' + (";" if k + 160 >= len(pixels) else ""))
    out.append(f"static const Face k{name} = {{k{name}Glyphs, k{name}Pixels, {size}}};")
    out.append("")
open("src/push/ScreenFont.inc", "w", encoding="ascii", newline="\n").write("\n".join(out))
print("src/push/ScreenFont.inc :", sum(len(x) for x in out), "octets")
