#pragma once
// (2026-12-02, lot fm_wt) THE PLAYER'S WAVETABLES for NEURO, the family of
// RACINE and SPORE (machines/racine/Neuro.hpp, machines/spore/Neuro.hpp, the
// same file twice): a WAV file read as cycles. Pure C++17, no Rack header
// (tests/test_fm_wt_tables.cpp).
//
//   THE FILE   RIFF/WAVE, mono or stereo (the mean of the two sides), PCM 16,
//              24, 32 bits or float 32 bits, whatever its rate (a cycle is a
//              cycle). 256 cycles of 2048 at most. The size of a cycle: the
//              chunk 'clm ' (Serum's, "<!>2048 ...") when it fits the file;
//              else 2048 when the length is made of it; else the whole file as
//              one cycle when it can be nothing else (256, 512, 1024 samples,
//              or no multiple of these); else CYCLE has to be chosen (AUTO
//              says so, the table of before plays on). The readers of the
//              project (SampleIO.hpp, Wav.hpp) cut a broken file short and
//              know no 'clm ': this one refuses it.
//   THE TABLE  every cycle kept (the reading takes any number of frames: the
//              first is Position 0, the last Position 100 %), without its
//              mean, its first 256 harmonics in seven octaves as the factory's
//              tables; ONE gain for the whole table, its highest peak at 1:
//              what differs in level between the cycles stays.
//   THE SHELF  eight slots a machine, USER 1 to 8 (shared by its scenes; the
//              CHOICE, racine::Son::table, is the sound's). The worker's
//              thread reads and computes; the audio thread takes a table by an
//              atomic exchange, keeps the one before while a voice still reads
//              it (its crossfade), then hands it back: never allocated nor
//              freed on the audio thread. Several files asked quickly: the
//              last one only.
//   KEPT       the patch holds each slot's path and CYCLE; saving it also
//              writes a copy of the file into the patch's storage, as FORET's
//              samples (that copy is read first when the patch opens). Neither
//              there: the slot is empty, named, and NEURO plays the factory
//              table of TONE 2.
#include "../../core/SpscQueue.hpp"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <mutex>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

namespace neurotable {

constexpr int kSlots = 8;
constexpr int kMaxCycles = 256;
constexpr int kMaxOne = 8192;  // a single cycle of any length, samples
constexpr size_t kMaxBytes = size_t(8) << 20;  // 256 x 2048 stereo 32 bits is 4 MB; the rest is other chunks
// The layout of a frame: NEURO's (Neuro.hpp checks it).
constexpr int kLevels = 7, kHarm0 = 256, kLen0 = 1024;
constexpr int levelLen(int l) { return (kLen0 >> l) < 32 ? 32 : (kLen0 >> l); }
constexpr int levelOffset(int l) { return l <= 0 ? 0 : levelOffset(l - 1) + levelLen(l - 1); }
constexpr int kFrameSize = levelOffset(kLevels);

/// CYCLE: how the file is cut. Saved by name; a later one goes at the end.
enum Cycle : int { CY_AUTO, CY_256, CY_512, CY_1024, CY_2048, CY_ONE, CY_COUNT };
constexpr const char* kCycleNames[CY_COUNT] = {"AUTO", "256", "512", "1024", "2048", "ONE"};
constexpr int kCycleSize[CY_COUNT] = {0, 256, 512, 1024, 2048, 0};
inline int cycleByName(const char* s) {
	for (int k = 0; s && k < CY_COUNT; k++)
		if (!std::strcmp(s, kCycleNames[k]))
			return k;
	return CY_AUTO;
}

/// Why a file is refused (34 characters at most with what comes before).
enum Why : int {
	W_OK, W_MISSING, W_NOT_WAV, W_BROKEN, W_FORMAT, W_CHANNELS, W_SHORT, W_LONG, W_CHOOSE, W_VALUES, W_SILENT, W_MEMORY, W_NO_FILES, W_FULL, W_COUNT
};
inline const char* whyText(int w) {
	static const char* const k[W_COUNT] = {"ok",          "file missing", "not a WAV",    "broken WAV",    "16/24/32/float only", "mono/stereo only", "too short",
	                                       "too long",    "choose Cycle", "bad values",   "silent",        "no memory",           "folder empty",     "no free USER"};
	return w >= 0 && w < W_COUNT ? k[w] : "";
}

// --- the file ---------------------------------------------------------------------------------
struct Audio {
	std::vector<float> x;  // mono
	int clm = 0;           // the cycle its 'clm ' chunk says, 0 = none valid
	bool stereo = false;
};

inline Why parse(const uint8_t* b, size_t n, Audio& out) {
	out = Audio();
	auto u16 = [b](size_t at) { return static_cast<unsigned>(b[at]) | (static_cast<unsigned>(b[at + 1]) << 8); };
	auto u32 = [b](size_t at) {
		return static_cast<uint32_t>(b[at]) | (static_cast<uint32_t>(b[at + 1]) << 8) | (static_cast<uint32_t>(b[at + 2]) << 16) |
		       (static_cast<uint32_t>(b[at + 3]) << 24);
	};
	if (!b || n < 12 || std::memcmp(b, "RIFF", 4) || std::memcmp(b + 8, "WAVE", 4))
		return W_NOT_WAV;
	unsigned format = 0, channels = 0, bits = 0, align = 0;
	bool haveFmt = false, haveData = false;
	size_t dataAt = 0, dataSize = 0;
	for (size_t at = 12; at + 8 <= n;) {
		const size_t size = u32(at + 4), room = n - at - 8;
		const uint8_t* id = b + at;
		const bool fmt = !std::memcmp(id, "fmt ", 4), data = !std::memcmp(id, "data", 4);
		if (size > room) {
			if (fmt || data)
				return W_BROKEN;  // cut short, or a false size
			break;                // something after the sound: left out
		}
		if (fmt && !haveFmt) {
			if (size < 16)
				return W_BROKEN;
			format = u16(at + 8);
			channels = u16(at + 10);
			align = u16(at + 20);
			bits = u16(at + 22);
			if (format == 0xFFFE) {
				if (size < 26)
					return W_BROKEN;
				format = u16(at + 32);
			}
			haveFmt = true;
		}
		else if (data && !haveData) {
			dataAt = at + 8;
			dataSize = size;
			haveData = true;
		}
		else if (!std::memcmp(id, "clm ", 4) && size >= 4) {
			char t[16] = {};
			std::memcpy(t, b + at + 8, std::min(size, sizeof(t) - 1));
			if (!std::memcmp(t, "<!>", 3)) {
				const long v = std::strtol(t + 3, nullptr, 10);
				if (v == 256 || v == 512 || v == 1024 || v == 2048)
					out.clm = static_cast<int>(v);
			}
		}
		at += 8 + size;
		if ((size & 1u) && at < n)
			at++;
	}
	if (!haveFmt || !haveData)
		return W_BROKEN;
	const bool pcm = format == 1 && (bits == 16 || bits == 24 || bits == 32), flt = format == 3 && bits == 32;
	if (!pcm && !flt)
		return W_FORMAT;
	if (channels < 1 || channels > 2)
		return W_CHANNELS;
	const size_t bytes = bits / 8;
	if (align != bytes * channels || dataSize % align)
		return W_BROKEN;
	const size_t frames = dataSize / align;
	if (frames == 0)
		return W_SHORT;
	if (frames > static_cast<size_t>(kMaxCycles) * 2048)
		return W_LONG;
	out.stereo = channels == 2;
	out.x.resize(frames);
	for (size_t i = 0; i < frames; i++) {
		double sum = 0.0;
		for (unsigned c = 0; c < channels; c++) {
			const size_t p = dataAt + i * align + c * bytes;
			double v;
			if (flt) {
				const uint32_t raw = u32(p);
				float f;
				std::memcpy(&f, &raw, 4);
				if (!std::isfinite(f) || std::fabs(f) > 1000.f)
					return W_VALUES;
				v = f;
			}
			else if (bits == 16)
				v = static_cast<int16_t>(u16(p)) / 32768.0;
			else if (bits == 24)
				v = static_cast<int32_t>((static_cast<uint32_t>(b[p]) << 8) | (static_cast<uint32_t>(b[p + 1]) << 16) | (static_cast<uint32_t>(b[p + 2]) << 24)) /
				    2147483648.0;
			else
				v = static_cast<int32_t>(u32(p)) / 2147483648.0;
			sum += v;
		}
		out.x[i] = static_cast<float>(sum / channels);
	}
	return W_OK;
}

/// How `frames` samples are cut: the size of a cycle and how many. W_CHOOSE:
/// several sizes fit, or none (nothing is guessed). `rest`: samples left out
/// after the last whole cycle (a size chosen by hand only).
inline Why cut(size_t frames, int clm, int mode, int& size, int& count, int& rest) {
	size = count = rest = 0;
	if (frames < 16)
		return W_SHORT;
	auto whole = [&](size_t s) {
		size = static_cast<int>(s);
		count = static_cast<int>(std::min<size_t>(frames / s, 100000));
		rest = static_cast<int>(frames % s);
		return count < 1 ? W_SHORT : (count > kMaxCycles ? W_LONG : W_OK);
	};
	if (mode == CY_ONE)
		return frames > static_cast<size_t>(kMaxOne) ? W_LONG : whole(frames);
	if (mode > CY_AUTO && mode < CY_ONE)
		return whole(static_cast<size_t>(kCycleSize[mode]));
	if (clm > 0 && frames % static_cast<size_t>(clm) == 0 && frames / static_cast<size_t>(clm) <= static_cast<size_t>(kMaxCycles))
		return whole(static_cast<size_t>(clm));
	if (frames % 2048 == 0)
		return whole(2048);
	if (frames == 256 || frames == 512 || frames == 1024)
		return whole(frames);
	if (frames < 2048 && frames % 256 != 0)
		return whole(frames);  // no size cuts it: one cycle
	return W_CHOOSE;
}

// --- the table --------------------------------------------------------------------------------
struct Table {
	int frames = 0;  // 0: an empty slot (`name`: the file that is missing)
	int size = 0, rest = 0;
	bool clm = false, stereo = false;
	bool byPatch = false;  // a patch, a set or a sound of the bank asked for it, not the hand
	char name[40] = {};
	std::vector<float> data;  // [frame][level samples]
	const float* base() const { return data.data(); }
};

/// In place, `a.size()` a power of two.
inline void fft(std::vector<std::complex<double>>& a, bool inverse) {
	const size_t n = a.size();
	for (size_t i = 1, j = 0; i < n; i++) {
		size_t bit = n >> 1;
		for (; j & bit; bit >>= 1)
			j ^= bit;
		j ^= bit;
		if (i < j)
			std::swap(a[i], a[j]);
	}
	for (size_t len = 2; len <= n; len <<= 1) {
		const std::complex<double> wl = std::polar(1.0, (inverse ? 2.0 : -2.0) * 3.14159265358979323846 / static_cast<double>(len));
		for (size_t i = 0; i < n; i += len) {
			std::complex<double> w(1.0);
			for (size_t k = 0; k < len / 2; k++) {
				const std::complex<double> u = a[i + k], v = a[i + k + len / 2] * w;
				a[i + k] = u + v;
				a[i + k + len / 2] = u - v;
				w *= wl;
			}
		}
	}
}

/// The cycles of `x` into `t`. Not on the audio thread.
inline Why build(const std::vector<float>& x, int size, int count, Table& t) {
	if (size < 16 || count < 1 || count > kMaxCycles || static_cast<size_t>(size) * static_cast<size_t>(count) > x.size())
		return W_BROKEN;
	t.frames = count;
	t.size = size;
	t.data.assign(static_cast<size_t>(count) * kFrameSize, 0.f);
	const size_t n = static_cast<size_t>(size);
	const bool pow2 = (n & (n - 1)) == 0;
	const int top = std::min(kHarm0, (size - 1) / 2);  // its harmonics (the one at half the rate has no phase: out)
	std::vector<std::complex<double>> spec(static_cast<size_t>(top) + 1), work;
	float peak = 0.f;
	for (int f = 0; f < count; f++) {
		const float* in = x.data() + static_cast<size_t>(f) * n;
		if (pow2) {
			work.assign(in, in + n);
			fft(work, false);
			for (int h = 1; h <= top; h++)
				spec[static_cast<size_t>(h)] = work[static_cast<size_t>(h)] / static_cast<double>(n);
		}
		else
			for (int h = 1; h <= top; h++) {
				std::complex<double> s = 0.0;
				const std::complex<double> turn = std::polar(1.0, -2.0 * 3.14159265358979323846 * h / static_cast<double>(n));
				std::complex<double> w = 1.0;
				for (size_t i = 0; i < n; i++) {
					s += static_cast<double>(in[i]) * w;
					w *= turn;
				}
				spec[static_cast<size_t>(h)] = s / static_cast<double>(n);
			}
		float* out = t.data.data() + static_cast<size_t>(f) * kFrameSize;
		for (int l = 0; l < kLevels; l++) {
			const int len = levelLen(l), harm = std::min(kHarm0 >> l, top);
			work.assign(static_cast<size_t>(len), 0.0);  // no mean: the bin 0 stays empty
			for (int h = 1; h <= harm && h < len / 2; h++) {
				work[static_cast<size_t>(h)] = spec[static_cast<size_t>(h)];
				work[static_cast<size_t>(len - h)] = std::conj(spec[static_cast<size_t>(h)]);
			}
			fft(work, true);
			for (int i = 0; i < len; i++) {
				const float v = static_cast<float>(work[static_cast<size_t>(i)].real());
				out[levelOffset(l) + i] = v;
				if (l == 0)
					peak = std::max(peak, std::fabs(v));
			}
		}
	}
	if (!(peak > 1e-5f) || !std::isfinite(peak))
		return W_SILENT;
	const float gain = 1.f / peak;  // one for the whole table
	for (float& v : t.data)
		v *= gain;
	return W_OK;
}

// --- the folder -------------------------------------------------------------------------------
inline std::string lower(std::string s) {
	for (char& c : s)
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	return s;
}
/// <Documents>\PushRack\Wavetables (beside FORET's Samples).
inline std::string folderIn(const std::string& documents) {
	if (documents.empty())
		return std::string();
	return (std::filesystem::u8path(documents) / "PushRack" / "Wavetables").u8string();
}
/// Its WAV files, three folders deep at most, by name.
inline std::vector<std::string> listFolder(const std::string& folder) {
	namespace fs = std::filesystem;
	std::vector<std::string> out;
	try {
		std::error_code ec;
		fs::recursive_directory_iterator it(fs::u8path(folder), fs::directory_options::skip_permission_denied, ec), end;
		for (; !ec && it != end && out.size() < 4000; it.increment(ec)) {
			if (it.depth() > 3) {
				it.disable_recursion_pending();
				continue;
			}
			std::error_code e2;
			if (!it->is_regular_file(e2))
				continue;
			try {  // a name that is not UTF-8: left out
				if (lower(it->path().extension().u8string()) == ".wav")
					out.push_back(it->path().u8string());
			}
			catch (...) {
			}
		}
	}
	catch (...) {
	}
	std::sort(out.begin(), out.end(), [](const std::string& a, const std::string& b) { return lower(a) < lower(b); });
	return out;
}
inline std::string stemOf(const std::string& path) {
	try {
		return std::filesystem::u8path(path).stem().u8string();
	}
	catch (...) {
		return std::string();
	}
}
/// The name of the copy of `path` in the patch's storage (as FORET's samples).
inline std::string storedName(const std::string& path) {
	uint32_t h = 2166136261u;
	for (unsigned char c : path) {
		h ^= c;
		h *= 16777619u;
	}
	char head[24];
	std::snprintf(head, sizeof(head), "wt_%08x_", static_cast<unsigned>(h));
	try {
		return head + std::filesystem::u8path(path).filename().u8string();
	}
	catch (...) {
		return std::string(head) + "table.wav";
	}
}
inline Why readBytes(const std::string& path, std::vector<uint8_t>& out) {
	namespace fs = std::filesystem;
	try {
		const fs::path p = fs::u8path(path);
		std::error_code ec;
		if (!fs::is_regular_file(p, ec))
			return W_MISSING;
		const uintmax_t size = fs::file_size(p, ec);
		if (ec)
			return W_MISSING;
		if (size > kMaxBytes)
			return W_LONG;
		std::ifstream f(p, std::ios::binary);
		if (!f)
			return W_MISSING;
		out.resize(static_cast<size_t>(size));
		if (size)
			f.read(reinterpret_cast<char*>(out.data()), static_cast<std::streamsize>(size));
		out.resize(static_cast<size_t>(f.gcount() < 0 ? 0 : f.gcount()));
		return W_OK;
	}
	catch (const std::bad_alloc&) {
		return W_MEMORY;
	}
	catch (...) {
		return W_MISSING;
	}
}

// --- the shelf --------------------------------------------------------------------------------
/// What the worker has to say (the display's line).
struct News {
	int slot = 0, why = W_OK, frames = 0;
	char name[24] = {};
};
/// What the Push asks.
enum AskOp : uint8_t { AK_TURN, AK_CYCLE, AK_CLEAR, AK_SCAN };
struct Ask {
	uint8_t op = AK_TURN;
	int8_t slot = 0;
	int16_t v = 0;
};

struct Shelf {
	Shelf() = default;
	Shelf(const Shelf&) = delete;
	Shelf& operator=(const Shelf&) = delete;
	/// (The engine is stopped, the worker does not know it any more.)
	~Shelf() {
		for (int s = 0; s < kSlots; s++) {
			delete now_[s];
			delete dying_[s];
			delete ready_[s].exchange(nullptr);
			delete spent_[s].exchange(nullptr);
		}
	}

	// --- the audio thread -----------------------------------------------------------------
	/// The table of slot `s` (0..7), nullptr = none there.
	const Table* at(int s) const { return s >= 0 && s < kSlots && now_[s] && now_[s]->frames > 0 ? now_[s] : nullptr; }
	/// The name of slot `s` ("" = nothing asked), missing or not.
	const char* name(int s) const { return s >= 0 && s < kSlots && now_[s] ? now_[s]->name : ""; }
	const Table* raw(int s) const { return s >= 0 && s < kSlots ? now_[s] : nullptr; }
	/// Once a sample, one slot a call: the table that came, the one before
	/// handed back once `used(table)` says no voice reads it. The slot whose
	/// table changed, -1 = none.
	template <class Used>
	int take(Used used) {
		const int s = look_;
		look_ = (look_ + 1) % kSlots;
		if (dying_[s]) {
			if (used(dying_[s]) || spent_[s].load(std::memory_order_relaxed))
				return -1;
			spent_[s].store(dying_[s], std::memory_order_release);
			dying_[s] = nullptr;
		}
		if (!ready_[s].load(std::memory_order_relaxed))
			return -1;
		Table* t = ready_[s].exchange(nullptr, std::memory_order_acq_rel);
		if (!t)
			return -1;
		dying_[s] = now_[s];
		now_[s] = t;
		return s;
	}
	/// (lot2012 atelier4) Called by service() (the worker) before its own work; nullptr: none.
	void (*before)(void*) = nullptr;
	void* beforeCtx = nullptr;
	SpscQueue<Ask, 64> asks;    // audio -> worker
	SpscQueue<News, 32> news;   // worker -> audio
	std::atomic<int> cycleShown[kSlots] = {};
	std::atomic<bool> loading[kSlots] = {};

	// --- any thread but the audio one -------------------------------------------------------
	/// The folders: the system's Documents, the patch's storage.
	void setDocuments(const std::string& documents) {
		std::lock_guard<std::mutex> lock(mu_);
		folder_ = folderIn(documents);
	}
	void setFolder(const std::string& folder) {
		std::lock_guard<std::mutex> lock(mu_);
		folder_ = folder;
	}
	/// (lot 0812C genre) The plugin's own tables (res/wavetables): walked after
	/// his files, so the Push finds twelve even when his folder is empty.
	void setFactory(const std::string& folder) {
		std::lock_guard<std::mutex> lock(mu_);
		factory_ = folder;
	}
	/// The plugin's tables, by name ("" folder: none). Not the audio thread.
	std::vector<std::string> factoryFiles() const {
		std::string f;
		{
			std::lock_guard<std::mutex> lock(mu_);
			f = factory_;
		}
		return f.empty() ? std::vector<std::string>() : listFolder(f);
	}
	/// Where he puts his wavetables; made if absent.
	std::string folder() {
		std::string f;
		{
			std::lock_guard<std::mutex> lock(mu_);
			f = folder_;
		}
		makeFolder(f);
		return f;
	}
	/// The patch's storage is known (Module::onAdd): what was missing, again.
	void setStore(const std::string& dir) {
		std::lock_guard<std::mutex> lock(mu_);
		store_ = dir;
		for (Slot& s : slot_)
			if (s.missing) {
				s.want = s.kept;
				s.restore = true;
				s.serial++;
			}
	}
	/// A file chosen by the player (the menu, a drop): refused = the table of before stays.
	void askFile(int s, const std::string& path, int cycle = CY_AUTO) {
		std::lock_guard<std::mutex> lock(mu_);
		if (s < 0 || s >= kSlots || path.empty())
			return;
		slot_[s].want = {path, clampCycle(cycle)};
		slot_[s].restore = false;
		slot_[s].serial++;
	}
	/// The file asked last in slot `s`, cut another way.
	void askCycle(int s, int cycle) {
		std::lock_guard<std::mutex> lock(mu_);
		cycleLocked(s, cycle);
	}
	void askClear(int s) {
		std::lock_guard<std::mutex> lock(mu_);
		clearLocked(s);
	}
	/// A patch (a set, a sound of the bank): slot `s` is this file ("" = empty).
	/// The same file cut the same way: nothing moves.
	void restore(int s, const std::string& path, int cycle) {
		std::lock_guard<std::mutex> lock(mu_);
		if (s >= 0 && s < kSlots)
			restoreLocked(s, path, clampCycle(cycle));
	}
	/// A sound of the bank: the slot that holds this file, or an empty one it
	/// goes to; -1 = none free.
	int placeFor(const std::string& path, int cycle) {
		std::lock_guard<std::mutex> lock(mu_);
		cycle = clampCycle(cycle);
		for (int s = 0; s < kSlots; s++)
			if (slot_[s].kept.path == path && slot_[s].kept.cycle == cycle && slot_[s].want.path == path)
				return s;
		for (int s = 0; s < kSlots; s++)
			if (slot_[s].kept.path.empty() && slot_[s].want.path.empty()) {
				restoreLocked(s, path, cycle);
				return s;
			}
		return -1;
	}
	/// What the patch saves of slot `s`; false = empty.
	bool saved(int s, std::string& path, int& cycle) const {
		std::lock_guard<std::mutex> lock(mu_);
		if (s < 0 || s >= kSlots || slot_[s].kept.path.empty())
			return false;
		path = slot_[s].kept.path;
		cycle = slot_[s].kept.cycle;
		return true;
	}
	/// "USER 1  Growl  64 x 2048", "USER 2  (missing) Vox", "USER 3  --".
	std::string label(int s) const {
		std::lock_guard<std::mutex> lock(mu_);
		if (s < 0 || s >= kSlots)
			return std::string();
		const Slot& k = slot_[s];
		std::string t = "USER " + std::to_string(s + 1) + "  ";
		if (k.kept.path.empty())
			return t + "--";
		t += (k.missing ? "(missing) " : "") + stemOf(k.kept.path);
		if (!k.missing)
			t += "  " + std::to_string(k.frames) + " x " + std::to_string(k.size);
		return t;
	}
	/// Saving the patch: each file as it was read, into `dir` (nothing to
	/// write: `dir` may be ""); the copies nothing names any more go.
	void save(const std::string& dir) {
		namespace fs = std::filesystem;
		if (dir.empty())
			return;
		try {
			const fs::path d = fs::u8path(dir);
			std::vector<std::string> names;
			std::error_code ec;
			for (int s = 0; s < kSlots; s++) {
				Kept k;
				std::shared_ptr<const std::vector<uint8_t>> bytes;
				{
					std::lock_guard<std::mutex> lock(mu_);
					k = slot_[s].kept;
					bytes = slot_[s].bytes;
				}
				if (k.path.empty())
					continue;
				names.push_back(storedName(k.path));
				if (!bytes || std::count(names.begin(), names.end(), names.back()) > 1)
					continue;  // missing: the copy there (if any) stays
				const fs::path to = d / fs::u8path(names.back());
				std::vector<uint8_t> there;
				if (readBytes(to.u8string(), there) == W_OK && there == *bytes)
					continue;
				fs::path tmp = to;
				tmp += ".tmp";
				bool ok = false;
				{
					std::ofstream f(tmp, std::ios::binary);
					f.write(reinterpret_cast<const char*>(bytes->data()), static_cast<std::streamsize>(bytes->size()));
					f.flush();
					ok = static_cast<bool>(f);
				}
				if (ok)
					fs::rename(tmp, to, ec);
				if (!ok || ec)
					fs::remove(tmp, ec);
			}
			ec.clear();
			for (fs::directory_iterator it(d, ec), end; !ec && it != end; it.increment(ec)) {
				const std::string n = it->path().filename().u8string();
				std::error_code e2;
				if (n.rfind("wt_", 0) == 0 && std::find(names.begin(), names.end(), n) == names.end())
					fs::remove(it->path(), e2);
			}
		}
		catch (...) {
		}
	}
	/// The first slot nothing was asked for, -1 = none.
	int firstEmpty() const {
		std::lock_guard<std::mutex> lock(mu_);
		for (int s = 0; s < kSlots; s++)
			if (slot_[s].kept.path.empty() && slot_[s].want.path.empty())
				return s;
		return -1;
	}
	/// The CYCLE of slot `s` as asked last.
	int cycleOf(int s) const {
		std::lock_guard<std::mutex> lock(mu_);
		return s >= 0 && s < kSlots ? slot_[s].want.cycle : static_cast<int>(CY_AUTO);
	}
	bool anything() const {
		std::lock_guard<std::mutex> lock(mu_);
		for (const Slot& s : slot_)
			if (!s.kept.path.empty())
				return true;
		return false;
	}

	// --- the worker (one thread) --------------------------------------------------------------
	/// The questions of the Push, the files asked, the tables handed back.
	/// True: it did something. Never an exception.
	bool service() {
		bool did = false;
		try {
			if (before)
				before(beforeCtx);  // (lot2012 atelier4) onde::SentShelf: ATELIER's tables asked here
			did = serviceOrThrow();
		}
		catch (...) {
		}
		return did;
	}

private:
	struct Kept {
		std::string path;
		int cycle = CY_AUTO;
		bool operator==(const Kept& o) const { return path == o.path && cycle == o.cycle; }
	};
	struct Slot {
		Kept kept;  // what plays (or is missing): what the patch saves
		Kept want;  // asked last: where a turn goes on from, what CYCLE cuts
		bool restore = false;  // asked by a patch: nothing found = an empty slot that keeps its name
		bool missing = false;
		uint32_t serial = 0, done = 0;
		int frames = 0, size = 0;
		std::shared_ptr<const std::vector<uint8_t>> bytes;  // the file, for the patch's storage
	};
	// Audio.
	Table* now_[kSlots] = {};
	Table* dying_[kSlots] = {};
	int look_ = 0;
	// Between.
	std::atomic<Table*> ready_[kSlots] = {};
	std::atomic<Table*> spent_[kSlots] = {};
	// The others.
	mutable std::mutex mu_;
	Slot slot_[kSlots];
	std::string folder_, store_;
	std::string factory_;  // (lot 0812C genre) res/wavetables
	std::vector<std::string> files_;  // the worker's
	bool scanned_ = false;

	static int clampCycle(int c) { return c < 0 || c >= CY_COUNT ? static_cast<int>(CY_AUTO) : c; }
	static void makeFolder(const std::string& f) {
		if (f.empty())
			return;
		try {
			std::error_code ec;
			std::filesystem::create_directories(std::filesystem::u8path(f), ec);
		}
		catch (...) {
		}
	}
	void cycleLocked(int s, int cycle) {
		if (s < 0 || s >= kSlots || slot_[s].want.path.empty())
			return;
		slot_[s].want.cycle = clampCycle(cycle);
		slot_[s].restore = false;
		slot_[s].serial++;
	}
	void clearLocked(int s) {
		if (s < 0 || s >= kSlots)
			return;
		slot_[s].want = Kept();
		slot_[s].restore = true;
		slot_[s].serial++;
	}
	void restoreLocked(int s, const std::string& path, int cycle) {
		Slot& k = slot_[s];
		const Kept to{path, path.empty() ? static_cast<int>(CY_AUTO) : cycle};
		const bool still = k.serial == k.done;
		if (still && !k.missing && k.kept == to) {
			k.want = to;
			return;
		}
		k.want = to;
		k.restore = true;
		k.serial++;
		// (What is saved now is what was asked, loaded yet or not.)
		k.kept = to;
		k.bytes.reset();
		k.missing = !path.empty();
		cycleShown[s].store(to.cycle, std::memory_order_relaxed);
	}
	void tell(int s, int why, const std::string& name, int frames = 0) {
		News n;
		n.slot = s;
		n.why = why;
		n.frames = frames;
		std::snprintf(n.name, sizeof(n.name), "%s", name.c_str());
		news.push(n);
	}
	void publish(int s, std::unique_ptr<Table> t) { delete ready_[s].exchange(t.release(), std::memory_order_acq_rel); }

	bool serviceOrThrow() {
		bool did = false;
		for (int s = 0; s < kSlots; s++)
			if (Table* t = spent_[s].exchange(nullptr, std::memory_order_acq_rel)) {
				delete t;
				did = true;
			}
		// The Push: turns of one slot added up.
		int turn[kSlots] = {};
		Ask a;
		while (asks.pop(a)) {
			did = true;
			const int s = a.slot;
			if (a.op == AK_SCAN) {
				scan();
				continue;
			}
			if (s < 0 || s >= kSlots)
				continue;
			if (a.op == AK_TURN)
				turn[s] += a.v;
			else if (a.op == AK_CYCLE)
				askCycle(s, a.v);
			else {
				turn[s] = 0;
				askClear(s);
			}
		}
		for (int s = 0; s < kSlots; s++)
			if (turn[s])
				turnFile(s, turn[s]);
		for (int s = 0; s < kSlots; s++)
			did |= serve(s);
		return did;
	}
	void scan() {
		std::string f = folder();
		files_ = f.empty() ? std::vector<std::string>() : listFolder(f);
		for (const std::string& x : factoryFiles())  // (lot 0812C genre) then the plugin's
			files_.push_back(x);
		scanned_ = true;
	}
	void turnFile(int s, int by) {
		if (!scanned_ || files_.empty())
			scan();
		if (files_.empty()) {
			tell(s, W_NO_FILES, "");
			return;
		}
		std::string from;
		{
			std::lock_guard<std::mutex> lock(mu_);
			from = slot_[s].want.path;
		}
		const int n = static_cast<int>(files_.size());
		const auto it = std::find(files_.begin(), files_.end(), from);
		int at = it == files_.end() ? (by > 0 ? by - 1 : n + by) : static_cast<int>(it - files_.begin()) + by;
		at = at < 0 ? 0 : (at >= n ? n - 1 : at);
		if (files_[static_cast<size_t>(at)] != from)
			askFile(s, files_[static_cast<size_t>(at)]);
	}
	/// Slot `s`: what was asked last, read and built with nothing locked.
	bool serve(int s) {
		Kept want;
		bool restore;
		uint32_t serial;
		std::string store;
		{
			std::lock_guard<std::mutex> lock(mu_);
			Slot& k = slot_[s];
			if (k.serial == k.done)
				return false;
			want = k.want;
			restore = k.restore;
			serial = k.serial;
			store = store_;
		}
		loading[s].store(true, std::memory_order_relaxed);
		auto t = std::make_unique<Table>();
		t->byPatch = restore;
		auto bytes = std::make_shared<std::vector<uint8_t>>();
		Why why = W_OK;
		size_t samples = 0;
		if (!want.path.empty()) {
			const std::string stem = stemOf(want.path);
			std::snprintf(t->name, sizeof(t->name), "%s", stem.c_str());
			try {
				why = W_MISSING;
				if (restore && !store.empty())
					why = readBytes((std::filesystem::u8path(store) / std::filesystem::u8path(storedName(want.path))).u8string(), *bytes);
				if (why != W_OK)
					why = readBytes(want.path, *bytes);
				Audio au;
				if (why == W_OK)
					why = parse(bytes->data(), bytes->size(), au);
				samples = au.x.size();
				int size = 0, count = 0, rest = 0;
				if (why == W_OK)
					why = cut(samples, au.clm, want.cycle, size, count, rest);
				if (why == W_OK) {
					why = build(au.x, size, count, *t);
					t->rest = rest;
					t->clm = want.cycle == CY_AUTO && au.clm == size;
					t->stereo = au.stereo;
				}
			}
			catch (const std::bad_alloc&) {
				why = W_MEMORY;
			}
			catch (...) {
				why = W_BROKEN;
			}
		}
		const bool ok = why == W_OK;
		if (!ok) {
			t->frames = 0;
			t->data = std::vector<float>();
		}
		bool last;
		{
			std::lock_guard<std::mutex> lock(mu_);
			Slot& k = slot_[s];
			last = k.serial == serial;  // a newer one: this one is nothing
			if (last) {
				k.done = serial;
				if (ok || restore) {
					k.kept = want;
					k.missing = !ok;
					k.frames = t->frames;
					k.size = t->size;
					k.bytes = ok && !want.path.empty() ? std::shared_ptr<const std::vector<uint8_t>>(bytes) : nullptr;
					cycleShown[s].store(want.cycle, std::memory_order_relaxed);
				}
			}
		}
		if (last) {
			const std::string name = t->name;
			if (ok || restore)
				publish(s, std::move(t));
			if (!ok)
				tell(s, why, name, static_cast<int>(std::min<size_t>(samples, 100000000)));
			loading[s].store(false, std::memory_order_relaxed);
		}
		return true;
	}
};

/// The thread of every shelf (a look every 10 ms), as core::FreezeWorker:
/// started by the first add(), stopped by the last remove() (never the audio
/// thread). remove() waits for the file being read.
struct Worker {
	static Worker& get() {
		static Worker w;
		return w;
	}
	void add(Shelf* f) {
		std::lock_guard<std::mutex> lock(mu_);
		if (std::find(list_.begin(), list_.end(), f) != list_.end())
			return;
		list_.push_back(f);
		if (!thread_.joinable()) {
			stop_ = false;
			thread_ = std::thread([this] { run(); });
		}
	}
	void remove(Shelf* f) {
		std::thread done;
		{
			std::lock_guard<std::mutex> lock(mu_);
			list_.erase(std::remove(list_.begin(), list_.end(), f), list_.end());
			if (list_.empty() && thread_.joinable()) {
				stop_ = true;
				done = std::move(thread_);
			}
		}
		if (done.joinable())
			done.join();
	}
	~Worker() {
		std::thread done;
		{
			std::lock_guard<std::mutex> lock(mu_);
			list_.clear();
			stop_ = true;
			done = std::move(thread_);
		}
		if (done.joinable())
			done.join();
	}

private:
	std::mutex mu_;
	std::vector<Shelf*> list_;
	std::thread thread_;
	bool stop_ = false;
	void run() {
		for (;;) {
			{
				std::lock_guard<std::mutex> lock(mu_);
				if (stop_)
					return;
				for (Shelf* f : list_)
					f->service();
			}
			std::this_thread::sleep_for(std::chrono::milliseconds(10));
		}
	}
};

}  // namespace neurotable
