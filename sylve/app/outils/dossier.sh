# Assemble l'appli dans un dossier : dossier.sh <destination> (depuis la racine de la copie)
set -e
D="$1"; R=../appli_dep/Rack
mkdir -p "$D/machines"
mkdir -p "$D/res"; cp -r $R/res/fonts "$D/res/"; rm -rf "$D/res/ComponentLibrary"; cp -r app/res/composants "$D/res/ComponentLibrary"; cp -r $R/translations "$D/"
[ -f app/res/start.vcv ] && cp app/res/start.vcv "$D/res/"
mkdir -p "$D/licences"
cp -r res "$D/machines/" ; cp plugin.json "$D/machines/"
[ -f build_app/Sylve.exe ] && cp build_app/Sylve.exe "$D/Sylve.exe.nouveau" && mv -f "$D/Sylve.exe.nouveau" "$D/Sylve.exe"
cp $R/LICENSE-GPLv3.txt "$D/LICENCE-GPLv3.txt"
du -sh "$D"
