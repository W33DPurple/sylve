#pragma once
// (lot 1212 graine2) His own bank of samples, folder by folder (Shift + Browse,
// page BANK): every folder under a root that holds sound files (WAV, AIFF), in
// the order of their paths, and their files by name. Built on a thread of its
// own (never the audio thread, never the UI thread: 53 000 files take seconds),
// then handed over whole and never changed again: the audio thread reads it as
// it is (tests/test_lot1212_graine2_folders.cpp). Pure C++17.
#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <system_error>
#include <vector>

namespace graine {

struct FolderLib {
	struct File {
		std::string path;  // the whole path (UTF-8)
		std::string name;  // the file's name without its extension
	};
	struct Folder {
		std::string rel;  // its path under the root ("" = the root itself)
		int first = 0, count = 0;  // its files: files[first .. first + count)
	};
	std::string root;
	std::vector<Folder> folders;
	std::vector<File> files;
	bool cut = false;  // more files than `most`: the rest not listed
	// (graine3) Each file's role and styles (FileGen.hpp classify, on the thread that reads the bank).
	std::vector<uint8_t> role;
	std::vector<uint32_t> genres;  // (lot 1212 fusion) bits GS_: 15 styles since STYLES; (corr2 rythme, R11) 18: 32 bits

	// Only the UI writes overrides. Push and GEN FILES read the same mask.
	std::shared_ptr<std::atomic<uint32_t>[]> tags;
	uint32_t genreMask(size_t i) const {
		const uint32_t m = tags ? tags[i].load(std::memory_order_relaxed) : UINT32_MAX;
		return m == UINT32_MAX ? genres[i] : m;
	}

	static bool soundExt(const std::string& e) {
		std::string x = e;
		for (char& c : x)
			c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
		for (const char* k : {".wav", ".aif", ".aiff", ".aifc", ".mp3", ".flac", ".ogg", ".oga", ".m4a", ".aac"})  // (lot 20) all that CONFLUENCE reads
			if (x == k)
				return true;
		return false;
	}
	/// Reads the tree under `dir` (any thread but the audio one). `stop` set:
	/// it gives up (the module goes). False: no such folder.
	bool build(const std::string& dir, size_t most = 200000, const std::atomic<bool>* stop = nullptr) {
		namespace fs = std::filesystem;
		root = dir;
		folders.clear();
		files.clear();
		cut = false;
		std::error_code ec;
		const fs::path base = fs::u8path(dir);
		if (dir.empty() || !fs::is_directory(base, ec))
			return false;
		struct Found {
			std::string rel, path, name;
		};
		std::vector<Found> all;
		fs::recursive_directory_iterator it(base, fs::directory_options::skip_permission_denied, ec), end;
		for (; !ec && it != end; it.increment(ec)) {
			if (stop && stop->load(std::memory_order_relaxed))
				return false;
			std::error_code e2;
			if (!it->is_regular_file(e2))
				continue;
			const fs::path& p = it->path();
			if (!soundExt(p.extension().u8string()))
				continue;
			if (all.size() >= most) {
				cut = true;
				break;
			}
			std::string rel = p.parent_path().lexically_relative(base).generic_u8string();
			if (rel == ".")
				rel.clear();
			all.push_back({rel, p.u8string(), p.stem().u8string()});
		}
		auto lower = [](const std::string& s) {
			std::string x = s;
			for (char& c : x)
				c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
			return x;
		};
		std::sort(all.begin(), all.end(), [&](const Found& a, const Found& b) {
			if (a.rel != b.rel)
				return lower(a.rel) < lower(b.rel);
			return lower(a.name) < lower(b.name);
		});
		files.reserve(all.size());
		for (const Found& f : all) {
			if (folders.empty() || folders.back().rel != f.rel)
				folders.push_back({f.rel, static_cast<int>(files.size()), 0});
			files.push_back({f.path, f.name});
			folders.back().count++;
		}
		return true;
	}
	/// The folder of file `i` (a binary search), -1 = none.
	int folderOf(int i) const {
		if (i < 0 || i >= static_cast<int>(files.size()))
			return -1;
		int lo = 0, hi = static_cast<int>(folders.size()) - 1;
		while (lo < hi) {
			const int mid = (lo + hi + 1) / 2;
			if (folders[static_cast<size_t>(mid)].first <= i)
				lo = mid;
			else
				hi = mid - 1;
		}
		return lo;
	}
};

}  // namespace graine
