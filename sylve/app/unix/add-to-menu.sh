#!/bin/sh
# Puts this folder's Sylve among the applications of the desktop. Again after the folder moved.
here=$(cd "$(dirname "$0")" && pwd)
menu="${XDG_DATA_HOME:-$HOME/.local/share}/applications"
mkdir -p "$menu"
cat > "$menu/sylve.desktop" <<END
[Desktop Entry]
Type=Application
Name=Sylve
Comment=Machines to play live
Exec="$here/Sylve" %f
Icon=$here/sylve.png
Terminal=false
Categories=AudioVideo;Audio;Music;
END
echo "Done: Sylve is in the menu ($menu/sylve.desktop)."
