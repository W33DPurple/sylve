# Building Sylve

Windows, [MSYS2](https://www.msys2.org) with the packages `mingw-w64-x86_64-gcc`, `-cmake`, `-ninja`, `make`, and Python 3 in the `PATH`.

The source archive looks like this:

    sylve/          this folder: app/ (the application), src/ (the machines), dep/link (Ableton Link), res/
    appli_dep/      deps.sh and Rack/, the sources of VCV Rack 2.6.6 and its libraries, unmodified

1. Once, the libraries, from `appli_dep`: `bash deps.sh`. The script downloads GLEW 2.2.0, Jansson 2.12, libsamplerate, zstd
   and libarchive, and puts everything in `%USERPROFILE%\appli_lib` (a path without spaces).
2. From `sylve`: `make -f app/Makefile -j3`. The program comes out in `build_app/Sylve.exe`.
3. `bash app/outils/dossier.sh <folder>` gathers the program and its resources; `python app/outils/publier.py` makes the published archives.

What Sylve changes in Rack is written in `app/outils/generer.py` and `app/engine/faire_moteur.py`: Rack's own files are not
touched, the modified versions are written to `build_app/gen`. Many comments in the code are in French.
