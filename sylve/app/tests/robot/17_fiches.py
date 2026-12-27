"""Every example of the help cards, launched as a click does, one after the other in the same session, listened to
for four bars (over -30 dB: a title promises a sound), then all put back: the machine saves what it saved before.

python app/tests/robot/17_fiches.py [first] [last] > script   (cards by alphabetical order, from 0)
The script is for the robot (Sylve --robot script). A new card is taken by itself.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[3]
SLUGS = {}
for f in (ROOT / "src").rglob("*.cpp"):
    for s in re.findall(r'createModel<[^>]*>\("(\w+)"\)', f.read_text(encoding="utf-8", errors="replace")):
        SLUGS[s.lower()] = s
NEW = {"PushCore", "Foret", "Racine", "Canopee", "Chant", "Session"}  # what a new session holds
# What stays changed and is not the sound: the style GEN used last (the machine's own Undo leaves it too), a level matched by ear.
BUT = {"Atelier": "/data/trim /data/plus/style /data/soundScenes_-_>_{}", "Chant": "/data/chant_mot_1_(6) /data/genForm", "Brume": "/data/state_mot_11122_(1)", "Friche": "/data/state_mot_11122_(1)", "Epine": "/data/state_epine_1_-1_0_1", "Foret": "/data/foret_mot_97_(3)"}
FEED = {"Chant", "Orage", "Ecorce", "Luciole", "Sentier", "Graine"}  # they need another machine to be heard

cards = sorted((ROOT / "guide/cards_en").glob("*.md"))
first = int(sys.argv[1]) if len(sys.argv) > 1 else 0
last = int(sys.argv[2]) if len(sys.argv) > 2 else len(cards)
out = ["accueil 0", "bulle 0"]
for card in cards[first:last]:
    slug = SLUGS.get(card.stem)
    if not slug:
        sys.exit(f"no machine for {card.name}")
    text = card.read_text(encoding="utf-8")
    titles = [t for t, body in re.findall(r"^### (.+?)\n(.*?)(?=^#|\Z)", text, re.M | re.S) if re.search(r"^!", body, re.M)]
    out += ["", f"dire {card.stem}", "neuve", "accueil 0", "bulle 0"]
    if slug in FEED and slug != "Chant":
        out += ["gen Racine TECHNO 3", "gen Foret TECHNO 3"]
    if slug == "Seve":
        out += ["vue seve"]
    else:
        out += [f"ajouter {slug}"] * (slug not in NEW) + [f"choisir {slug}"]
    out += ["aide 1", "attendre 400", "aide mots", "photo avant"]
    for n, t in enumerate(titles, 1):
        out += [f"dire   {n}. {t}", f"photo ex{n}", f"aide essai {n}", "attendre 800", "aide dit"]
        if slug == "Graine":  # it records four bars of the others from the next bar, then plays them
            out += ["mesures 6", "aide dit"]
        out += ["mesures 2", "son", "mesures 4", "son"]
        if slug not in (FEED | {"PushCore", "Seve"}) - {"Graine"}:
            out.append(f"attendu son {slug} -30 3")
        if slug not in {"PushCore", "Seve"}:
            out.append(f"attendu autre {slug} ex{n}")
        out += ["message"]
    if titles:
        out += ["aide essai 0", "attendre 600", "mesures 2", "aide dit"]
        if slug not in {"PushCore", "Seve", "Sentier", "Graine"}:
            out.append(f"attendu pareil {slug} avant sauf /pushFeel_-_>_{{}} {BUT.get(slug, '')}".rstrip())  # an empty feel is no setting
print("\n".join(out))
