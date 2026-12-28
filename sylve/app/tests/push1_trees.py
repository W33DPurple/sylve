"""push1_trees.py REF : src/core/PushIO.cpp d'avant (REF) et d'aujourd'hui, chacun dans son arbre avec le
Rack de poche de push1_rack.hpp, pour comparer les octets du Push 1 (app/tests/push1_bytes.cpp).

    python -X utf8 app/tests/push1_trees.py 79b96d03
    python build/tmp/cc.py build/tmp/avant bytes.cpp avant.exe src/core/PushIO.cpp src/push/Push1.cpp
    python build/tmp/cc.py build/tmp/apres bytes.cpp apres.exe -DAPRES src/core/PushIO.cpp src/push/*.cpp
    build/tmp/avant/avant.exe build/tmp/avant.txt ; build/tmp/apres/apres.exe build/tmp/apres.txt ; puis comparer
"""

import os, subprocess, sys

FILES = ["src/core/PushIO.hpp", "src/core/PushIO.cpp", "src/core/SpscQueue.hpp", "src/push/Push1.hpp", "src/push/Push1.cpp", "src/push/PushLink.hpp"]
NEW = [f"src/push/{n}" for n in ("FalsePush.hpp", "Push23.hpp", "Push23.cpp", "Screen.hpp", "Screen.cpp", "ScreenFont.inc", "ScreenPng.hpp", "UsbScreen.hpp", "UsbScreen.cpp")]  # not UsbWindows.cpp: no test looks at the real USB


def put(root, path, data):
    path = os.path.join(root, path)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, "wb").write(data)


for root, files, read in (
    ("build/tmp/avant", FILES, lambda f: subprocess.run(["git", "show", f"{sys.argv[1]}:{f}"], capture_output=True, check=True).stdout),
    ("build/tmp/apres", FILES + NEW, lambda f: open(f, "rb").read()),
):
    for f in files:
        put(root, f, read(f))
    put(root, "src/plugin.hpp", open("app/tests/push1_rack.hpp", "rb").read())
    put(root, "bytes.cpp", open("app/tests/push1_bytes.cpp", "rb").read())
print("build/tmp/avant, build/tmp/apres")
