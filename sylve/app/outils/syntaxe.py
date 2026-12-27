"""Checks the syntax of every file of the application, three at a time, in a minute; nothing is built. usage, from the root:\n    make -n -k -f app/Makefile all > plan.txt; python app/outils/syntaxe.py plan.txt [WORD of a file...]"""
import re, subprocess, sys, os, time
from concurrent.futures import ThreadPoolExecutor
env=dict(os.environ); env["PATH"]=r"C:\msys64\mingw64\bin;C:\msys64\usr\bin;"+env["PATH"]
cmds=[l.strip() for l in open(sys.argv[1],encoding="utf-8",errors="replace") if re.search(r"^g\+\+.* -c ",l)]
only=sys.argv[2:]
if only: cmds=[c for c in cmds if any(o in c.split()[-1] for o in only)]
def one(c):
    f=c.split()[-1]; c=re.sub(r" -o \S+","",c).replace(" -c "," -fsyntax-only ").replace(" -MMD -MP","").replace(" -g1","").replace(" -O3"," -O0")
    t=time.time(); a=c.split(); a[0]=r"C:\msys64\mingw64\bin\g++.exe"; r=subprocess.run(a,capture_output=True,text=True,encoding="utf-8",errors="replace",env=env)
    e=[l for l in r.stderr.splitlines() if re.search(r"(error|fatal)|warning",l)]
    err=[l for l in e if "error" in l]; warn=[l for l in e if "warning" in l]
    print(f"{'FAUX' if r.returncode else 'ok  '} {f} {time.time()-t:.0f} s, {len(warn)} avertissements",flush=True)
    for l in err[:12]+warn[:4]: print("     "+l[:260],flush=True)
    return r.returncode
with ThreadPoolExecutor(3) as ex: bad=sum(1 for r in ex.map(one,cmds) if r)
print("fini,",bad,"faux sur",len(cmds))
