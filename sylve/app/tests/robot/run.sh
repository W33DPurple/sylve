#!/bin/bash
# run.sh NAME [options of Sylve...]: plays app/tests/robot/NAME.txt with the Sylve.exe of build_app, in a data folder of its own
# (build_app/robot/NAME, emptied first unless GARDE=1). From the root of the copy.
n=$1; shift
S="$(cygpath -m "$PWD")/app/tests/robot/$n.txt"; [ -f "$S" ] || S="$(cygpath -m "$n")"
n=$(basename "$n" .txt); D="$(cygpath -m "$PWD")/build_app/robot/${SUR:-$n}"
[ -n "$GARDE" ] || rm -rf "$D"; mkdir -p "$D"
cd build_app/dist || exit 1
SYLVE_ESSAI=1 timeout ${DUREE:-150} ./Sylve.exe --donnees "$D" --muet --sans-midi --taille 1280x720 --robot "$S" "$@" > "$D/$n.res" 2>&1; c=$?
cat "$D/$n.res"; /usr/bin/grep -haE "fatal|Exception" "$D/log.txt"; echo "== $n code $c"
