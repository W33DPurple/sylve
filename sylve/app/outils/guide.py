"""Le guide des machines en une page HTML : guide.py <destination.html> [en|fr] (depuis la racine de la copie)."""
import base64
import html
import os
import re
import sys

ICI = os.path.dirname(os.path.abspath(__file__))
CHAPITRES = {"fr": os.path.join(ICI, "..", "..", "guide", "chapitres"), "en": os.path.join(ICI, "..", "..", "guide", "chapters_en")}
IMAGES = os.path.join(ICI, "..", "..", "guide", "images")
FICHES = {"fr": os.path.join(ICI, "..", "..", "guide", "cards_fr"), "en": os.path.join(ICI, "..", "..", "guide", "cards_en")}
# Une fiche par machine : l'aide « ? » de l'appli les lit aussi. Ses lignes « !gen STYLE GRAINE » y sont des boutons ; ici, le geste à la souris.
ALIAS = {"core": "pushcore"}
_SEQ, _MENU = ("**SEQ** > **STYLE** > **%s**",) * 2, ("right click on the panel > **GEN in a style** > **%s**", "clic droit sur le panneau > **GEN in a style** > **%s**")
_IN, _GEN = ("**SEQ** > **GEN IN** > **%s**",) * 2, ("**GEN** > **%s**",) * 2
_REGLE = ("**SEQ**, **Style** on **%s**, then **GEN**", "**SEQ**, **Style** sur **%s**, puis **GEN**")
GESTES = {"foret": _SEQ, "racine": _SEQ, "spore": _SEQ, "canopee": _IN, "pollen": _IN, "source": _IN, "brume": _GEN, "friche": _GEN, "ecorce": _REGLE,
          "chant": ("**+STYLE** > **MUT/GEN** > **GEN %s**",) * 2, "orage": ("**MODEL** > **GEN in a style** > **%s**",) * 2,
          "liane": _MENU, "epine": _MENU, "luciole": _MENU, "seve": _MENU, "sentier": _MENU,
          "atelier": ("**+ATELIER**, **Style** on **%s**, then **GEN**", "**+ATELIER**, **Style** sur **%s**, puis **GEN**")}
# Le nom du style sur la machine, quand il n'est pas celui du rack (RackGen.hpp, genreAliases).
NOMS = {("atelier", "PSYCHILL"): "CHILL", ("luciole", "FOREST"): "FORET", ("seve", "AMBIENT"): "AMB TIDE", ("friche", "TECHNO"): "TEKNO"}
SANS = {"00_nouveautes.md", "99_essayer.md"}  # le journal des lots et la liste d'essais : pas pour un lecteur neuf
AVANT = {}
AVANT["fr"] = """# Avant de lire

Pour jouer à la souris, commencer par les deux chapitres suivants : **Jouer à la souris**, puis **Premières leçons**.
Les autres chapitres décrivent les gestes au **Push 1**. Sans Push, chaque machine a son panneau, et celui de **PUSH CORE** en
montre un qui se clique. « Le rack » veut dire l'ensemble des machines ouvertes ;
les prises des panneaux servent si tu veux câbler, mais rien n'est à câbler : le son sort tout seul. L'appli elle-même est en anglais.
"""
AVANT["en"] = """# Before you read

To play with the mouse, begin with the next two chapters: **Play with the mouse**, then **First lessons**.
The other chapters describe the gestures on the **Push 1**. Without a Push, every machine has its own panel, and the panel of
**PUSH CORE** shows one you can click. "The rack" means all the machines that are open; the jacks on the panels are there
if you want to patch cables, but nothing has to be wired: the sound comes out by itself.
"""


def inline(text):
    text = html.escape(text, quote=False)
    text = re.sub(r"`([^`]+)`", r"<code>\1</code>", text)
    text = re.sub(r"\*\*([^*]+)\*\*", r"<strong>\1</strong>", text)
    text = re.sub(r"(?<![*\w])\*([^*]+)\*(?![*\w])", r"<em>\1</em>", text)
    # The Markdown formatter turns *x* into _x_: both are emphasis.
    text = re.sub(r"(?<![\w*])_([^_<>]+)_(?![\w*])", r"<em>\1</em>", text)
    return text


def image(nom, texte):
    """Une image de guide/images, mise dans la page (le guide reste un seul fichier)."""
    genre = "jpeg" if nom.endswith(".jpg") else os.path.splitext(nom)[1][1:]
    with open(os.path.join(IMAGES, nom), "rb") as f:
        code = base64.b64encode(f.read()).decode("ascii")
    return '<figure><img src="data:image/%s;base64,%s" alt="%s" style="max-width:100%%;height:auto;border-radius:8px"></figure>' % (genre, code, html.escape(texte))


def cells(line):
    return [c.strip() for c in line.strip().strip("|").split("|")]


def convert(md, slug):
    lines = md.replace("Page ◄ ►", "Flèches ◄ ►").split("\n")
    out = []
    i = 0
    section = ""
    step = 0
    while i < len(lines):
        line = lines[i].rstrip()
        if not line.strip():
            i += 1
            continue
        m = re.match(r"^(#{1,3}) (.*)$", line)
        if m:
            level = len(m.group(1))
            title = m.group(2)
            if level == 2:
                section = title
            cls = ""
            if level == 2 and title.startswith(("Parcours", "Test run")):
                cls = ' class="parcours-titre"'
            if level == 2 and title.startswith(("Pièges", "Pitfalls")):
                cls = ' class="pieges-titre"'
            out.append("<h%d%s>%s</h%d>" % (level, cls, inline(title), level))
            i += 1
            continue
        m = re.match(r"^!\[([^\]]*)\]\(([\w.-]+)\)$", line)
        if m:
            out.append(image(m.group(2), m.group(1)))
            i += 1
            continue
        if line.startswith("|"):
            rows = []
            while i < len(lines) and lines[i].startswith("|"):
                rows.append(lines[i])
                i += 1
            head = cells(rows[0])
            body = [cells(r) for r in rows[2:]]
            t = ['<div class="tableau"><table><thead><tr>']
            t += ["<th>%s</th>" % inline(c) for c in head]
            t.append("</tr></thead><tbody>")
            for r in body:
                t.append(
                    "<tr>" + "".join("<td>%s</td>" % inline(c) for c in r) + "</tr>"
                )
            t.append("</tbody></table></div>")
            out.append("".join(t))
            continue
        if re.match(r"^\d+\. ", line):
            items = []
            while i < len(lines) and re.match(r"^\d+\. ", lines[i]):
                items.append(re.sub(r"^\d+\. ", "", lines[i].rstrip()))
                i += 1
            if section.startswith(("Parcours", "Test run")):
                out.append('<ol class="essais">')
                for it in items:
                    step += 1
                    cid = "e-%s-%d" % (slug, step)
                    parts = re.split(r"[*_](?:Attendu :|Expected:)[*_]", it)
                    geste = inline(parts[0].strip())
                    attendu = ""
                    if len(parts) > 1:
                        attendu = (
                            '<span class="attendu"><b>%s</b> %s</span>'
                            % ("Expected" if "Expected:" in it else "Attendu", inline(parts[1].strip()))
                        )
                    out.append(
                        '<li><label for="%s"><input type="checkbox" id="%s">'
                        '<span class="num">%d</span><span class="corps">'
                        '<span class="geste">%s</span>%s</span></label></li>'
                        % (cid, cid, step, geste, attendu)
                    )
                out.append("</ol>")
            else:
                out.append(
                    "<ol>" + "".join("<li>%s</li>" % inline(x) for x in items) + "</ol>"
                )
            continue
        if line.startswith("- "):
            items = []
            while i < len(lines) and lines[i].startswith("- "):
                items.append(lines[i][2:].rstrip())
                i += 1
            cls = ' class="pieges"' if section.startswith(("Pièges", "Pitfalls")) else ""
            out.append(
                "<ul%s>" % cls
                + "".join("<li>%s</li>" % inline(x) for x in items)
                + "</ul>"
            )
            continue
        para = [line]
        i += 1
        while (
            i < len(lines)
            and lines[i].strip()
            and not re.match(r"^(#{1,3} |\||- |\d+\. )", lines[i])
        ):
            para.append(lines[i].rstrip())
            i += 1
        out.append("<p>%s</p>" % inline(" ".join(para)))
    return "\n".join(out)


# Les dates du journal (« (21/12) », « Depuis le 25/12 ») ne disent rien à qui découvre Sylve.
def sans_dates(md):
    j = r"\d\d/\d\d(?:/\d{4})?"
    md = re.sub(r" \(%s\)" % j, "", md)
    md = re.sub(r"\(%s[,;:] ?|(?<=[^\s(])[,;] %s(?=\))" % (j, j), lambda m: "(" if m.group(0)[0] == "(" else "", md)
    md = re.sub(r"(?<=[ (])(?:ajoutés|corrigé|du|depuis) le %s| du %s" % (j, j), "", md)
    md = re.sub(r"\((%s) ?[,;:] ?" % j, "(", md)
    md = re.sub(r"(Ajoutés|réparée|rangée avant|d'avant) le %s" % j, lambda m: {"rangée avant": "ancienne", "d'avant": "ancien"}.get(m.group(1), m.group(1)), md)
    md = re.sub(r"Nouveau \(lot[^)\n]*\)", "Aussi", md)
    md = re.sub(r" \((?:lots?) [^)\n]*\)", "", md)
    return re.sub(r"(?:Depuis|Avant) le %s" % j, lambda m: "Aussi" if m.group(0)[0] == "D" else "Avant", md)


def geste(ligne, slug, fr):
    mot, _, reste = ligne[1:].partition(" ")
    if mot == "gen":
        style = reste.split()[0]
        return GESTES[slug][fr] % NOMS.get((slug, style), style)
    if mot == "climate":
        return "**CLIMATE** > **%s**" % reste
    if mot == "set":
        nom, valeur = re.match(r'"([^"]+)" (\S+)$', reste).groups()
        return ("**%s** à %s" if fr else "**%s** at %s") % (nom, valeur)
    if mot == "play":
        return "Espace" if fr else "Space"
    if mot == "resamp":  # GRAINE : quatre mesures des autres machines, puis jouées
        return "**RESAMP**, attendre l'onde, puis **PLAY**" if fr else "**RESAMP**, wait for the wave, then **PLAY**"
    raise ValueError("commande inconnue dans la fiche %s : %s" % (slug, ligne))


def avec_fiche(md, slug, lang):
    """La fiche de la machine en tête de son chapitre ; le chapitre d'avant suit, sous « En détail »."""
    nom = re.sub(r"^\d+[a-z]?_", "", slug)
    chemin = os.path.join(FICHES[lang], ALIAS.get(nom, nom) + ".md")
    if not os.path.exists(chemin):
        return md
    fr = lang == "fr"
    lignes, gestes = [], []
    for x in open(chemin, encoding="utf-8").read().split("\n")[1:]:
        if x.startswith("!"):
            gestes.append(geste(x, ALIAS.get(nom, nom), fr))
            continue
        if gestes:
            lignes += [("*Faire :* " if fr else "*Do:* ") + (", puis " if fr else ", then ").join(gestes) + ".", ""]
            gestes = []
        m = re.match(r"(Faire|Écouter|Regarder|Ensuite) : (.*)|(Do|Listen|Look|Then): (.*)", x)
        lignes += [("*%s :* %s" % m.group(1, 2) if m.group(1) else "*%s:* %s" % m.group(3, 4)), ""] if m else [x]
    tete, _, corps = md.partition("\n")
    return "%s\n%s\n\n## %s\n%s" % (tete, "\n".join(lignes), "En détail" if fr else "In detail", corps)


def titre(md):
    return re.match(r"# (.*)", md).group(1).split(" (")[0].split(" : ")[0].split(", ")[0].split(" — ")[0]


def main(dest, lang="en"):
    chapitres = CHAPITRES[lang]
    noms = sorted(n for n in os.listdir(chapitres) if n.endswith(".md") and n not in SANS)
    pages = [("avant", AVANT[lang])]
    pages += [(n[:-3], open(os.path.join(chapitres, n), encoding="utf-8").read()) for n in noms]
    nav, sections = [], []
    for slug, md in pages:
        md = avec_fiche(sans_dates(md) if lang == "fr" else md, slug, lang)
        nav.append('<a href="#%s" data-vue="%s">%s</a>' % (slug, slug, html.escape(titre(md))))
        sections.append('<section class="chapitre" id="vue-%s" data-vue="%s">\n%s\n</section>' % (slug, slug, convert(md, slug)))
    page = open(os.path.join(ICI, "guide_gabarit.html"), encoding="utf-8").read()
    page = page.replace("<!--NAV-->", "\n".join(nav)).replace("<!--CHAPITRES-->", "\n".join(sections))
    if lang == "en":
        for a, b in (('lang="fr"', 'lang="en"'), (" essayés", " tried"), ("Guide de Sylve", "Guide to Sylve")):
            page = page.replace(a, b)
        page = re.sub(r"Les cases cochées sont gardées dans ce navigateur\s+seulement\.", "The boxes you tick are kept in this browser only.", page)
    with open(dest, "w", encoding="utf-8", newline="\n") as f:
        f.write(page)
    return [titre(md) for _, md in pages]


if __name__ == "__main__":
    print(main(*sys.argv[1:3]))
