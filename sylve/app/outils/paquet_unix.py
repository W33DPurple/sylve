"""The archive to publish, on the system it is made on, from the folder of the sources, after make:
  python3 app/outils/paquet_unix.py
Linux: Sylve-<v>-linux-x86_64.tar.gz. macOS: Sylve-<v>-mac-apple-silicon.zip or -mac-intel.zip, with Sylve.app. Both in
build_app/publication, with their folder. Sends nothing."""
import hashlib, os, platform, shutil, struct, subprocess, sys, tarfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import publier  # what the Windows archive holds, and its licences

MAC = sys.platform == "darwin"
NAME = "Sylve-%s-%s" % (publier.VERSION, ("mac-apple-silicon" if platform.machine() == "arm64" else "mac-intel") if MAC else "linux-" + platform.machine())
DIR = publier.OUT + "/" + NAME


def resources(d):
    """What Sylve reads beside itself: the same as publier.program()."""
    publier.tree(publier.RACK + "/res", d + "/res", lambda p: "/res/fonts/" in p)
    publier.tree("app/res/composants", d + "/res/ComponentLibrary")
    publier.copy("app/res/start.vcv", d + "/res/start.vcv")
    publier.tree(publier.RACK + "/translations", d + "/translations")
    publier.app_res(d)
    if not os.path.exists(d + "/machines/res/pages/pont.arb"):  # not in the sources taken: made here
        publier.pages(d + "/machines")
    for f in ("cards_en", "cards_fr"):
        publier.tree("guide/" + f, d + "/guide/" + f)
    publier.manifest(d + "/machines/plugin.json")
    publier.licences(d + "/licences")
    for lang, f in (("en", "Guide.html"), ("fr", "Guide-FR.html")):
        subprocess.run([sys.executable, "app/outils/guide.py", d + "/" + f, lang], check=True, stdout=subprocess.DEVNULL)


def readme(d):
    """README.txt, its first section replaced by the one of this system."""
    s = open("app/README.txt", encoding="utf-8").read()
    a, b = s.index("GETTING STARTED"), s.index("YOUR FIRST SOUND")
    with open(d + "/README.txt", "w", encoding="utf-8", newline="\n") as f:
        f.write(s[:a] + open("app/unix/" + ("MAC.txt" if MAC else "LINUX.txt"), encoding="utf-8").read() + "\n" + s[b:])
    publier.copy("app/CHANGES.md", d + "/CHANGES.txt")


def pictures():
    """Those of sylve.ico, by size: PNG files, all of them."""
    b = open("app/res/sylve.ico", "rb").read()
    out = {}
    for i in range(struct.unpack_from("<H", b, 4)[0]):
        w, size, at = b[6 + 16 * i], *struct.unpack_from("<II", b, 6 + 16 * i + 8)
        out[w or 256] = b[at:at + size]
    return out


def icns(path):
    p = pictures()
    parts = b"".join(kind + struct.pack(">I", len(p[size]) + 8) + p[size]
                     for kind, size in ((b"icp4", 16), (b"icp5", 32), (b"icp6", 64), (b"ic07", 128), (b"ic08", 256)))
    with open(path, "wb") as f:
        f.write(b"icns" + struct.pack(">I", len(parts) + 8) + parts)


def program(path):
    publier.copy("build_app/Sylve", path)
    subprocess.run(["strip", "-x", path] if MAC else ["strip", path], check=True)
    os.chmod(path, 0o755)


def linux():
    program(DIR + "/Sylve")
    resources(DIR)
    publier.copy("app/unix/add-to-menu.sh", DIR + "/add-to-menu.sh")
    os.chmod(DIR + "/add-to-menu.sh", 0o755)
    with open(DIR + "/sylve.png", "wb") as f:
        f.write(pictures()[256])

    def nobody(t):
        t.uid = t.gid = 0
        t.uname = t.gname = ""
        return t
    out = DIR + ".tar.gz"
    with tarfile.open(out, "w:gz") as t:
        t.add(DIR, NAME, filter=nobody)
    return out


def mac():
    app = DIR + "/Sylve.app"
    inside = app + "/Contents"
    program(inside + "/MacOS/Sylve")
    resources(inside + "/Resources")
    icns(inside + "/Resources/sylve.icns")
    with open(inside + "/Info.plist", "w", encoding="utf-8") as f:
        f.write(open("app/unix/Info.plist", encoding="utf-8").read().replace("{VERSION}", publier.VERSION))
    # No certificate: a signature without a name, that Apple Silicon asks for to run anything.
    subprocess.run(["codesign", "--force", "--sign", "-", app], check=True)
    subprocess.run(["codesign", "--verify", "--strict", app], check=True)
    out = DIR + ".zip"
    subprocess.run(["ditto", "-c", "-k", "--keepParent", DIR, out], check=True)
    return out


def main():
    if not os.path.exists("build_app/Sylve"):
        sys.exit("build_app/Sylve is missing: make first (app/BUILDING.md)")
    shutil.rmtree(DIR, ignore_errors=True)
    os.makedirs(DIR)
    readme(DIR)
    out = mac() if MAC else linux()
    print("%s  %s  %.1f MB" % (hashlib.sha256(open(out, "rb").read()).hexdigest(), out, os.path.getsize(out) / 1e6))


if __name__ == "__main__":
    main()
