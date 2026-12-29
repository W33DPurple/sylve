#!/bin/bash
# images_page.sh [nom ...]   toutes les images de la page GitHub, refaites d'un coup après une compilation. De la racine de la copie :
#     bash app/outils/images_page.sh                     tout : six passages du robot, les images, l'animation, les deux PDF, le contrôle
#     bash app/outils/images_page.sh 3_usine             un seul passage (app/outils/page/3_usine.txt), puis les images et le contrôle
#     DOSSIER=../lot11_dj/build_app/dist bash ...        l'appli d'une autre copie
# Sylve tourne sur un bureau caché, muette, sans MIDI, une à la fois (../cache.py). Rien n'est publié.
# Code 0 : tout est bon. 1 : à regarder, les lignes FAUX disent quoi. 2 : rien n'a pu être lancé.
R="$(cygpath -m "$PWD")"; O="$R/app/outils"; H="$R/../cache.py"
[ -f "$O/images_page.py" ] || { echo "à lancer de la racine de la copie"; exit 2; }
D="${DOSSIER:-}"; for d in "$R/build_app/dist" "$R/../lot11_dj/build_app/dist"; do [ -z "$D" ] && [ -f "$d/Sylve.exe" ] && D="$d"; done
[ -f "$D/Sylve.exe" ] || { echo "pas de Sylve.exe : compiler d'abord, ou donner DOSSIER=.../dist"; exit 2; }
D="$(cd "$D" && pwd -W)"; W="$(dirname "$D")/page"  # les scripts écrivent dans ../page, vu de l'appli
[ -f "$H" ] || { echo "pas de ../cache.py : une fenêtre s'ouvrirait à l'écran"; exit 2; }
if [ "$D/res/pages/apres.js" -ot "$R/res/pages/apres.js" ] && ! cmp -s "$D/res/pages/apres.js" "$R/res/pages/apres.js"; then echo "attention : les pages de $D ne sont pas celles de cette copie"; fi
mkdir -p "$W/brut" "$W/gif" "$W/donnees"; export SYLVE_ESSAI=1
read -r T E TA EA <<< "$(python "$O/images_page.py" ecran | tr -d '\r')"; T=${TAILLE:-$T}; E=${ECHELLE:-$E}
echo "appli : $D"; echo "captures : $T, échelle $E ; arrangement : $TA, échelle $EA"
if [ $# -gt 0 ]; then L=("$@"); else L=(1_morceau 2_voix 3_usine 4_route 5_arrangement 6_guide); rm -f "$W"/brut/*.png "$W"/gif/*.png; touch "$W/debut"; fi
[ -f "$W/debut" ] || touch "$W/debut"
[ -f "$W/sons/tide.wav" ] || python "$O/images_page.py" sons "$W/sons" || exit 2
faux=0
for n in "${L[@]}"; do
	S="$O/page/$n.txt"; [ -f "$S" ] || { echo "pas de script $n"; exit 2; }
	t=$T; e=$E; case $n in 5_*) t=$TA; e=$EA;; 6_*) t=1920x1080; e=1;; esac
	rm -rf "$W/donnees/$n"; mkdir -p "$W/donnees/$n"; echo '{"tooltips": false}' > "$W/donnees/$n/settings.json"
	echo "== $n"
	( cd "$D" && python "$H" --duree "${DUREE:-600}" --dans . --sortie "$W/$n.res" Sylve.exe --donnees "$W/donnees/$n" --muet --sans-midi --taille $t --echelle $e --robot "$S" ); c=$?
	case $c in 4|5) echo "rien n'est lancé (code $c) : une partie, une pause ou une compilation en cours. Recommencer plus tard."; exit 2;; 124) echo "  FAUX $n : trop long (DUREE=${DUREE:-600} s)"; faux=1;; esac
	tr -d '\r' < "$W/$n.res" | /usr/bin/grep -aE "FAUX|robot : fini"
	tr -d '\r' < "$W/$n.res" | /usr/bin/grep -aq "robot : fini.* 0 faux" || faux=1
	/usr/bin/grep -haE "fatal|Exception" "$W/donnees/$n/log.txt" 2>/dev/null && faux=1
done
echo "== images"; python "$O/images_page.py" images "$W" || faux=1
if [ $# = 0 ]; then echo "== PDF"; bash "$O/../docs/quick-guide.sh" && python -X utf8 "$O/../docs/your-test.py" || { echo "  FAUX un PDF n'a pas été imprimé"; faux=1; }; fi
echo "== contrôle"; python "$O/images_page.py" controle "$W/debut" || faux=1
echo "à regarder avant de publier : $W/planche.jpg, $R/app/images/sylve.png, $R/app/images/play.gif"
[ $faux = 0 ] && echo "TOUT EST BON" || echo "À REVOIR : les lignes FAUX ci-dessus"
exit $faux
