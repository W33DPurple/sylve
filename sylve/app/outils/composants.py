"""Les petites pièces de Sylve, dessinées ici : app/res/composants/*.svg (python app/outils/composants.py).
Elles portent les noms et les tailles que le code de Rack attend (prise, fiche, rail, petit bouton) ; aucun
dessin de VCV n'est repris. Le motif : les cernes d'un tronc."""
import os

ICI = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "res", "composants")


def svg(name, w, h, body):
    os.makedirs(ICI, exist_ok=True)
    with open(os.path.join(ICI, name + ".svg"), "w", encoding="utf-8", newline="\n") as f:
        f.write('<svg xmlns="http://www.w3.org/2000/svg" width="%gpx" height="%gpx" viewBox="0 0 %g %g">\n%s\n</svg>\n' % (w, h, w, h, "\n".join(body)))


def disc(c, r, fill):
    return '<circle cx="%g" cy="%g" r="%g" fill="%s"/>' % (c, c, r, fill)


def ring(c, r, stroke, w):
    return '<circle cx="%g" cy="%g" r="%g" fill="none" stroke="%s" stroke-width="%g"/>' % (c, c, r, stroke, w)


# Prise : un anneau d'acier chaud, deux cernes, le trou.
c = 11.85
svg("PJ301M", 23.7, 23.7, [disc(c, 11.5, "#2a241d"), disc(c, 10.6, "#b9ad98"), ring(c, 9.2, "#8d816d", 0.8), ring(c, 7.7, "#d8cdb8", 0.7), disc(c, 6.2, "#4a4034"), disc(c, 5, "#0d0b09")])
# Fiche (le code la teinte de la couleur du câble) : un tronc coupé, clair ; et son centre.
c = 16.5
svg("Plug", 33, 33, [disc(c, 11.6, "#5c5c5c"), disc(c, 10.8, "#f2f2f2"), ring(c, 9.3, "#c4c4c4", 0.9), ring(c, 8, "#d8d8d8", 0.7)])
c = 7.9
svg("PlugPort", 15.8003, 15.8003, [disc(c, 6.6, "#17130f"), ring(c, 5.4, "#6f6454", 0.8), disc(c, 3.6, "#0d0b09")])
# Petit bouton : le corps, qui ne tourne pas, et le trait.
c = 8.93
svg("Trimpot_bg", 17.85552, 17.85938, [disc(c, 8.6, "#15110d"), disc(c, 7.8, "#4b4034"), ring(c, 6.3, "#64563f", 0.6)])
svg("Trimpot", 17.85552, 17.85938, [disc(c, 5.4, "#2b241c"), '<rect x="8.28" y="1.7" width="1.3" height="6.2" fill="#e6c98f"/>'])
# Rail du fond, une rangée : 304 x 380, bord à bord.
for name, wall, bar, edge in (("Rail", "#171411", "#2a251f", "#3a332a"), ("Rail-light", "#cfc8bb", "#b7ae9e", "#9c9282"), ("Rail-hcdark", "#000000", "#151310", "#4a4236")):
    body = ['<rect x="0" y="0" width="304" height="380" fill="%s"/>' % wall]
    for y in (0, 365):
        body += ['<rect x="0" y="%g" width="304" height="15" fill="%s"/>' % (y, bar), '<rect x="0" y="%g" width="304" height="1" fill="%s"/>' % (y + (14 if y == 0 else 0), edge)]
    svg(name, 304, 380, body)
print(", ".join(sorted(os.listdir(ICI))))
