#pragma once
// (2026-11-05) wave 3, #12: RECOLTE -> FORET, A SLICE BECOMES A TRACK'S SOUND.
// Pure C++17, no Rack header (tests/test_slice_shelf.cpp).
//
// On RECOLTE, a slice held (a pad of Note) + Duplicate copies that slice: the
// audio thread copies it, a block at a time, into the staging buffer here
// (allocated once on the UI thread, never on the audio thread). The UI thread
// (service(), every frame of RECOLTE's and FORET's panels) writes it as a WAV
// file, "REC 2026-11-05 14-30-12 T3-S5.wav", into the shelf's folder (the Rack
// user folder's PushRack/Slices: not one of FORET's sample folders, so the
// copies never mix with the families). The shelf lists that folder, newest
// first: REC 1 = the last slice copied.
//
// On FORET (machines/foret/Samples.hpp, PushForet.hpp): VOICE turned past the
// last file of the track's family = REC 1, REC 2... ; Duplicate + Browse = REC 1
// on the selected track. The file is loaded as any sample (a copy of the
// audio: no live link), kept in the patch's storage when the patch is saved
// (Foret.cpp saveSamples), in FORET's Undo.
#include "TimeStretch.hpp"  // (lot1512 liste, 23)
#include <cmath>
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <vector>

namespace core {

struct SliceShelf {
	static constexpr float kSeconds = 10.f;        // a longer slice is cut (FORET plays 10 s of a sample)
	static constexpr int kStageRate = 96000;       // the staging buffer holds kSeconds at this rate
	static constexpr int kListMax = 64;            // REC 1..64 (the newest files of the folder)
	enum State : int { IDLE = 0, FILLING = 1, READY = 2 };

	// --- staging (audio -> UI) -------------------------------------------------
	std::vector<int16_t> stage;     // interleaved stereo, allocated by reserve() (UI)
	int capFrames = 0;
	std::atomic<int> state{IDLE};
	int frames = 0;                 // written by the filler before READY
	float rate = 48000.f;
	char tag[16] = {};              // "T3-S5"
	// (lot1512 liste, 23) > 0 and not 1: the slice is time-stretched by this factor when
	// it is written (UI thread, core/TimeStretch.hpp), its pitch kept. 1 = as it came.
	float stretch = 1.f;
	// (sons2, breaks) The cue points of a break (RECOLTE: a whole loop and its
	// hits, "T3-BRK2"), set by the filler between begin() and finish(); written
	// as the file's 'cue ' chunk (FORET cuts the break there). 0 = a slice.
	static constexpr int kMarksMax = 64;
	int marks[kMarksMax] = {};
	int nmarks = 0;

	// --- the folder and its list (UI thread; count read anywhere) ----------------
	std::string dir;
	std::vector<std::string> paths;  // newest first
	std::atomic<int> count{0};
	std::atomic<uint32_t> written{0};  // one more at each slice written
	bool listed = false;
	std::string lastName;            // the last file written (the panels say it)

	/// UI thread: the staging buffer (once; a no-op after).
	void reserve(int frames = static_cast<int>(kSeconds * kStageRate)) {
		if (capFrames > 0 || frames <= 0)
			return;
		stage.assign(static_cast<size_t>(frames) * 2, 0);
		capFrames = frames;
	}

	// --- audio thread ---
	/// The staging buffer for a new slice, nullptr = busy (a slice is on its way) or none.
	int16_t* begin() {
		int s = IDLE;
		if (capFrames <= 0 || !state.compare_exchange_strong(s, FILLING, std::memory_order_acq_rel))
			return nullptr;
		nmarks = 0;  // (sons2, breaks)
		stretch = 1.f;  // (lot1512 liste, 23)
		return stage.data();
	}
	/// The slice is in the buffer (`n` frames at `r` Hz).
	void finish(int n, float r, const char* what) {
		frames = std::max(0, std::min(n, capFrames));
		rate = r > 0.f ? r : 48000.f;
		std::snprintf(tag, sizeof(tag), "%s", what ? what : "");
		state.store(READY, std::memory_order_release);
	}
	void abort() { state.store(IDLE, std::memory_order_release); }
	/// (sons2, breaks) Audio thread, while FILLING: the cue points of a break
	/// (frames of the staging buffer, in order).
	void setMarks(const int* m, int n) {
		nmarks = 0;
		for (int k = 0; k < n && nmarks < kMarksMax; k++)
			if (m[k] >= 0)
				marks[nmarks++] = m[k];
	}
	bool busy() const { return state.load(std::memory_order_acquire) != IDLE; }

	// --- UI thread ---
	/// The folder listed again (REC files, newest first).
	void list() {
		std::vector<std::string> found = all();
		if (found.size() > static_cast<size_t>(kListMax))
			found.resize(kListMax);
		paths = found;
		count.store(static_cast<int>(paths.size()), std::memory_order_release);
		listed = true;
	}
	/// (2026-11-13, ultime, C.13) The folder cleaned: the REC files past the
	/// `keep` newest deleted (FORET keeps its own copy of a slice it loaded, in
	/// the patch's storage). The number deleted.
	int prune(size_t keep = static_cast<size_t>(kListMax)) {
		namespace fs = std::filesystem;
		std::vector<std::string> found = all();
		int n = 0;
		for (size_t i = keep; i < found.size(); i++) {
			std::error_code ec;
			if (fs::remove(fs::u8path(found[i]), ec))
				n++;
		}
		list();
		return n;
	}
	/// Every REC file of the folder, newest first.
	std::vector<std::string> all() const {
		namespace fs = std::filesystem;
		std::vector<std::string> found;
		std::error_code ec;
		if (!dir.empty())
			for (fs::directory_iterator it(fs::u8path(dir), ec), end; !ec && it != end; it.increment(ec)) {
				std::string n;
				try {
					n = it->path().filename().u8string();
				}
				catch (...) {
					continue;
				}
				std::string low = n;
				for (char& c : low)
					c = static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
				if (low.rfind("rec ", 0) == 0 && low.size() > 4 && low.compare(low.size() - 4, 4, ".wav") == 0)
					found.push_back(it->path().u8string());
			}
		// Newest first by the time in the name; (2026-11-13, ultime) in the same
		// second (RECOLTE's eight slices at once, written slice 8 first) the
		// rest of the name in order: REC 1 = S1 ... REC 8 = S8.
		std::sort(found.begin(), found.end(), [](const std::string& a, const std::string& b) {
			auto name = [](const std::string& p) {
				size_t s = p.find_last_of("/\\");
				return s == std::string::npos ? p : p.substr(s + 1);
			};
			std::string x = name(a), y = name(b);
			const size_t kStamp = 23;  // "REC yyyy-mm-dd hh-mm-ss"
			int c = x.compare(0, kStamp, y, 0, kStamp);
			if (c != 0)
				return c > 0;
			if (x != y)
				return x < y;
			return a > b;
		});
		return found;
	}
	/// The path of REC `k` (0 = REC 1, the newest), "" = none.
	std::string pathOf(int k) const { return k >= 0 && k < static_cast<int>(paths.size()) ? paths[static_cast<size_t>(k)] : std::string(); }
	/// The file name of a slice copied at `when` (local time).
	static std::string nameOf(std::time_t when, const char* tag) {
		std::tm t{};
#ifdef _WIN32
		localtime_s(&t, &when);
#else
		localtime_r(&when, &t);
#endif
		char buf[64];
		std::snprintf(buf, sizeof(buf), "REC %04d-%02d-%02d %02d-%02d-%02d %s.wav", t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min,
		              t.tm_sec, tag && tag[0] ? tag : "SLICE");
		return buf;
	}
	/// 16-bit stereo PCM.
	static bool writeWav(const std::string& path, const int16_t* data, int n, float r) { return writeWav(path, data, n, r, nullptr, 0); }
	/// (sons2, breaks) With a 'cue ' chunk of `nm` points after the data.
	static bool writeWav(const std::string& path, const int16_t* data, int n, float r, const int* marks, int nm) {
		namespace fs = std::filesystem;
		std::ofstream f(fs::u8path(path), std::ios::binary);
		if (!f || n < 0)
			return false;
		auto w32 = [&](uint32_t v) {
			char b[4] = {char(v & 255), char((v >> 8) & 255), char((v >> 16) & 255), char((v >> 24) & 255)};
			f.write(b, 4);
		};
		auto w16 = [&](uint16_t v) {
			char b[2] = {char(v & 255), char((v >> 8) & 255)};
			f.write(b, 2);
		};
		uint32_t sr = static_cast<uint32_t>(r + 0.5f);
		uint32_t bytes = static_cast<uint32_t>(n) * 4;
		if (!marks || nm < 0)
			nm = 0;
		uint32_t cue = nm > 0 ? 8u + 4u + 24u * static_cast<uint32_t>(nm) : 0u;
		f.write("RIFF", 4);
		w32(36 + bytes + cue);
		f.write("WAVE", 4);
		f.write("fmt ", 4);
		w32(16);
		w16(1);
		w16(2);
		w32(sr);
		w32(sr * 4);
		w16(4);
		w16(16);
		f.write("data", 4);
		w32(bytes);
		for (size_t i = 0; i < static_cast<size_t>(n) * 2; i++)
			w16(static_cast<uint16_t>(data[i]));
		if (nm > 0) {
			f.write("cue ", 4);
			w32(4 + 24 * static_cast<uint32_t>(nm));
			w32(static_cast<uint32_t>(nm));
			for (int k = 0; k < nm; k++) {
				w32(static_cast<uint32_t>(k + 1));
				w32(static_cast<uint32_t>(marks[k]));
				f.write("data", 4);
				w32(0);
				w32(0);
				w32(static_cast<uint32_t>(marks[k]));
			}
		}
		return static_cast<bool>(f);
	}
	/// Every frame of a panel: a slice ready goes to its file, the list follows.
	/// `now`: the time for its name (0 = the clock). True: a file was written.
	bool service(std::time_t now = 0) {
		if (!listed)
			list();
		if (state.load(std::memory_order_acquire) != READY)
			return false;
		bool ok = false;
		if (!dir.empty()) {
			namespace fs = std::filesystem;
			std::error_code ec;
			fs::create_directories(fs::u8path(dir), ec);
			std::string name = nameOf(now ? now : std::time(nullptr), tag);
			std::string path = (fs::u8path(dir) / fs::u8path(name)).u8string();
			// Two slices in the same second: a number more.
			for (int k = 2; fs::exists(fs::u8path(path), ec) && k < 100; k++) {
				char more[24];
				std::snprintf(more, sizeof(more), "%s-%d", tag, k);
				name = nameOf(now ? now : std::time(nullptr), more);
				path = (fs::u8path(dir) / fs::u8path(name)).u8string();
			}
			try {
				if (stretch > 0.f && std::fabs(stretch - 1.f) > 1e-4f && nmarks == 0) {  // (lot1512 liste, 23) STRETCH
					std::vector<int16_t> st = stretchWsola(stage.data(), frames, rate, stretch);
					ok = writeWav(path, st.data(), static_cast<int>(st.size() / 2), rate, nullptr, 0);
				}
				else
					ok = writeWav(path, stage.data(), frames, rate, marks, nmarks);  // (sons2, breaks) a break's cue points
			}
			catch (...) {
				ok = false;
			}
			if (ok) {
				lastName = name;
				list();
				written.fetch_add(1, std::memory_order_acq_rel);
			}
		}
		state.store(IDLE, std::memory_order_release);
		return ok;
	}

	/// The one of the plugin.
	static SliceShelf& get() {
		static SliceShelf shelf;
		return shelf;
	}
};

}  // namespace core
