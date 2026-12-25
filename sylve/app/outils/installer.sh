# Installe Sylve pour l'utilisateur : dossier + raccourcis. Rack n'est pas touché. (depuis la racine de la copie)
set -e
bash app/outils/ouverte.sh && { echo "Sylve est ouverte : installation remise"; exit 1; }
D="$(cygpath -u "$LOCALAPPDATA")/Programs/Sylve"
[ -f "$D/Sylve.exe" ] && cp "$D/Sylve.exe" "$D/Sylve_precedente.exe"
bash app/outils/dossier.sh "$D"
cp app/LISEZMOI-FR.txt "$D/"
powershell -NoProfile -Command '
$t="$env:LOCALAPPDATA\Programs\Sylve\Sylve.exe"; $w=New-Object -ComObject WScript.Shell
foreach($p in [Environment]::GetFolderPath("Desktop"), [Environment]::GetFolderPath("Programs")){ $s=$w.CreateShortcut("$p\Sylve.lnk"); $s.TargetPath=$t; $s.WorkingDirectory=Split-Path $t; $s.Description="Les machines ultimes, sans VCV Rack"; $s.Save(); "raccourci : $p\Sylve.lnk" }'
sha256sum "$D/Sylve.exe" | cut -c1-8
