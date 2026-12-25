"""L'icône de Sylve : les cernes d'un tronc, résine sur bois sombre."""
from PIL import Image, ImageDraw
import sys
S = 1024
im = Image.new("RGBA", (S, S), (0, 0, 0, 0))
d = ImageDraw.Draw(im)
d.rounded_rectangle((32, 32, S - 32, S - 32), 210, fill=(26, 20, 15, 255))
for k, (r, dx) in enumerate([(390, 0), (300, 10), (212, 18), (128, 26), (54, 32)]):
    c = (232, 154, 60) if k % 2 == 0 else (143, 203, 107)
    x, y = S / 2 + dx, S / 2 - dx * 0.6
    d.ellipse((x - r, y - r, x + r, y + r), outline=c + (255,), width=38 if k < 4 else 54)
im.resize((256, 256), Image.LANCZOS).save(sys.argv[1], sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
