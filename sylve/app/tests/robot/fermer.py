"""The cross: python app/tests/robot/fermer.py EXE [porte] [joue] [rec]   (EXE in build_app/dist)
Opens Sylve on the hidden desktop (../cache.py), plays, closes its window as the cross does, says how long it takes to leave.
porte: with the door open (always opened to command it; without the word, it is shut again from SETTINGS' own switch first)."""
import ctypes as C, ctypes.wintypes as W, os, re, shutil, subprocess, sys, time

R = os.getcwd().replace("\\", "/")
sys.path.insert(0, R + "/app/outils")
import sylve
u, k = C.WinDLL("user32", use_last_error=True), C.WinDLL("kernel32", use_last_error=True)
u.OpenDesktopW.restype = W.HANDLE
u.OpenDesktopW.argtypes = [W.LPCWSTR, W.DWORD, W.BOOL, W.DWORD]
CB = C.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
u.EnumDesktopWindows.argtypes = [W.HANDLE, CB, W.LPARAM]
u.GetWindowThreadProcessId.argtypes = [W.HWND, C.POINTER(W.DWORD)]
u.PostMessageW.argtypes = [W.HWND, W.UINT, W.WPARAM, W.LPARAM]
u.SetThreadDesktop.argtypes = [W.HANDLE]


def pid_of(name):
    import msvcrt
    for _ in range(50):  # busy: the last caller has just left
        try:
            p = open(r"\\.\pipe\%s" % name, "r+b", buffering=0)
            break
        except OSError:
            time.sleep(0.1)
    n = W.DWORD()
    k.GetNamedPipeServerProcessId(W.HANDLE(msvcrt.get_osfhandle(p.fileno())), C.byref(n))
    p.close()
    return n.value


exe, words = sys.argv[1], sys.argv[2:]
name = "sylve_fermer_%d" % os.getpid()
d = "%s/build/tmp/fermer/%s" % (R, name)
shutil.rmtree(d, ignore_errors=True)
os.makedirs(d + "/d"), os.makedirs(d + "/local")
desk = re.search(r'CreateDesktopW\(\s*"([^"]+)"', open(R + "/../cache.py", encoding="utf-8").read()).group(1)
run = subprocess.Popen([sys.executable, R + "/../cache.py", "--duree", "60", "--dans", R + "/build_app/dist", "--sortie", d + "/sortie.txt", exe, "--donnees", d + "/d", "--muet",
                        "--sans-midi", "--neuve", "--taille", "1280x720", "--porte", name], env=dict(os.environ, LOCALAPPDATA=(d + "/local").replace("/", "\\")))
for _ in range(200):
    time.sleep(0.2)
    try:
        said = sylve.ask("etat", name)
        break
    except SystemExit:
        if run.poll() is not None: sys.exit("not started: %s" % run.returncode)
else: sys.exit("no door")
if "joue" in words: sylve.ask("accueil 0\nbulle 0\ngen Foret TECHNO 3\ngen Racine TECHNO 3\nlecture 1\nattendre 1500", name)
if "rec" in words: print(sylve.ask("touche R\nattendre 2500", name).strip()[:200])
pid = pid_of(name)
h = u.OpenDesktopW(desk, 0, False, 0x01FF)
hw = []


@CB
def each(w, _):
    n = W.DWORD()
    u.GetWindowThreadProcessId(w, C.byref(n))
    b = C.create_unicode_buffer(64)
    u.GetClassNameW(w, b, 64)
    if n.value == pid and b.value.startswith("GLFW") and u.IsWindowVisible(w): hw.append(w)
    return True


u.EnumDesktopWindows(h, each, 0)
u.SetThreadDesktop(h)
t = time.time()
print("window", len(hw), "closed", [bool(u.PostMessageW(w, 0x10, 0, 0)) for w in hw])
if "deux" in words: time.sleep(0.8), [u.PostMessageW(w, 0x10, 0, 0) for w in hw]
p = k.OpenProcess(0x100000, False, pid)
code = k.WaitForSingleObject(W.HANDLE(p), 12000) if p else 0
print("%s %s : %s" % (exe, " ".join(words), "left in %.1f s" % (time.time() - t) if code == 0 else "STILL THERE after 12 s"))
log = open(d + "/d/log.txt", encoding="utf-8", errors="replace").read()
print("  session kept:", os.path.exists(d + "/d/autosave/patch.json"), "| log ends:", log.strip().splitlines()[-1][-60:])
for r, _, f in os.walk(d + "/d/Recordings"):
    for x in f: print("  recorded", x, os.path.getsize(r + "/" + x))
if code: subprocess.run(["taskkill", "/F", "/PID", str(pid)], capture_output=True)
