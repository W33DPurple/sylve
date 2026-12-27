# Building Sylve

## Windows

Windows, [MSYS2](https://www.msys2.org) with the packages `mingw-w64-x86_64-gcc`, `-cmake`, `-ninja`, `make`, and Python 3 in the `PATH`.

The source archive looks like this:

    sylve/          this folder: app/ (the application), src/ (the machines), dep/link (Ableton Link), res/
    appli_dep/      deps.sh and Rack/, the sources of VCV Rack 2.6.6 and its libraries, unmodified

1. Once, the libraries, from `appli_dep`: `bash deps.sh`. The script downloads GLEW 2.2.0, Jansson 2.12, libsamplerate, zstd
   and libarchive, and puts everything in `%USERPROFILE%\appli_lib` (a path without spaces).
2. From `sylve`: `make -f app/Makefile -j3`. The program comes out in `build_app/Sylve.exe`.
3. `bash app/outils/dossier.sh <folder>` gathers the program and its resources; `python app/outils/publier.py` makes the published archives.

## Linux

Ubuntu 22.04 or newer, x86-64. On Ubuntu and Debian:

    sudo apt install g++ make cmake python3 libx11-dev libxext-dev libxrandr-dev libxinerama-dev libxcursor-dev \
      libxi-dev libgl-dev libasound2-dev libpulse-dev libjack-jackd2-dev zenity

From `sylve`: `python3 app/outils/deps_unix.py` once (the libraries, in `~/appli_lib`), `make -f app/Makefile -j3`, then
`python3 app/outils/paquet_unix.py`: the folder and its `.tar.gz` are in `build_app/publication`. The archive opens on
systems whose glibc is not older than that of the computer it was made on. The sound threads ask for real-time priority: without it Sylve plays, and
says so in `log.txt`; the right is `@audio - rtprio 95` in `/etc/security/limits.d/audio.conf`, for an account of the group `audio`.

## macOS

macOS 11 or newer, Apple Silicon or Intel, each on its own kind of Mac. `xcode-select --install`, then `brew install cmake make`
(the make of macOS, 3.81, is too old: use `gmake`). From `sylve`: `python3 app/outils/deps_unix.py` once,
`gmake -f app/Makefile -j3`, then `python3 app/outils/paquet_unix.py`: `Sylve.app` and its zip are in `build_app/publication`.
The application is signed without a certificate; how to open it the first time is in `app/unix/MAC.txt`.

On both, `app/outils/github/build.yml` does the same on GitHub's machines.

## All systems

What Sylve changes in Rack is written in `app/outils/generer.py` and `app/engine/faire_moteur.py`: Rack's own files are not
touched, the modified versions are written to `build_app/gen`. Many comments in the code are in French.
