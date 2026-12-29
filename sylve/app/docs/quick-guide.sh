# quick-guide.html to Sylve-quick-guide.pdf, by the Edge of this PC, without a window and in a profile of its own.
cd "$(dirname "$0")" && D="$(cygpath -m "$PWD")" && P="$(mktemp -d)"
"/c/Program Files (x86)/Microsoft/Edge/Application/msedge.exe" --headless=new --disable-gpu --no-first-run --user-data-dir="$(cygpath -m "$P")" --allow-file-access-from-files \
	--no-pdf-header-footer --print-to-pdf="$D/Sylve-quick-guide.pdf" "file:///${D// /%20}/quick-guide.html" 2>/dev/null
rm -r "$P" 2>/dev/null; ls -la Sylve-quick-guide.pdf
