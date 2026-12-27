"""The libraries Sylve is linked to, on Linux and macOS (on Windows: appli_dep/deps.sh). From the folder of the sources, once:
  python3 app/outils/deps_unix.py
Everything goes to ~/appli_lib (LIB=... for another folder, the same for make), static. Downloads libsamplerate, zstd and
libarchive, checks their sums; the others come from appli_dep, which is only read. CC, CXX, JOBS: as for make."""
import glob, hashlib, os, platform, shutil, subprocess, sys, tarfile, urllib.request

DEP = os.path.abspath("../appli_dep")
RACK = DEP + "/Rack/dep"
OUT = os.path.abspath(os.environ.get("LIB") or os.path.expanduser("~/appli_lib"))
SRC, INC, LIB = OUT + "/src", OUT + "/include", OUT + "/lib"
MAC = sys.platform == "darwin"
X86 = platform.machine() in ("x86_64", "AMD64")
CC = os.environ.get("CC") or ("clang" if MAC else "gcc")
CXX = os.environ.get("CXX") or ("clang++" if MAC else "g++")
JOBS = os.environ.get("JOBS") or "3"
FLAGS = (["-march=x86-64-v3"] if X86 else ["-mcpu=apple-m1"] if MAC else []) + (["-mmacosx-version-min=11.0"] if MAC else [])
if MAC:
    os.environ["MACOSX_DEPLOYMENT_TARGET"] = "11.0"  # cmake reads it
ARCHIVES = [
    ("https://github.com/libsndfile/libsamplerate/releases/download/0.1.9/libsamplerate-0.1.9.tar.gz", "0a7eb168e2f21353fb6d84da152e4512126f7dc48ccb0be80578c565413444c1"),
    ("https://github.com/facebook/zstd/releases/download/v1.5.6/zstd-1.5.6.tar.gz", "8c29e06cf42aacc1eafc4077ae2ec6c6fcb96a626157e0593d5e82a34fd403c1"),
    ("https://github.com/libarchive/libarchive/releases/download/v3.7.7/libarchive-3.7.7.tar.gz", "4cc540a3e9a1eebdefa1045d2e4184831100667e6d7d5b315bb1cbc951f8ddff"),
    ("glew-2.2.0.tgz", "d4fc82893cfb00109578d0a1a2337fb8ca335b3ceccf97b97e5cc7f08e4353e1"),
    ("jansson-2.12.tar.gz", "5f8dec765048efac5d919aded51b26a32a05397ea207aa769ff6b53c7027d2c9"),
]


def run(*cmd):
    print(" ".join(cmd), flush=True)
    subprocess.run(cmd, check=True, cwd=SRC)


def fetch(url, sha):
    name = SRC + "/" + os.path.basename(url)
    if not url.startswith("https:"):
        shutil.copyfile(DEP + "/" + url, name)
    elif not os.path.exists(name):
        print("download", url, flush=True)
        with urllib.request.urlopen(url, timeout=120) as r, open(name + ".part", "wb") as f:
            shutil.copyfileobj(r, f)
        os.replace(name + ".part", name)
    got = hashlib.sha256(open(name, "rb").read()).hexdigest()
    if got != sha:
        os.remove(name)
        sys.exit("%s: sha256 %s, expected %s" % (url, got, sha))
    with tarfile.open(name) as t:
        if hasattr(tarfile, "data_filter"):
            t.extractall(SRC, filter="data")
        else:
            t.extractall(SRC)


def cmake(src, *options):
    b = "build_" + src.split("/")[0]
    run("cmake", "-S", src, "-B", b, "-DCMAKE_BUILD_TYPE=Release", "-DCMAKE_POLICY_VERSION_MINIMUM=3.5", "-DCMAKE_INSTALL_PREFIX=" + OUT,
        "-DCMAKE_INSTALL_LIBDIR=lib", "-DBUILD_SHARED_LIBS=OFF", "-DCMAKE_C_COMPILER=" + CC, "-DCMAKE_CXX_COMPILER=" + CXX,
        "-DCMAKE_C_FLAGS=" + " ".join(FLAGS), "-DCMAKE_CXX_FLAGS=" + " ".join(FLAGS), *options)
    run("cmake", "--build", b, "-j", JOBS)
    run("cmake", "--install", b)


def by_hand(lib, sources, *flags):
    """A few files and no configure: compiled as they are."""
    objects = []
    for s in sources:
        o = lib + "_" + os.path.basename(s) + ".o"
        run(CXX if s.endswith(".cpp") else CC, "-O2", "-fPIC", *FLAGS, *(["-std=c++17"] if s.endswith(".cpp") else []), *flags, "-c", s, "-o", o)
        objects.append(o)
    a = "%s/lib%s.a" % (LIB, lib)
    if os.path.exists(a):
        os.remove(a)
    run("ar", "rcs", a, *objects)


def main():
    for d in (SRC, INC, LIB):
        os.makedirs(d, exist_ok=True)
    for url, sha in ARCHIVES:
        fetch(url, sha)
    for d in ("glfw", "rtaudio", "rtmidi", "speexdsp"):
        shutil.copytree(RACK + "/" + d, SRC + "/" + d, dirs_exist_ok=True)
    # A test (SYLVE_ESSAI) runs on machines without a graphics card: macOS then draws by software, if it is not forbidden to.
    nsgl = SRC + "/glfw/src/nsgl_context.m"
    s = open(nsgl, encoding="utf-8").read()
    a = "    addAttrib(NSOpenGLPFAAccelerated);\n"
    if s.count(a) != 1:
        sys.exit("nsgl_context.m of glfw has changed")
    with open(nsgl, "w", encoding="utf-8") as f:
        f.write("#include <stdlib.h>\n" + s.replace(a, "    if (!getenv(\"SYLVE_ESSAI\"))\n" + a))

    cmake("jansson-2.12", "-DJANSSON_BUILD_DOCS=OFF", "-DJANSSON_WITHOUT_TESTS=ON", "-DJANSSON_EXAMPLES=OFF")
    cmake("glfw", "-DGLFW_BUILD_EXAMPLES=OFF", "-DGLFW_BUILD_TESTS=OFF", "-DGLFW_BUILD_DOCS=OFF", *([] if MAC else ["-DGLFW_BUILD_WAYLAND=OFF"]))
    cmake("zstd-1.5.6/build/cmake", "-DZSTD_BUILD_PROGRAMS=OFF", "-DZSTD_BUILD_SHARED=OFF", "-DZSTD_BUILD_TESTS=OFF")
    off = "ACL BZip2 CAT CNG CPIO EXPAT ICONV LIBB2 LIBXML2 LZ4 LZMA LZO OPENSSL TAR TEST UNZIP WERROR ZLIB PCREPOSIX PCRE2POSIX".split()
    cmake("libarchive-3.7.7", *["-DENABLE_%s=OFF" % x for x in off], "-DENABLE_ZSTD=ON", "-DZSTD_INCLUDE_DIR=" + INC, "-DZSTD_LIBRARY=" + LIB + "/libzstd.a")

    by_hand("GLEW", ["glew-2.2.0/src/glew.c"], "-DGLEW_STATIC", "-DGLEW_NO_GLU", "-Iglew-2.2.0/include")
    # Rack's numbers and names of the drivers: src/rtaudio.cpp. JACK is looked for when Sylve runs (app/unix/Jack.cpp).
    by_hand("rtaudio", ["rtaudio/RtAudio.cpp"], "-DHAVE_GETTIMEOFDAY", *(["-D__MACOSX_CORE__"] if MAC else ["-D__LINUX_PULSE__", "-D__LINUX_ALSA__", "-D__UNIX_JACK__"]))
    by_hand("rtmidi", ["rtmidi/RtMidi.cpp"], "-D__MACOSX_CORE__" if MAC else "-D__LINUX_ALSA__")
    with open(SRC + "/libsamplerate-0.1.9/src/config.h", "w") as f:
        for name, value in (("HAVE_STDINT_H", 1), ("HAVE_LRINT", 1), ("HAVE_LRINTF", 1), ("SIZEOF_INT", 4), ("SIZEOF_LONG", 8), ("CPU_CLIPS_POSITIVE", 0),
                            ("CPU_CLIPS_NEGATIVE", 0), ("CPU_IS_BIG_ENDIAN", 0), ("CPU_IS_LITTLE_ENDIAN", 1), ("PACKAGE", '"libsamplerate"'), ("VERSION", '"0.1.9"')):
            f.write("#define %s %s\n" % (name, value))
    by_hand("samplerate", ["libsamplerate-0.1.9/src/%s.c" % x for x in ("samplerate", "src_sinc", "src_linear", "src_zoh")], "-Ilibsamplerate-0.1.9/src")
    with open(SRC + "/speexdsp/include/speex/speexdsp_config_types.h", "w") as f:  # what its configure writes
        f.write("#pragma once\n#include <stdint.h>\ntypedef int16_t spx_int16_t;\ntypedef uint16_t spx_uint16_t;\ntypedef int32_t spx_int32_t;\ntypedef uint32_t spx_uint32_t;\n")
    by_hand("speexdsp", ["speexdsp/libspeexdsp/resample.c"], "-DFLOATING_POINT", "-DUSE_SMALLFT", "-DEXPORT=", "-Ispeexdsp/include")

    for pattern in ("nanovg/src/*.h", "nanovg/example/stb_image_write.h", "nanosvg/src/*.h", "oui-blendish/*.h", "osdialog/*.h", "pffft/*.h",
                    "fuzzysearchdatabase/src/*.hpp", "tinyexpr/*.h"):
        found = glob.glob(RACK + "/" + pattern)
        if not found:
            sys.exit("missing in %s: %s" % (RACK, pattern))
        for f in found:
            shutil.copy(f, INC)
    shutil.copy(SRC + "/libsamplerate-0.1.9/src/samplerate.h", INC)
    for src, dst in ((RACK + "/filesystem/include/ghc", "ghc"), (SRC + "/speexdsp/include/speex", "speex"), (RACK + "/simde/simde", "simde"), (SRC + "/glew-2.2.0/include/GL", "GL")):
        shutil.copytree(src, INC + "/" + dst, dirs_exist_ok=True)
    for name, header in (("rtaudio", "RtAudio.h"), ("rtmidi", "RtMidi.h")):
        os.makedirs(INC + "/" + name, exist_ok=True)
        shutil.copy(SRC + "/" + name + "/" + header, INC + "/" + name)
    want = open("app/bibliotheques.txt").read().replace("libglew32.a", "libGLEW.a").split()
    missing = [a for a in want if not os.path.exists(LIB + "/" + a)]
    sys.exit("missing: " + " ".join(missing) if missing else 0)


if __name__ == "__main__":
    main()
