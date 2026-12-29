"""Fait les fichiers à publier dans build_app/publication, depuis la racine de la copie :
  python app/outils/publier.py            (après une compilation réussie)
Sylve-<v>-windows.zip, Sylve-<v>-sources.zip, SHA256.txt. N'envoie rien nulle part.
S'arrête si une donnée personnelle, une photo d'appareil ou une copie de ROM s'y trouve."""
import getpass
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import zipfile

RACK = "../appli_dep/Rack"
DEP = "../appli_dep"
OUT = "build_app/publication"
STRIP = next((p for p in ("C:/msys64/mingw64/bin/strip.exe",) if os.path.exists(p)), shutil.which("strip"))
VERSION = re.search(r'SYLVE_VERSION "([^"]+)"', open("app/host/Version.hpp", encoding="utf-8").read()).group(1)
JAMAIS = re.compile(r"facade_\w+\.png$|Cr78Rom|/ref/(?!moteurs/cluster/SOURCES\.md$)|/rapports/|__pycache__|\.log$", re.I)


def prive():
    """Ce qui ne doit sortir nulle part : le nom du compte Windows, l'adresse et le nom donnés à git."""
    mots = {getpass.getuser()}
    for cle in ("user.name", "user.email"):
        v = subprocess.run(["git", "config", cle], capture_output=True, text=True).stdout.strip()
        mots |= {v, v.split("@")[0]}
    m = json.load(open("plugin.json", encoding="utf-8"))
    mots |= {m.get("author", ""), m.get("authorEmail", "")}
    return sorted(w.lower().encode() for w in mots if len(w) >= 4)


def stop(why):
    sys.exit("PUBLICATION ARRÊTÉE : " + why)


def copy(src, dst):
    os.makedirs(os.path.dirname(dst) or ".", exist_ok=True)
    shutil.copyfile(src, dst)


def tree(src, dst, keep=lambda p: True):
    for d, dirs, files in os.walk(src):
        dirs[:] = [x for x in dirs if x not in (".git", "__pycache__")]
        for f in files:
            p = os.path.join(d, f).replace("\\", "/")
            if f != ".git" and not JAMAIS.search(p) and keep(p):
                copy(p, os.path.join(dst, os.path.relpath(p, src)))


def linked():
    """Les machines de l'appli, lues dans StaticPlugin.cpp."""
    s = open("app/host/StaticPlugin.cpp", encoding="utf-8").read()
    s = s[s.index("#define MACHINES(X)"):s.index("#undef X")]
    return re.findall(r"X\((\w+)\)", s[s.index(")") + 1:])


def manifest(dst):
    """plugin.json sans l'auteur ni les répliques qui ne sont pas dans l'appli."""
    j = json.load(open("plugin.json", encoding="utf-8"))
    names = set(linked()) - {"m"}
    kept = [m for m in j["modules"] if m["slug"] in names]
    if {m["slug"] for m in kept} != names:
        stop("machines sans fiche dans plugin.json : %s" % (names - {m["slug"] for m in kept}))
    j["modules"], j["author"], j["authorEmail"] = kept, "Sylve", ""
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    with open(dst, "w", encoding="utf-8", newline="\n") as f:
        json.dump(j, f, ensure_ascii=False, indent=2)


def comment(path, first, last):
    """Une licence recopiée dans l'en-tête d'un fichier du code, sans ses barres."""
    t = re.sub(r"(?m)^//[ \t]?", "", open(path, encoding="utf-8").read())
    a = t.index(first)
    return t[a:t.index(last, a) + len(last)]


def licences(d):
    os.makedirs(d, exist_ok=True)
    copy(RACK + "/LICENSE-GPLv3.txt", d + "/GPL-3.0.txt")
    copy(RACK + "/LICENSE.md", d + "/VCV-Rack.md")
    copy(RACK + "/LICENSE-dist.md", d + "/VCV-Rack-libraries.md")
    copy("dep/link/GNU-GPL-v2.0.md", d + "/Ableton-Link-GPL-2.0.md")
    copy("dep/link/modules/asio-standalone/LICENSE_1_0.txt", d + "/asio-Boost.txt")
    copy("res/fonts/OFL-BarlowSemiCondensed.txt", d + "/Barlow-OFL.txt")
    copy("dep/audio/LICENSE-dr_libs.txt", d + "/dr_libs.txt")
    copy("dep/audio/LICENSE-stb.txt", d + "/stb_vorbis.txt")
    copy("dep/audio/LICENSE-spleeter.txt", d + "/Spleeter.txt")
    copy("dep/audio/LICENSE-basic-pitch.txt", d + "/Basic-Pitch.txt")
    copy("dep/audio/LICENSE-cmudict.txt", d + "/CMU-Pronouncing-Dictionary.txt")
    for f in os.listdir(RACK + "/res/fonts"):
        if f.endswith("LICENSE.txt"):
            copy(RACK + "/res/fonts/" + f, d + "/font-" + f)
    mit = comment("src/machines/moteurs/Plaits.hpp", "Permission is hereby granted", "SOFTWARE.")
    if "WITHOUT WARRANTY OF ANY KIND" not in mit:
        mit = comment("src/machines/insert/x2412b/Mist.hpp", "Permission is hereby granted", "DEALINGS IN THE\n  SOFTWARE.")
    bsd = open("ref/moteurs/cluster/SOURCES.md", encoding="utf-8").read()
    bsd = bsd[bsd.index("Redistribution and use"):]
    with open(d + "/README.txt", "w", encoding="utf-8", newline="\n") as f:
        f.write(NOTICE % (VERSION, mit.strip(), bsd.strip()))


NOTICE = """SYLVE %s: LICENCES
=====================

Sylve is free software: you can redistribute it and modify it under the terms of the GNU General Public License
version 3 (GPL-3.0.txt). It comes with no warranty. Its sources are published next to the program.

VCV RACK 2.6.6, (c) 2016-2023 VCV, GPL version 3 or later. Sylve is a modified version of it (December 2026): another audio
engine, another window, no browser and no online library. It is neither made nor endorsed by VCV.
  No VCV artwork is included (no Component Library, no Core modules, no logo): Sylve's is its own.
  Linked libraries and fonts: VCV-Rack-libraries.md and font-*.txt.

ABLETON LINK 4.1.1, (c) 2016 Ableton AG, GPL version 2 or later; asio (c) Christopher M. Kohlhoff, Boost licence.

ASIO: interface of Steinberg Media Technologies GmbH, used under the GPL version 3 option of its SDK
(https://github.com/audiosdk/asio). ASIO is a trademark and software of Steinberg Media Technologies GmbH.

BARLOW SEMI CONDENSED, (c) 2017 The Barlow Project Authors, SIL Open Font License 1.1.

DECODERS (MP3, FLAC, Ogg Vorbis): dr_mp3 and dr_flac by David Reid (dr_libs.txt), stb_vorbis by Sean Barrett (stb_vorbis.txt).

STEMS: the network of Spleeter, (c) 2019-present Deezer SA, computed by our own code; the code of Spleeter is under the MIT
licence (Spleeter.txt). Its weights are not in Sylve: they are taken from Deezer when the user asks for it. The article of the
authors says they are under the MIT licence too, their README says it of the code only.

NOTES TO MIDI: the network and the weights of Basic Pitch, (c) 2022 Spotify AB, Apache licence 2.0 (Basic-Pitch.txt, with its
NOTICE), computed by our own code; its constant-Q transform comes from nnAudio by K. W. Cheuk (MIT).

DJ CONTROLLERS: the list of their knobs and buttons (machines/res/dj/controllers.txt) is made from the mappings of Mixxx,
(c) the Mixxx development team and the authors of each mapping, GPL version 2 or later (https://github.com/mixxxdj/mixxx).

PUSH 2 AND PUSH 3 (a trial): written from the interface description Ableton publishes for the Push 2
(https://github.com/Ableton/push-interface). For the Push 3, which has none, the numbers of its buttons and lights were read in
DrivenByMoss by Jürgen Moßgraber (https://github.com/git-moss/DrivenByMoss); no code was copied. Push and Ableton are
trademarks of Ableton AG, which neither made nor endorsed this.

CODE REUSED AND ADAPTED, MIT LICENCE (text below):
  Plaits, Braids, Rings, Elements, Warps, Clouds: Copyright 2012-2016 Emilie Gillet
  Batumi: Copyright 2015 Matthias Puech, based on code by Emilie Gillet
  Spectral Multiband Resonator: Copyright (c) 2015 Dan Green

BASED ON ITS CODE, TWO-CLAUSE BSD LICENCE (text below):
  Ensemble Oscillator: Copyright (c) 2020 Matthias Puech and Dan Green

The authors named neither took part in Sylve nor endorsed it. Instrument names and brands belong to their owners; they only
say what a sound is inspired by.

---- MIT ----

%s

---- BSD, two clauses ----

%s
"""


def closure():
    """Les fichiers du projet vraiment lus par la compilation (les .d de gcc)."""
    out = set()
    for d, _, files in os.walk("build_app"):
        for f in files:
            if f.endswith(".d"):
                t = open(os.path.join(d, f), encoding="utf-8", errors="replace").read()
                out |= {os.path.normpath(p.replace("\\ ", " ")).replace("\\", "/") for p in re.findall(r"(?:\\ |\S)+", t) if p != "\\"}
    out = {p for p in out if p.startswith(("src/", "dep/")) and not p.endswith((":", ".o"))}
    gone = [p for p in out if not os.path.exists(p)]
    if gone or len(out) < 500:
        stop("sources introuvables : %s" % gone[:5])
    return out


def pages(d):
    """Les pages des machines, lues d'avance : l'appli ne prend que leurs arbres (tests/pages/arbre.cjs, app/ui/Js.cpp)."""
    os.makedirs(d + "/res/pages", exist_ok=True)
    subprocess.run(["node", "--expose-internals", "tests/pages/arbre.cjs", "res/pages", d + "/res/pages"], check=True)


def app_res(d):
    tree("res", d + "/machines/res", lambda p: not p.endswith(".js"))


def program(d):
    copy("build_app/Sylve.exe", d + "/Sylve.exe")
    subprocess.run([STRIP, d + "/Sylve.exe"], check=True)
    tree(RACK + "/res", d + "/res", lambda p: "/res/fonts/" in p)  # ses polices libres, aucun de ses dessins
    tree("app/res/composants", d + "/res/ComponentLibrary")
    copy("app/res/start.vcv", d + "/res/start.vcv")
    tree(RACK + "/translations", d + "/translations")
    app_res(d)
    pages(d + "/machines")
    for f in ("cards_en", "cards_fr"):  # l'aide de chaque machine (app/ui/Help.cpp)
        tree("guide/" + f, d + "/guide/" + f)
    manifest(d + "/machines/plugin.json")
    licences(d + "/licences")
    for f in ("README.txt", "LISEZMOI-FR.txt"):
        copy("app/" + f, d + "/" + f)
    copy("app/CHANGES.md", d + "/CHANGES.txt")
    for lang, f in (("en", "Guide.html"), ("fr", "Guide-FR.html")):
        subprocess.run([sys.executable, "app/outils/guide.py", d + "/" + f, lang], check=True, stdout=subprocess.DEVNULL)


def sources(d):
    s = d + "/sylve"
    for p in closure():
        if JAMAIS.search("/" + p):
            stop("la compilation lit %s" % p)
        copy(p, s + "/" + p)
    tree("app", s + "/app")
    tree("res", s + "/res")
    pages(s)  # faites ici : un Mac n'a pas besoin de node
    tree("dep/link", s + "/dep/link")
    tree("dep/audio", s + "/dep/audio")
    tree("guide/chapters_en", s + "/guide/chapters_en")
    tree("guide/chapitres", s + "/guide/chapitres", lambda p: not p.endswith(("00_nouveautes.md", "99_essayer.md")))
    tree("guide/images", s + "/guide/images")
    for f in ("cards_en", "cards_fr"):
        tree("guide/" + f, s + "/guide/" + f)
    for t in ("tools/render_bank.cpp", "tools/lot0812c_make_wavetables.py", "LICENSE", "ref/moteurs/cluster/SOURCES.md", "tests/pages/arbre.cjs"):
        copy(t, s + "/" + t)
    copy("app/README.md", s + "/README.md")
    manifest(s + "/plugin.json")
    licences(s + "/licences")
    tree(RACK, d + "/appli_dep/Rack", lambda p: not re.search(r"Rack/(plugins|presets|adapters)/|/simde/test/|Rack/res/(Core|ComponentLibrary)/|/icon\.(png|ico|icns)$", p))
    sh = open(DEP + "/deps.sh", encoding="utf-8").read()
    sh = sh.replace("export TMP=C:/Users/%s/AppData/Local/Temp TEMP=C:/Users/%s/AppData/Local/Temp\n" % ((getpass.getuser(),) * 2), "")
    sh = sh.replace("O=/c/Users/%s/appli_lib;" % getpass.getuser(), 'O="$(cygpath -u -F 40)/appli_lib"; W="$(cygpath -m "$O")";')
    sh = sh.replace("C:/Users/%s/appli_lib" % getpass.getuser(), "$W")
    with open(d + "/appli_dep/deps.sh", "w", encoding="utf-8", newline="\n") as f:
        f.write(sh)
    for f in ("glew-2.2.0.tgz", "jansson-2.12.tar.gz"):
        copy(DEP + "/" + f, d + "/appli_dep/" + f)


def check(d, words):
    bad = []
    for r, _, files in os.walk(d):
        for f in files:
            p = os.path.join(r, f).replace("\\", "/")
            if JAMAIS.search(p):
                bad.append("%s : ne doit pas sortir" % p)
            low = open(p, "rb").read().lower()
            bad += ["%s : contient « %s »" % (p, w.decode()) for w in words if w in low or w.decode().encode("utf-16-le") in low]
    if bad:
        stop("%d défauts\n  %s" % (len(bad), "\n  ".join(bad[:40])))


def pack(d, name):
    z = OUT + "/" + name
    with zipfile.ZipFile(z, "w", zipfile.ZIP_DEFLATED, compresslevel=6) as a:
        for r, _, files in sorted(os.walk(d)):
            for f in sorted(files):
                p = os.path.join(r, f)
                a.write(p, os.path.relpath(p, OUT))
    return z


def main():
    if not STRIP:
        stop("strip introuvable")
    shutil.rmtree(OUT, ignore_errors=True)
    words = prive()
    win, src = OUT + "/Sylve-" + VERSION, OUT + "/Sylve-" + VERSION + "-sources"
    program(win)
    sources(src)
    check(win, words)
    check(src, words)
    with open(OUT + "/SHA256.txt", "w", encoding="utf-8", newline="\n") as f:
        for z in (pack(win, "Sylve-%s-windows.zip" % VERSION), pack(src, "Sylve-%s-sources.zip" % VERSION)):
            f.write("%s  %s\n" % (hashlib.sha256(open(z, "rb").read()).hexdigest(), os.path.basename(z)))
            print("%-32s %.1f Mo" % (os.path.basename(z), os.path.getsize(z) / 2**20))
    print("rien de personnel trouvé (%d mots cherchés)" % len(words))


if __name__ == "__main__":
    main()
