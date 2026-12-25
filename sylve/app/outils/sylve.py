"""Reads and plays the Sylve that is open, through its door (Réglages > Porte). One command an argument, or - for stdin:
    python app/outils/sylve.py etat ecran "haut Foret" "son 2000"
The commands: app/host/Robot.cpp. SYLVE_PORTE: another name than "sylve"."""
import os, sys, time
def ask(text, name=None):
    path = r"\\.\pipe\%s" % (name or os.environ.get("SYLVE_PORTE", "sylve"))
    for k in range(50):
        try: p = open(path, "r+b", buffering=0); break
        except FileNotFoundError: raise SystemExit("Sylve est fermée, ou sa porte aussi (Réglages > Porte).")
        except OSError:  # someone else is asking
            if k == 49: raise SystemExit("La porte de Sylve est occupée.")
            time.sleep(0.1)
    with p:
        p.write(text.encode("utf-8"))
        got = b""
        while b"\n" not in got: got += p.read(65536) or sys.exit("Sylve s'est fermée pendant la demande.")
        n, got = got.split(b"\n", 1)
        while len(got) < int(n): got += p.read(65536) or sys.exit("Sylve s'est fermée pendant la demande.")
    return got.decode("utf-8", "replace")
if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8")
    a = sys.argv[1:]
    if not a: raise SystemExit(__doc__)
    print(ask(sys.stdin.read() if a == ["-"] else "\n".join(a)), end="")
