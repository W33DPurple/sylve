# Assemble l'appli dans un dossier : dossier.sh <destination> (depuis la racine de la copie)
set -e
D="$1"; R=../appli_dep/Rack
mkdir -p "$D/machines"
mkdir -p "$D/res"; cp -r $R/res/fonts "$D/res/"; rm -rf "$D/res/ComponentLibrary"; cp -r app/res/composants "$D/res/ComponentLibrary"; cp -r $R/translations "$D/"
[ -f app/res/start.vcv ] && cp app/res/start.vcv "$D/res/"
mkdir -p "$D/licences"
mkdir -p "$D/guide"; cp -r guide/cards_en guide/cards_fr "$D/guide/"  # l'aide de chaque machine (app/ui/Help.cpp)
cp -r res "$D/machines/"; rm -f "$D/machines/res/pages/"*; node --expose-internals tests/pages/arbre.cjs res/pages "$D/machines/res/pages"  # les pages : leurs arbres seuls (app/ui/Js.cpp)
 cp plugin.json "$D/machines/"
[ -f build_app/Sylve.exe ] && cp build_app/Sylve.exe "$D/Sylve.exe.nouveau" && mv -f "$D/Sylve.exe.nouveau" "$D/Sylve.exe"
cp $R/LICENSE-GPLv3.txt "$D/LICENCE-GPLv3.txt"
cp "$D/LICENCE-GPLv3.txt" "$D/licences/GPL-3.0.txt"
cp app/README.txt app/LISEZMOI-FR.txt "$D/"
cp app/CHANGES.md "$D/CHANGES.txt"
python -X utf8 app/outils/guide.py "$D/Guide.html" en
python -X utf8 app/outils/guide.py "$D/Guide-FR.html" fr
du -sh "$D"
