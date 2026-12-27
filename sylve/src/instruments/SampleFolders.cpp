// FORÊT's samples (2026-11-04, fiabilité): the system's folders, asked of
// Windows in UTF-16 and given in UTF-8 (machines/foret/Samples.hpp reads
// them: Samples::documentsDir, programDataDir). Documents is the real one,
// moved to OneDrive or elsewhere included; a profile with an accent ("Hélène")
// gives its true path. Elsewhere than Windows: "" (Samples.hpp falls back on
// the environment). Its own file so that <windows.h> stays out of the rest.
#include <string>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shlobj.h>

namespace {
std::string utf8(const wchar_t* w) {
	int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
	if (n <= 1)
		return std::string();
	std::string s(static_cast<size_t>(n), '\0');
	WideCharToMultiByte(CP_UTF8, 0, w, -1, &s[0], n, nullptr, nullptr);
	s.resize(static_cast<size_t>(n - 1));
	return s;
}
std::string folder(int csidl) {
	wchar_t buf[MAX_PATH] = {};
	if (SHGetFolderPathW(nullptr, csidl, nullptr, SHGFP_TYPE_CURRENT, buf) != S_OK)
		return std::string();
	return utf8(buf);
}
}  // namespace

namespace foret {
std::string sampleDocumentsFolder() {
	return folder(CSIDL_PERSONAL);
}
std::string sampleProgramDataFolder() {
	return folder(CSIDL_COMMON_APPDATA);
}
}  // namespace foret

#else
#include <cstdlib>
#include <fstream>

namespace foret {
/// ~/Documents; on Linux the desktop's own name for it (XDG_DOCUMENTS_DIR="$HOME/Dokumente" in user-dirs.dirs).
std::string sampleDocumentsFolder() {
	const char* h = std::getenv("HOME");
	const std::string home = h ? h : "";
	if (home.empty())
		return std::string();
#ifndef __APPLE__
	const char* config = std::getenv("XDG_CONFIG_HOME");
	std::ifstream f((config && *config ? std::string(config) : home + "/.config") + "/user-dirs.dirs");
	const std::string key = "XDG_DOCUMENTS_DIR=\"";
	for (std::string line; std::getline(f, line);) {
		if (line.compare(0, key.size(), key) != 0)
			continue;
		std::string v = line.substr(key.size());
		v = v.substr(0, v.find('"'));
		if (v.compare(0, 6, "$HOME/") == 0 && v.size() > 6)
			return home + v.substr(5);
		if (!v.empty() && v[0] == '/')
			return v;
	}
#endif
	return home + "/Documents";
}
std::string sampleProgramDataFolder() {
	return std::string();
}
}  // namespace foret

#endif
