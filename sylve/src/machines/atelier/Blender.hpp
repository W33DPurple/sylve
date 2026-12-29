#pragma once
// (1.4) BLEND, ATELIER's page where two sounds become one (core/Blend.hpp says how). Two places: A, whose wave leads
// (a kick), and B, melted into it. In a place: the sound ATELIER plays, one of three kicks, a file, or what the rack
// plays (TAKE: the next sound of the master). What comes out: heard at once; a wavetable in USER 1-8, for ATELIER and,
// by SEND, for every machine that plays ONDE; the whole sound, with the fall of its pitch and its loudness; a WAV,
// for FORET's tracks and GRAINE.
//
// Threads: the worker's (Atelier::service), but listen(), hear() and play(), the audio thread's. What is heard goes
// from one to the other by a pointer, and comes back the same way to be freed.
#include "../../core/Blend.hpp"
#include "../brume/arbhar/Wav.hpp"
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace atelier {

enum BlendPick { BP_SOUND, BP_KICK, BP_KICK_LONG, BP_KICK_808, BP_FILES };  // then the files of the list
constexpr const char* kBlendPicks[BP_FILES] = {"SOUND", "KICK", "KICK LNG", "KICK 808"};
enum BlendKnob { BK_A, BK_B, BK_BLEND, BK_LOCK, BK_SHAPE, BK_SPLIT, BK_ROOM, BK_PITCH, kBlendKnobs };
constexpr const char* kBlendNames[kBlendKnobs] = {"A leads", "B melts", "Blend", "Lock", "Shape", "Split", "Room", "B Pitch"};
constexpr float kBlendDef[kBlendKnobs] = {BP_KICK, BP_SOUND, 0.5f, 1.f, 1.f, 0.439f, 0.7f, 0.f};
enum BlendHear { BH_A, BH_B, BH_BLEND };
enum BlendOp : uint8_t { BO_KNOB, BO_PICK, BO_FILE, BO_SWAP, BO_DICE, BO_TABLE, BO_SOUND, BO_WAV, BO_TAKEN, BO_OPEN };

inline float blendSplitHz(float x) { return 40.f * std::pow(10.f, std::max(0.f, std::min(1.f, x))); }
inline void blendText(int knob, float x, char* out, size_t n) {
	const int pc = static_cast<int>(std::lround(x * 100.f));
	switch (knob) {
		case BK_BLEND: std::snprintf(out, n, "%d A %d B", 100 - pc, pc); break;
		case BK_SPLIT: std::snprintf(out, n, "%.0f Hz", static_cast<double>(blendSplitHz(x))); break;
		case BK_PITCH: std::snprintf(out, n, "%+d st", static_cast<int>(std::lround(x))); break;
		default: std::snprintf(out, n, "%d %%", pc); break;
	}
}

/// Three kicks to begin with, so that B has something to melt into.
inline core::blend::Sound blendKick(int which, double sr) {
	struct K { double hz, up, fall, len, tail, click, dirt; };
	static const K k[3] = {{49.0, 330.0, 42.0, 0.26, 2.2, 0.22, 1.6}, {46.0, 210.0, 26.0, 0.55, 1.4, 0.14, 1.3}, {43.0, 70.0, 30.0, 1.1, 1.1, 0.05, 1.0}};
	const K& q = k[which < 0 || which > 2 ? 0 : which];
	core::blend::Sound s;
	s.rate = sr;
	s.l.resize(static_cast<size_t>(q.len * sr));
	double turn = 0.0;
	for (size_t i = 0; i < s.l.size(); i++) {
		const double t = i / sr, left = 1.0 - t / q.len;
		turn += (q.hz + q.up * std::exp(-t * q.fall)) / sr;
		const double v = std::sin(core::blend::kTwoPi * turn) * std::pow(left, q.tail) * std::min(1.0, t * 2500.0);
		s.l[i] = static_cast<float>(0.9 * std::tanh(q.dirt * v) / std::tanh(q.dirt) + q.click * std::sin(core::blend::kTwoPi * 3100.0 * t) * std::exp(-t * 700.0));
	}
	return s;
}

struct Blender {
	using Sound = core::blend::Sound;
	static constexpr float kMostSeconds = 4.f, kTakeSeconds = 2.5f;

	// --- the worker's, under `bench`
	struct Place {
		int pick = BP_KICK;  // BP_FILES: `path`
		std::string path;
		std::shared_ptr<const Sound> sound;  // null: to be read
		std::string name() const { return pick < BP_FILES ? kBlendPicks[pick] : stem(path); }
	};
	Place place[2];
	float knob[kBlendKnobs];
	std::vector<std::string> files;
	bool listed = false, open = false;
	uint32_t asked = 1, made = 0;  // one more at each change; the one the result is of
	int hearNext = -1;             // BlendHear, once it is made
	uint32_t soundKey = 0;         // of the sound of ATELIER that was rendered
	std::shared_ptr<const core::blend::Result> result;
	std::string trouble;
	std::vector<std::string> roots;  // the folders of the files, the renders' first
	/// A file read whole at `rate`. The module's (WAV, AIFF, MP3, FLAC...); without it, WAV alone.
	std::function<bool(const std::string&, float, Sound&, std::string&)> read;
	int wavN = 0;

	// --- what the surface shows, from any thread: whole words, never waited for
	std::atomic<float> shown[kBlendKnobs];
	std::atomic<int> count{BP_FILES};
	std::atomic<bool> busy{false}, ready{false}, locks{true};
	char title[2][40] = {};
	std::atomic<uint32_t> titleN{0};
	static constexpr int kPoints = 160;
	std::atomic<float> wave[3][kPoints];  // A, B, the blend: the tallest of each slice

	Blender() {
		place[1].pick = BP_SOUND;
		for (int k = 0; k < kBlendKnobs; k++) knob[k] = kBlendDef[k], shown[k] = kBlendDef[k];
		for (auto& w : wave) for (auto& p : w) p = 0.f;
		say();
	}
	~Blender() {
		delete coming_.exchange(nullptr);
		delete gone_.exchange(nullptr);
		delete live_;
	}
	/// One way to write a path: the list has the separators of the system, our own renders a "/"; the same file was there twice.
	static std::string proper(const std::string& path) { return std::filesystem::u8path(path).make_preferred().u8string(); }
	static std::string stem(const std::string& path) { return std::filesystem::u8path(path).stem().u8string(); }
	void say() {
		for (int k = 0; k < 2; k++) {
			std::snprintf(title[k], sizeof(title[k]), "%s", place[k].name().c_str());
			shown[k] = static_cast<float>(indexOf(place[k]));
		}
		titleN.fetch_add(1);
	}
	int indexOf(const Place& p) const {
		if (p.pick < BP_FILES) return p.pick;
		const auto i = std::find(files.begin(), files.end(), p.path);
		return i == files.end() ? BP_FILES - 1 : BP_FILES + static_cast<int>(i - files.begin());
	}
	/// The WAVs, AIFFs and the others of the folders, two folders deep, by name.
	void list() {
		namespace fs = std::filesystem;
		files.clear();
		for (const std::string& root : roots) {
			std::vector<std::string> found;
			std::error_code ec;
			fs::recursive_directory_iterator it(fs::u8path(root), fs::directory_options::skip_permission_denied, ec), end;
			for (; !ec && it != end && found.size() < 3000; it.increment(ec)) {
				if (it.depth() >= 2) it.disable_recursion_pending();
				std::error_code e2;
				if (!it->is_regular_file(e2)) continue;
				try {
					std::string x = it->path().extension().u8string();
					for (char& c : x) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
					if (x == ".wav" || (read && (x == ".aif" || x == ".aiff" || x == ".flac" || x == ".mp3" || x == ".ogg"))) found.push_back(proper(it->path().u8string()));
				}
				catch (...) {  // a name that is not UTF-8
				}
			}
			std::sort(found.begin(), found.end());
			for (std::string& f : found) if (std::find(files.begin(), files.end(), f) == files.end()) files.push_back(std::move(f));
		}
		listed = true;
		for (const Place& p : place) holds(p);
		count = BP_FILES + static_cast<int>(files.size());
		say();
	}
	/// A file from elsewhere (dropped, or of a session): the last of the list, so that the encoder finds it.
	void holds(const Place& p) {
		if (p.pick < BP_FILES || std::find(files.begin(), files.end(), p.path) != files.end()) return;
		files.push_back(p.path);
		count = BP_FILES + static_cast<int>(files.size());
	}
	void changed(int hear = -1) {
		asked++;
		if (hear >= 0) hearNext = hear;
	}
	void set(int k, float x) {
		if (k < BK_BLEND || k >= kBlendKnobs) return;
		x = k == BK_PITCH ? std::max(-24.f, std::min(24.f, std::round(x))) : std::max(0.f, std::min(1.f, x));
		if (x == knob[k]) return;
		knob[k] = x, shown[k] = x;
		changed(BH_BLEND);
	}
	void pick(int which, int index) {
		if (!listed) list();
		index = std::max(0, std::min(index, BP_FILES + static_cast<int>(files.size()) - 1));
		if (index < BP_FILES) put(which, index, std::string());
		else put(which, BP_FILES, files[static_cast<size_t>(index - BP_FILES)]);
	}
	void put(int which, int kind, const std::string& given) {
		const std::string path = given.empty() ? given : proper(given);
		Place& p = place[which ? 1 : 0];
		if (p.pick == kind && p.path == path && p.sound) return;
		p.pick = kind, p.path = path, p.sound.reset();
		holds(p), say(), changed(which ? BH_B : BH_A);
	}
	void swap() { std::swap(place[0], place[1]), say(), changed(BH_BLEND); }
	/// Another dose of the same two sounds.
	void dice(uint32_t seed) {
		auto in = [&seed](float a, float b) {
			seed = seed * 1664525u + 1013904223u;
			return a + (b - a) * static_cast<float>(seed >> 8) / 16777216.f;
		};
		knob[BK_BLEND] = in(0.25f, 0.8f), knob[BK_LOCK] = in(0.f, 1.f) < 0.75f ? 1.f : in(0.f, 1.f), knob[BK_SHAPE] = in(0.4f, 1.f);
		knob[BK_SPLIT] = in(0.25f, 0.8f), knob[BK_ROOM] = in(0.2f, 1.f);
		static const float kPitch[8] = {0.f, 0.f, 0.f, 12.f, 12.f, 7.f, 19.f, -12.f};
		knob[BK_PITCH] = kPitch[static_cast<int>(in(0.f, 7.99f))];
		for (int k = BK_BLEND; k < kBlendKnobs; k++) shown[k] = knob[k];
		changed(BH_BLEND);
	}
	core::blend::Settings settings() const {
		core::blend::Settings s;
		s.amount = knob[BK_BLEND], s.lock = knob[BK_LOCK], s.grip = knob[BK_SHAPE], s.split = blendSplitHz(knob[BK_SPLIT]), s.melt = knob[BK_ROOM], s.tune = knob[BK_PITCH];
		return s;
	}

	// --- the worker's, with nothing held: what takes time
	/// The sound of a place that ATELIER does not render itself.
	std::shared_ptr<const Sound> load(int kind, const std::string& path, float rate, std::string& why) const {
		auto s = std::make_shared<Sound>();
		if (kind < BP_FILES) *s = blendKick(kind - BP_KICK, rate);
		else if (read) { if (!read(path, rate, *s, why)) return nullptr; }
		else {
			arbhar::WavData w;
			if (!arbhar::readWav(path, w, kMostSeconds, why)) return nullptr;
			const double step = w.rate / rate;
			std::vector<float> l(w.frames), r(w.frames);
			for (size_t i = 0; i < w.frames; i++) l[i] = w.lr[2 * i], r[i] = w.lr[2 * i + 1];
			const size_t n = static_cast<size_t>(w.frames / step);
			for (size_t i = 0; i < n; i++) s->l.push_back(core::blend::cubic(l, i * step)), s->r.push_back(core::blend::cubic(r, i * step));
		}
		s->rate = rate;
		const size_t most = static_cast<size_t>(kMostSeconds * rate);
		if (s->l.size() > most) s->l.resize(most);
		if (s->r.size() > most) s->r.resize(most);
		if (s->l.size() < 64) { why = "too short"; return nullptr; }
		return s;
	}
	void draw(int row, const Sound& s) {
		const float top = std::max(1e-6f, std::max(core::blend::top(s.l), core::blend::top(s.r)));
		for (int k = 0; k < kPoints; k++) {
			float m = 0.f;
			for (size_t i = s.l.size() * static_cast<size_t>(k) / kPoints; i < s.l.size() * static_cast<size_t>(k + 1) / kPoints; i++) m = std::max(m, std::fabs(s.l[i]));
			wave[row][k] = m / top;
		}
	}
	void hand(const Sound& a, const Sound& b, const Sound& both, int hear) {
		Heard* h = new Heard;
		const Sound* s[3] = {&a, &b, &both};
		for (int k = 0; k < 3; k++) {
			const float top = std::max(core::blend::top(s[k]->l), core::blend::top(s[k]->r)), g = top > 1e-6f ? 5.f / top : 0.f;  // as loud, one as the other
			h->l[k] = s[k]->l, h->r[k] = s[k]->r.empty() ? s[k]->l : s[k]->r;
			for (float& v : h->l[k]) v *= g;
			for (float& v : h->r[k]) v *= g;
			draw(k, *s[k]);
		}
		h->hear = hear;
		delete coming_.exchange(h);
	}
	void sweep() { delete gone_.exchange(nullptr); }

	// --- the audio thread's
	void hear(int which) { ask_ = which; }
	void play(float& l, float& r) {
		if (coming_.load(std::memory_order_relaxed) && !gone_.load(std::memory_order_acquire))
			if (Heard* h = coming_.exchange(nullptr, std::memory_order_acq_rel)) {
				if (at_ != SIZE_MAX) offL_ += lastL_, offR_ += lastR_, at_ = SIZE_MAX;
				gone_.store(live_, std::memory_order_release);
				live_ = h;
				if (h->hear >= 0) ask_ = h->hear;
			}
		if (ask_ >= 0 && live_) {
			if (at_ != SIZE_MAX) offL_ += lastL_, offR_ += lastR_;  // the one before goes out in 3 ms: no click
			which_ = ask_ > 2 ? 2 : ask_, at_ = 0, ask_ = -1;
		}
		const float endL = lastL_, endR = lastR_;
		lastL_ = lastR_ = 0.f;
		if (at_ != SIZE_MAX) {
			if (at_ < live_->l[which_].size() && at_ < live_->r[which_].size()) lastL_ = live_->l[which_][at_], lastR_ = live_->r[which_][at_], at_++;
			else at_ = SIZE_MAX, offL_ += endL, offR_ += endR;  // (1.6) a file cut short: no click at its end either
		}
		offL_ = std::fabs(offL_) < 1e-4f ? 0.f : offL_ * 0.98f, offR_ = std::fabs(offR_) < 1e-4f ? 0.f : offR_ * 0.98f;
		l += lastL_ + offL_, r += lastR_ + offR_;
	}
	bool playing() const { return at_ != SIZE_MAX; }

	// TAKE: armed, it waits for a sound, and keeps it to its end (a quarter of a second of nothing) or 2.5 s.
	enum Take { TK_OFF, TK_WAITS, TK_RUNS, TK_FULL };  // FULL: the worker has it
	std::atomic<int> take{TK_OFF};
	int takeFor = 0;  // A or B; set before `take`
	void arm(int which) {
		int s = take.load();
		if (s == TK_FULL) return;
		if (s != TK_OFF && takeFor == which) { take = TK_OFF; return; }  // again: given up
		takeFor = which, takeN_ = 0, quiet_ = 0, take.store(TK_WAITS, std::memory_order_release);
	}
	/// True once: it is kept (post BO_TAKEN).
	bool listen(float l, float r, float rate) {
		const int s = take.load(std::memory_order_relaxed);
		const float top = std::max(std::fabs(l), std::fabs(r));
		if (s == TK_WAITS) {
			if (top < 0.02f) return false;
			take = TK_RUNS, takeN_ = 0, quiet_ = 0;
		}
		const size_t most = std::min(kTakeMost, static_cast<size_t>(kTakeSeconds * rate));
		taken[2 * takeN_] = l * 0.1f, taken[2 * takeN_ + 1] = r * 0.1f, takeN_++;
		quiet_ = top < 0.01f ? quiet_ + 1 : 0;
		if (takeN_ < most && quiet_ < static_cast<size_t>(0.25f * rate)) return false;
		takeN_ -= std::min(takeN_ - 1, quiet_);
		take.store(TK_FULL, std::memory_order_release);
		return true;
	}
	bool wants() const { const int s = take.load(std::memory_order_relaxed); return s == TK_WAITS || s == TK_RUNS; }
	size_t takenFrames() const { return takeN_; }
	static constexpr size_t kTakeMost = 240000;
	std::unique_ptr<float[]> taken{new float[2 * kTakeMost]};

private:
	struct Heard { std::vector<float> l[3], r[3]; int hear = -1; };
	std::atomic<Heard*> coming_{nullptr}, gone_{nullptr};
	Heard* live_ = nullptr;
	size_t at_ = SIZE_MAX, takeN_ = 0, quiet_ = 0;
	int which_ = 2, ask_ = -1;
	float lastL_ = 0.f, lastR_ = 0.f, offL_ = 0.f, offR_ = 0.f;
};

/// The cycles as a file of wavetable: mono, 2048 samples each, said in its 'clm ' chunk as Serum's.
inline bool writeCycles(const std::string& path, const std::vector<float>& x) {
	std::ofstream f(std::filesystem::u8path(path), std::ios::binary);
	if (!f) return false;
	const char clm[] = "<!>2048 00000000 wavetable (Sylve BLEND)       ";
	const uint32_t note = 48, data = static_cast<uint32_t>(x.size() * 4);
	static_assert(sizeof(clm) >= 48, "the chunk");
	auto u32 = [&](uint32_t v) { f.write(reinterpret_cast<const char*>(&v), 4); };
	auto u16 = [&](uint16_t v) { f.write(reinterpret_cast<const char*>(&v), 2); };
	f.write("RIFF", 4), u32(4 + 8 + 16 + 8 + note + 8 + data), f.write("WAVEfmt ", 8), u32(16), u16(3), u16(1), u32(48000), u32(48000 * 4), u16(4), u16(32);
	f.write("clm ", 4), u32(note), f.write(clm, note), f.write("data", 4), u32(data);
	f.write(reinterpret_cast<const char*>(x.data()), static_cast<std::streamsize>(data));
	f.close();
	return !f.fail();
}

}  // namespace atelier
