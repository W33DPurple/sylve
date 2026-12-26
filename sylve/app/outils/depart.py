"""The session of "Play something now": app/res/start.vcv, from the patch.json the robot left.
  Sylve.exe --robot app/tests/robot/depart.robot --neuve --donnees DIR ; python app/outils/depart.py DIR
Plain JSON (Sylve opens it as it is), without a path or a name of this computer."""
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from publier import prive

d = os.path.join(sys.argv[1], "autosave")
j = json.load(open(os.path.join(d, "patch.json"), encoding="utf-8"))
j.pop("path", None)
kept = [m for m in os.listdir(os.path.join(d, "modules")) if os.listdir(os.path.join(d, "modules", m))] if os.path.isdir(os.path.join(d, "modules")) else []
if kept:
    sys.exit("files beside the session, a plain JSON would lose them: %s" % kept)
t = json.dumps(j, ensure_ascii=False, separators=(",", ":"))
bad = [w.decode() for w in prive() if w in t.lower().encode("utf-8")] + re.findall(r"[A-Za-z]:[\\/]{1,2}[^\"]{0,60}", t)
if bad:
    sys.exit("personal: %s" % bad[:5])
os.makedirs("app/res", exist_ok=True)
with open("app/res/start.vcv", "w", encoding="utf-8", newline="\n") as f:
    f.write(t)
print("app/res/start.vcv: %d machines, %d kB" % (len(j["modules"]), len(t) // 1024))
