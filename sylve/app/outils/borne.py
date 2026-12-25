"""Lance une commande bash dans une boite Windows (Job Object) : memoire plafonnee, priorite basse,
coeurs limites. Si elle deborde, c'est ELLE qui echoue, pas le PC. Toujours a travers le verrou commun :
  bash "../seul.sh" 'python app/outils/borne.py "<commande>"'
Reglages : BORNE_GO (7), BORNE_COEURS (masque hexa, F00000 = quatre coeurs lents 20-23)."""
import ctypes as C, os, subprocess, sys
from ctypes import wintypes as W
k = C.WinDLL("kernel32", use_last_error=True)
class Basic(C.Structure):
    _fields_ = [("a", C.c_int64), ("b", C.c_int64), ("LimitFlags", W.DWORD), ("mi", C.c_size_t), ("ma", C.c_size_t),
                ("n", W.DWORD), ("Affinity", C.c_size_t), ("Priority", W.DWORD), ("sched", W.DWORD)]
class Ext(C.Structure):
    _fields_ = [("b", Basic), ("io", C.c_uint64 * 6), ("proc", C.c_size_t), ("job", C.c_size_t), ("pp", C.c_size_t), ("pj", C.c_size_t)]
k.CreateJobObjectW.restype = W.HANDLE
k.GetCurrentProcess.restype = W.HANDLE
k.SetInformationJobObject.argtypes = [W.HANDLE, C.c_int, C.c_void_p, W.DWORD]
k.AssignProcessToJobObject.argtypes = [W.HANDLE, W.HANDLE]
j = k.CreateJobObjectW(None, None)
e = Ext()
e.b.LimitFlags = 0x200 | 0x10 | 0x20 | 0x2000  # memoire du job, coeurs, priorite, tout s'arrete avec lui
e.b.Affinity = int(os.environ.get("BORNE_COEURS", "F00000"), 16)
e.b.Priority = 0x40 if os.environ.get("BORNE_DOUX") else 0x4000  # au repos (il joue), ou sous la normale
e.job = int(float(os.environ.get("BORNE_GO", "7")) * 2**30)
if not k.SetInformationJobObject(j, 9, C.byref(e), C.sizeof(e)) or not k.AssignProcessToJobObject(j, k.GetCurrentProcess()):
    sys.exit("borne : boite refusee (%d), rien lance" % C.get_last_error())
r = subprocess.call([r"C:\Program Files\Git\bin\bash.exe", "-c", " ".join(sys.argv[1:])])
x = Ext()
k.QueryInformationJobObject(W.HANDLE(j), 9, C.byref(x), C.sizeof(x), None)
print("borne : pic %.1f Go, code %d" % (x.pj / 2**30, r), flush=True)
os._exit(r)
