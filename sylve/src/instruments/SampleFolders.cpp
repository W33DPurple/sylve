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

namespace foret {
std::string sampleDocumentsFolder() {
	return std::string();
}
std::string sampleProgramDataFolder() {
	return std::string();
}
}  // namespace foret

#endif
