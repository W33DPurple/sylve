#pragma once
// (corr flux F6, analyse finale G39) GRAINE's browser (Shift + Browse) lists
// what Push Core wrote: PushRack\recordings (REC SONG, BOUNCE, SKIP BACK).
// They come first, with the breaks (loops on the tempo), the newest first:
// a BOUNCE of 8 bars made a minute ago is the first line. Pure C++17
// (tests/test_corr_flux_files.cpp).
#include "../foret/Samples.hpp"

#include <algorithm>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

namespace graine {

/// The folder, under Rack's user folder (asset::user), Push Core records into.
constexpr const char* kRecordingsFolder = "PushRack/recordings";

/// `L` built: the WAV / AIFF of `dir` (not its sub-folders) put at the head of
/// its breaks, the newest first. Nothing when the folder is not there.
inline void addRecordings(foret::SampleLibrary& L, const std::string& dir) {
	namespace fs = std::filesystem;
	std::error_code ec;
	fs::path root = fs::u8path(dir);
	if (dir.empty() || !fs::is_directory(root, ec))
		return;
	std::vector<std::pair<fs::file_time_type, fs::path>> found;
	for (fs::directory_iterator f(root, ec), end; !ec && f != end; f.increment(ec))
		if (f->is_regular_file(ec) && foret::sampleExtension(f->path()))
			found.emplace_back(f->last_write_time(ec), f->path());
	std::stable_sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
	foret::SampleLibrary rec;
	for (const auto& p : found)
		rec.addBreak(p.second, foret::SRC_MINE);
	L.breaks.insert(L.breaks.begin(), rec.breaks.begin(), rec.breaks.end());
}

/// (lot2012 graine2) `L` built: ATELIER's renders (foret::kAtelierFolder) put
/// first of all, the newest first, before the recordings. Nothing when the
/// folder is not there or is empty.
inline void addAtelier(foret::SampleLibrary& L, const std::string& dir) {
	std::vector<foret::SampleFile> a = foret::sampleNewestFirst(dir, foret::SRC_ATELIER);
	L.breaks.insert(L.breaks.begin(), a.begin(), a.end());
}
/// (lot2012 graine2) How many of ATELIER's renders head the list (FILES, scene 3: ATELIER).
inline int atelierHead(const foret::SampleLibrary& L) {
	int n = 0;
	while (n < static_cast<int>(L.breaks.size()) && L.breaks[static_cast<size_t>(n)].source == foret::SRC_ATELIER)
		n++;
	return n;
}

/// (corr flux F4, analyse finale E29) A set or a patch gives a slot `asked`; the
/// slot holds `held` (loaded: its buffer is in). The same file is not read
/// again (instruments/Graine.cpp loadFileInto, setFilesStage).
inline bool fileKept(const std::string& held, bool loaded, const std::string& asked) {
	return !asked.empty() && held == asked && loaded;
}

}  // namespace graine
