#pragma once
// ÉPINE (lot 16): files from the disk on the pads (WAV, AIFF, MP3, FLAC... what the module's
// decoder reads). Pure C++17: the module gives the decoder and the folders.
//
// A pad's family is SAMPLE and its slot is 8 + a place here (the eight of before stay the takes
// of the other machines, Sampler.hpp). A place holds a path; several pads may play it. One
// thread of its own reads the disk, finds the first sound, the hits and the note, and hands the
// whole over by a pointer: the audio thread only ever follows one that is ready. What it takes
// back is freed five seconds later. The patch keeps the paths, not the sounds.
#include "../graine/PitchMap.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace epine {

constexpr int kFiles = 240;  // a pad's slot is a byte, eight of them the takes'
constexpr float kFileMaxSec = 60.f;  // of a file: its first minute
constexpr int kHitsMax = 64;

/// A set of places.
struct Places {
	static constexpr int kWords = (kFiles + 63) / 64;
	uint64_t w[kWords] = {};
	void add(int i) { w[i >> 6] |= uint64_t(1) << (i & 63); }
	void add(const Places& o) {
		for (int i = 0; i < kWords; i++)
			w[i] |= o.w[i];
	}
	bool has(int i) const { return (w[i >> 6] >> (i & 63)) & 1u; }
	int count() const {
		int n = 0;
		for (uint64_t x : w)
			for (; x; x &= x - 1)
				n++;
		return n;
	}
};

struct FileTake {
	std::string path;
	int frames = 0, head = 0;   // head: the first sound
	double rate = 48000.0;
	float scale = 1.f / 32768.f;  // what a step of the 16 bits is in the file: a decoder that lifts a quiet one says it here
	float volt = 1.f / 2000.f;  // a step of the 16 bits: the loudest place at 5 V
	std::vector<int16_t> lr;    // interleaved
	int hit[kHitsMax] = {};     // where something starts, frames
	int hits = 0;
	pitchmap::Map map;

	int16_t at(int i, int c) const { return i < 0 || i >= frames ? 0 : lr[2 * static_cast<size_t>(i) + static_cast<size_t>(c)]; }
	double mono(double p) const {
		const int i = static_cast<int>(p);
		return 0.5 * (at(i, 0) + at(i, 1));
	}
	/// Four points (Hermite), in steps of the 16 bits.
	void read(double pos, float& l, float& r) const {
		const int i = static_cast<int>(std::floor(pos));
		const float t = static_cast<float>(pos - i);
		float* const out[2] = {&l, &r};
		for (int c = 0; c < 2; c++) {
			const float y0 = at(i - 1, c), y1 = at(i, c), y2 = at(i + 1, c), y3 = at(i + 2, c);
			const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
			*out[c] = ((c3 * t + c2) * t + c1) * t + y1;
		}
	}
	/// Once decoded: its loudest place, its first sound, its hits, its note.
	void look(const std::atomic<bool>* stop = nullptr) {
		int peak = 1;
		for (int16_t v : lr)
			peak = std::max(peak, std::abs(static_cast<int>(v)));
		volt = std::min(5.f / static_cast<float>(peak), 5.f / 2000.f * 32768.f * scale);  // 24 dB at most: a silence stays one
		head = 0;
		for (int i = 0; i < frames; i++)
			if (std::abs(static_cast<int>(at(i, 0))) * 100 > peak || std::abs(static_cast<int>(at(i, 1))) * 100 > peak) {
				head = std::max(0, i - static_cast<int>(0.002 * rate));
				break;
			}
		// A hit: 3 ms far louder than the 50 ms before them.
		const int w = std::max(8, static_cast<int>(0.003 * rate)), apart = static_cast<int>(0.07 * rate);
		float slow = 0.f;
		int last = -apart;
		hits = 0;
		for (int i = head; i + w <= frames && hits < kHitsMax; i += w) {
			float top = 0.f;
			for (int j = i; j < i + w; j++)
				top = std::max(top, static_cast<float>(std::max(std::abs(static_cast<int>(at(j, 0))), std::abs(static_cast<int>(at(j, 1))))));
			if (top > 0.05f * static_cast<float>(peak) && top > 1.8f * slow + 0.02f * static_cast<float>(peak) && i - last >= apart) {
				hit[hits++] = std::max(head, i - w / 2);
				last = i;
			}
			slow += (top - slow) * (top > slow ? 0.25f : 0.06f);
		}
		pitchmap::build([this](double p) { return mono(p); }, frames, rate, map, stop);
	}
};

/// The folders found under the roots, for the Push's page.
struct Shelf {
	struct Folder {
		char name[24] = {};
		std::vector<std::string> path;
#ifdef PUSHRACK_APP
		std::string title;  // the full folder name for the page
#endif
	};
	std::vector<Folder> folder;
};
/// Letters the Push has.
inline void plainName(const std::string& path, char* out, size_t size) {
	size_t a = path.find_last_of("/\\"), b = path.find_last_of('.');
	a = a == std::string::npos ? 0 : a + 1;
	b = b == std::string::npos || b <= a ? path.size() : b;
	size_t n = 0;
	for (size_t i = a; i < b && n + 1 < size; i++) {
		const unsigned char c = static_cast<unsigned char>(path[i]);
		if (c >= 32 && c < 127)
			out[n++] = static_cast<char>(c);
		else if (c >= 0xC0)
			out[n++] = '_';
	}
	out[n] = 0;
}

struct Files {
	enum State : uint8_t { EMPTY, WAITS, READY, LOST };
	/// The module's: the file into `t` (frames, rate, scale, lr), false: `why`. `stop`: given up, the module goes.
	using Decode = bool (*)(const std::string& path, float rate, FileTake& t, std::string& why, const std::atomic<bool>& stop);
	Decode decode = nullptr;
	bool (*readable)(const std::string& path) = nullptr;
	std::vector<std::string> roots;  // before start()
	std::atomic<float> rate{48000.f};

	// Read by the audio thread.
	std::atomic<const FileTake*> live[kFiles] = {};
	std::atomic<uint8_t> state[kFiles] = {};
	char label[kFiles][24] = {};     // written before `state` says WAITS
	std::atomic<const Shelf*> shelf{nullptr};
	std::atomic<bool> scanWanted{false};
	/// The surface says it: the places a pad of the session plays (they stay in memory); those the
	/// states of Undo hold too (they keep their file, read again if it comes back).
	void holds(const Places& plays, const Places& keeps) {
		for (int i = 0; i < Places::kWords; i++) {
			kept[i].store(keeps.w[i], std::memory_order_release);
			used[i].store(plays.w[i], std::memory_order_release);
		}
	}
	/// A file asked for a pad: from the Push by its place on a shelf; the answer to it.
	struct Pick {
		const Shelf* from = nullptr;
		int16_t folder = 0, file = 0;
		int8_t pad = 0;
	};
	struct Answer {
		int8_t pad = 0;
		int16_t place = -1;  // -1: no room, or it cannot be read
		bool play = false;
		uint32_t drop = 0;  // the files that came together: one Undo
	};
	template <class T, int N>
	struct Line {  // one writes, one reads
		T item[N];
		std::atomic<uint32_t> w{0}, r{0};
		bool push(const T& t) {
			const uint32_t a = w.load(std::memory_order_relaxed);
			if (a - r.load(std::memory_order_acquire) >= N)
				return false;
			item[a % N] = t;
			w.store(a + 1, std::memory_order_release);
			return true;
		}
		bool pop(T& t) {
			const uint32_t a = r.load(std::memory_order_relaxed);
			if (a == w.load(std::memory_order_acquire))
				return false;
			t = item[a % N];
			r.store(a + 1, std::memory_order_release);
			return true;
		}
	};
	Line<Pick, 64> picks;
	Line<Answer, 128> answers;

	// --- the notes of the takes (STRETCH reads by their periods): the window hands a copy of one
	static constexpr int kTakes = 8;
	struct TakeNote {
		uint32_t stamp = 0;
		pitchmap::Map map;
	};
	std::atomic<const TakeNote*> note[kTakes] = {};
	const pitchmap::Map* takeMap(int slot, uint32_t stamp) const {
		const TakeNote* n = slot >= 0 && slot < kTakes ? note[slot].load(std::memory_order_acquire) : nullptr;
		return n && n->stamp == stamp ? &n->map : nullptr;
	}
	struct TakeJob {
		int slot = 0;
		uint32_t stamp = 0;
		double rate = 48000.0;
		std::vector<int16_t> mono;
	};
	std::deque<TakeJob> takeJobs;  // under `mutex`
	void takeLook(TakeJob&& j) {
		std::lock_guard<std::mutex> lock(mutex);
		takeJobs.push_back(std::move(j));
	}

	const FileTake* at(int place) const { return place < 0 || place >= kFiles ? nullptr : live[place].load(std::memory_order_acquire); }

	// --- the window's thread, the patch ------------------------------------------------------
	std::mutex mutex;
	std::string path[kFiles];        // what the patch keeps (under `mutex`)
	double born[kFiles] = {};
	struct Wish {
		std::string path;
		int pad = -1;
		bool play = false;
		uint32_t drop = 0;
	};
	uint32_t drops = 0;              // the window's: one more at each drop
	std::deque<Wish> wishes;
	std::deque<int> todo;
	std::string said;                // the last file that could not be read, and why

	/// The file for a pad: it comes when it is read. `drop`: the same for those that came together (0: alone).
	void wish(const std::string& p, int pad, bool play, uint32_t drop = 0) {
		std::lock_guard<std::mutex> lock(mutex);
		wishes.push_back({p, pad, play, drop});
	}
	/// A place for `p` (the one that has it, a free one, else the oldest no pad and no Undo has); -1: none.
	int placeOf(const std::string& p) {
		std::lock_guard<std::mutex> lock(mutex);
		return placeHeld(p);
	}
	std::string pathOf(int place) {
		std::lock_guard<std::mutex> lock(mutex);
		return place >= 0 && place < kFiles ? path[place] : std::string();
	}
	/// Another patch: these files and no other; one that is there already stays as it is.
	void only(const std::string (&want)[kFiles]) {
		std::lock_guard<std::mutex> lock(mutex);
		wishes.clear();
		todo.clear();
		for (int i = 0; i < kFiles; i++) {
			if (!want[i].empty() && want[i] == path[i] && state[i].load() == READY)
				continue;
			state[i].store(EMPTY, std::memory_order_release);
			retire(live[i].exchange(nullptr, std::memory_order_acq_rel));
			path[i].clear();
			if (!want[i].empty())
				put(i, want[i]);
		}
	}
	/// A line for the panel: taken once.
	void tell(const std::string& what) {
		std::lock_guard<std::mutex> lock(mutex);
		said = what;
	}
	std::string told() {
		std::lock_guard<std::mutex> lock(mutex);
		std::string s;
		s.swap(said);
		return s;
	}
	/// Everything read (or lost). The tests wait on it.
	bool idle() {
		std::lock_guard<std::mutex> lock(mutex);
		return wishes.empty() && todo.empty() && !busy;
	}
	void start() {
		if (!worker.joinable())
			worker = std::thread([this]() { run(); });
	}
	~Files() {
		quit.store(true);
		if (worker.joinable())
			worker.join();
		for (auto& p : live)
			delete p.load();
		for (auto& p : note)
			delete p.load();
		delete shelf.load();
	}

private:
	std::thread worker;
	std::atomic<bool> quit{false};
	bool busy = false;
	std::atomic<uint64_t> used[Places::kWords] = {}, kept[Places::kWords] = {};
	static Places places(const std::atomic<uint64_t> (&from)[Places::kWords]) {
		Places p;
		for (int i = 0; i < Places::kWords; i++)
			p.w[i] = from[i].load(std::memory_order_acquire);
		return p;
	}
	std::vector<std::pair<double, std::unique_ptr<const FileTake>>> old;
	std::vector<std::pair<double, std::unique_ptr<const Shelf>>> oldShelves;
	std::vector<std::pair<double, std::unique_ptr<const TakeNote>>> oldNotes;

	static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
	void retire(const FileTake* t) {
		if (t)
			old.emplace_back(now(), std::unique_ptr<const FileTake>(t));
	}
	void put(int i, const std::string& p) {
		path[i] = p;
		born[i] = now();
		plainName(p, label[i], sizeof(label[i]));
		state[i].store(WAITS, std::memory_order_release);
		todo.push_back(i);
	}
	int placeHeld(const std::string& p) {
		for (int i = 0; i < kFiles; i++)
			if (path[i] == p) {
				born[i] = now();
				if (state[i].load() == LOST || state[i].load() == EMPTY)  // it may be back; it was put aside
					put(i, p);
				return i;
			}
		for (int i = 0; i < kFiles; i++)
			if (path[i].empty()) {
				put(i, p);
				return i;
			}
		const Places u = places(kept);
		int best = -1;
		for (int i = 0; i < kFiles; i++)
			if (!u.has(i) && now() - born[i] > 2.0 && (best < 0 || born[i] < born[best]))
				best = i;
		if (best >= 0)
			put(best, p);
		return best;
	}
	/// The files listened to and left: 96 MB of them stay, the oldest go (their path stays: an Undo
	/// that brings one back on its pad has it read again).
	void tidy() {
		static constexpr size_t kSpare = 96u << 20;
		const Places u = places(used);
		size_t spare = 0;
		int oldest = -1;
		for (int i = 0; i < kFiles; i++) {
			if (path[i].empty())
				continue;
			const uint8_t s = state[i].load(std::memory_order_acquire);
			if (u.has(i)) {
				if (s == EMPTY) {
					state[i].store(WAITS, std::memory_order_release);
					todo.push_back(i);
				}
			}
			else if (s == READY && now() - born[i] > 5.0) {
				spare += live[i].load()->lr.size() * sizeof(int16_t);
				if (oldest < 0 || born[i] < born[oldest])
					oldest = i;
			}
		}
		if (spare > kSpare) {
			state[oldest].store(EMPTY, std::memory_order_release);
			retire(live[oldest].exchange(nullptr, std::memory_order_acq_rel));
		}
	}
	void run() {
		while (!quit.load(std::memory_order_acquire)) {
			try {
				if (!turn())
					std::this_thread::sleep_for(std::chrono::milliseconds(30));
			}
			catch (const std::exception& e) {  // no memory left, a folder that vanished: the sound goes on
				std::lock_guard<std::mutex> lock(mutex);
				said = e.what();
				busy = false;
			}
		}
	}
	/// One thing done. False: nothing to do.
	bool turn() {
		if (scanWanted.exchange(false, std::memory_order_acq_rel))
			scan();
		Pick p, last;
		bool any = false;
		while (picks.pop(p))  // turned fast: only where the hand stops
			last = p, any = true;
		if (any && last.from == shelf.load() && last.folder >= 0 && last.folder < static_cast<int>(last.from->folder.size())) {
			const Shelf::Folder& f = last.from->folder[static_cast<size_t>(last.folder)];
			if (last.file >= 0 && last.file < static_cast<int>(f.path.size()))
				wish(f.path[static_cast<size_t>(last.file)], last.pad, true);
		}
		TakeJob job;
		{
			std::lock_guard<std::mutex> lock(mutex);
			while (!oldNotes.empty() && now() - oldNotes.front().first > 5.0)
				oldNotes.erase(oldNotes.begin());
			if (!takeJobs.empty()) {
				job = std::move(takeJobs.front());
				takeJobs.pop_front();
			}
		}
		if (!job.mono.empty()) {
			std::unique_ptr<TakeNote> n(new TakeNote);
			n->stamp = job.stamp;
			pitchmap::build([&job](double p) { const size_t i = static_cast<size_t>(p); return p >= 0.0 && i < job.mono.size() ? static_cast<double>(job.mono[i]) : 0.0; },
			                static_cast<int>(job.mono.size()), job.rate, n->map);
			if (const TakeNote* was = note[job.slot].exchange(n.release(), std::memory_order_acq_rel)) {
				std::lock_guard<std::mutex> lock(mutex);
				oldNotes.emplace_back(now(), std::unique_ptr<const TakeNote>(was));
			}
			return true;
		}
		int place = -1;
		Wish w;
		std::string file;
		{
			std::lock_guard<std::mutex> lock(mutex);
			const double t = now();
			while (!old.empty() && t - old.front().first > 5.0)
				old.erase(old.begin());
			while (!oldShelves.empty() && t - oldShelves.front().first > 5.0)
				oldShelves.erase(oldShelves.begin());
			if (!wishes.empty()) {
				w = wishes.front();
				wishes.pop_front();
				place = placeHeld(w.path);
				if (place < 0)
					said = "no place left: " + std::to_string(kFiles) + " files are in the session already";
				else
					for (size_t i = 0; i < todo.size(); i++)
						if (todo[i] == place) {
							todo.erase(todo.begin() + static_cast<std::ptrdiff_t>(i));
							break;
						}
			}
			else if (!todo.empty()) {
				place = todo.front();
				todo.pop_front();
			}
			else {
				tidy();
				return any;
			}
			if (place >= 0)
				file = path[place];
			busy = true;
		}
		bool ok = place >= 0;
		if (ok && state[place].load() != READY)
			ok = readFile(place, file);
		if (w.pad >= 0)
			answers.push({static_cast<int8_t>(w.pad), static_cast<int16_t>(ok ? place : -1), w.play, w.drop});
		std::lock_guard<std::mutex> lock(mutex);
		busy = false;
		return true;
	}
	bool readFile(int place, const std::string& file) {
		std::unique_ptr<FileTake> t(new FileTake);
		std::string why = "no decoder";
		const float r = rate.load();
		t->path = file;
		bool ok = decode && decode(file, r, *t, why, quit);
		if (ok) {
			const size_t most = static_cast<size_t>(kFileMaxSec * static_cast<float>(t->rate));
			if (static_cast<size_t>(t->frames) > most) {
				t->frames = static_cast<int>(most);
				t->lr.resize(2 * most);
				t->lr.shrink_to_fit();
			}
			ok = t->frames > 16;
			if (ok)
				t->look(&quit);
			else
				why = "empty";
		}
		std::lock_guard<std::mutex> lock(mutex);
		if (path[place] != file)
			return false;  // the place went to another meanwhile
		if (!ok) {
			state[place].store(LOST, std::memory_order_release);
			said = std::string(label[place]) + ": " + why;
			return false;
		}
		retire(live[place].exchange(t.release(), std::memory_order_acq_rel));
		state[place].store(READY, std::memory_order_release);
		return true;
	}
	void scan() {
		namespace fs = std::filesystem;
		std::unique_ptr<Shelf> s(new Shelf);
		int all = 0;
		for (const std::string& root : roots) {
			std::vector<std::pair<fs::path, int>> open = {{fs::u8path(root), 0}};
			while (!open.empty() && s->folder.size() < 512 && all < 30000 && !quit.load()) {
				const auto here = open.back();
				open.pop_back();
				std::error_code e;
				std::vector<fs::path> below;
				Shelf::Folder f;
				for (fs::directory_iterator it(here.first, fs::directory_options::skip_permission_denied, e), end; !e && it != end; it.increment(e)) {
					std::error_code e2;
					if (it->is_directory(e2)) {
						if (here.second < 5)
							below.push_back(it->path());
					}
					else if (readable && readable(it->path().u8string()))
						f.path.push_back(it->path().u8string());
				}
				std::sort(below.rbegin(), below.rend());
				for (const fs::path& b : below)
					open.push_back({b, here.second + 1});
				if (f.path.empty())
					continue;
				std::sort(f.path.begin(), f.path.end());
				all += static_cast<int>(f.path.size());
				plainName(here.first.filename().u8string() + ".", f.name, sizeof(f.name));
#ifdef PUSHRACK_APP
				f.title = here.first.filename().u8string();
#endif
				s->folder.push_back(std::move(f));
			}
		}
		const Shelf* was = shelf.exchange(s.release(), std::memory_order_acq_rel);
		if (was) {
			std::lock_guard<std::mutex> lock(mutex);
			oldShelves.emplace_back(now(), std::unique_ptr<const Shelf>(was));
		}
	}
};

}  // namespace epine
