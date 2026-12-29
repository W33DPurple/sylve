#pragma once
// FORÊT — the samples of the tracks (2026-11-04, "ajoute des samples à
// FORÊT"). Pure C++17, no Rack dependency (tests/test_foret_samples.cpp).
//
// Three things, off the audio thread except where said:
//   SamplePool     the files a machine has loaded, by id (SampleTable of
//                  SampleVoice.hpp): read (WAV, AIFF / AIFC: SampleIO.hpp),
//                  summed to mono, kept at the file's own rate, at most
//                  kSampleSeconds of each and kSampleBytes in all. The same
//                  path is loaded once. A file not found is an entry too
//                  (MISSING: the track silent, the path kept for the patch).
//                  A copy in the patch's storage (storeDir, the module's
//                  getPatchStorageDirectory()) is read before the path.
//                  Freed only when nothing names its id any more: the audio
//                  thread decides (Surface::sampleGc: the tracks, the scenes,
//                  the sixteen levels of Undo, the bank's sounds, the
//                  browser), empties the id and hands the entry back here
//                  (trash) - nothing is freed or allocated on the audio thread.
//   SampleLibrary  the folders listed by family (scanned once, the first time the
//                  sounds of a track open, or the panel's menu, then kept;
//                  each family of the sounds lists its samples after its own):
//                  Ableton's Core Library one-shots (any
//                  C:\ProgramData\Ableton\<Live>\Resources\Core Library\Samples:
//                  One Shots\Drums\<Family>, Multisamples\Drum Machines\808,
//                  909), and his own folders (Documents\PushRack\Samples and
//                  <Rack user folder>\PushRack\Samples; a subfolder named after
//                  a family - Kick, Hihat, Snare, CH, OH... - gives it, else
//                  the file's name, else PERC). Read from disk, never copied
//                  into the plugin.
//   Samples        the two, and the questions of the audio thread (a file of
//                  the library for a track: SampleAsk) answered on the UI
//                  thread (service(), every frame of the panel).
#include "../../core/KeyDetect.hpp"  // (lot1512 liste, 19) the key of a sample
#include "../../core/SliceShelf.hpp"  // (2026-11-05) wave 3: RECOLTE's slices, REC 1..n
#include "../../core/SpscQueue.hpp"
#include "../../instruments/SampleIO.hpp"
#include "../recolte/BreakCut.hpp"  // (sons2, breaks) the slices of a break
#include "../recolte/TempoDetect.hpp"  // (lot1512 liste, 17) the tempo of a loop not named
#include "Families.hpp"
#include "SampleVoice.hpp"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <system_error>
#include <vector>

namespace foret {

constexpr float kSampleSeconds = 10.f;             // a longer file plays its first ten seconds
constexpr size_t kSampleBytes = size_t(384) << 20;  // the decoded files of a machine, at most (384 MB)
constexpr size_t kSamplePathMax = 512;              // a path in the bank's text (UserSound)
// (2026-11-04, fiabilité) What is read of a file, at most: ten seconds of the
// biggest file the readers take (two channels, 32 bits, 384 kHz: 31 MB) and
// its headers. A longer file is read as its start (its first ten seconds): a
// file of 1.5 GB no longer fills the memory. The copy in the patch's storage
// is made of the files up to that size only.
constexpr uintmax_t kSampleReadMax = uintmax_t(64) << 20;

/// An entry's state (2026-11-04, fiabilité: one atomic for the two threads).
/// LIVE: in the pool, freed when nothing names it; PINNED: on its way to a
/// track, not freed; DYING: the audio thread is letting it go (the UI takes
/// it as absent and reads the file again). UI: LIVE -> PINNED -> LIVE;
/// audio: LIVE -> DYING, each by compare-and-swap.
enum SamplePin : uint8_t { SPIN_LIVE = 0, SPIN_PINNED = 1, SPIN_DYING = 2 };

enum SampleStatus : uint8_t { SST_OK, SST_MISSING, SST_BAD, SST_FULL };

/// One file loaded: what the voice reads (SampleData), and what the panel,
/// the patch and the bank say of it.
struct SampleEntry : SampleData {
	std::string path;            // as it was given (UTF-8)
	uint8_t status = SST_OK;
	int8_t family = SF_NONE;     // a fine family (Families.hpp), SF_NONE = none known
	char word1[9] = {}, word2[9] = {};  // the display's two words ("808", "TONE1 F")
	char name[40] = {};          // the file's name without its folder and extension
	size_t bytes = 0;
	bool truncated = false;      // longer than kSampleSeconds
	std::atomic<int16_t> libGroup{-1}, libIndex{-1};  // its place in the library it came from (a VOICE turn walks from there)
	int8_t keyRoot = -1;   // (lot1512 liste, 19) the key found at the load (core/KeyDetect.hpp), -1 = none
	bool keyMinor = false;
	std::atomic<uint8_t> pinned{SPIN_LIVE};  // SamplePin: PINNED = on its way to a track (an answer, a patch), not freed yet
};

// --- names ------------------------------------------------------------------------------------
inline std::string sampleLower(std::string s) {
	for (char& c : s)
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	return s;
}
/// `w` in `low` as a word (not inside another one).
inline bool sampleHasWord(const std::string& low, const char* w) {
	size_t n = std::strlen(w);
	for (size_t at = low.find(w); at != std::string::npos; at = low.find(w, at + 1)) {
		bool before = at == 0 || !std::isalnum(static_cast<unsigned char>(low[at - 1]));
		bool after = at + n >= low.size() || !std::isalpha(static_cast<unsigned char>(low[at + n]));
		if (before && after)
			return true;
	}
	return false;
}
inline bool sampleHas(const std::string& low, const char* w) { return low.find(w) != std::string::npos; }

/// What a name says a sound is (a folder's, a file's), -1 = nothing.
inline int sampleFamilyOfName(const std::string& name) {
	std::string l = sampleLower(name);
	auto any = [&](std::initializer_list<const char*> ws, bool word) {
		for (const char* w : ws)
			if (word ? sampleHasWord(l, w) : sampleHas(l, w))
				return true;
		return false;
	};
	if (any({"kick", "bassdrum", "bass drum"}, false) || any({"bd", "kik"}, true))
		return SF_KICK;
	if (any({"snare"}, false) || any({"sd", "snr"}, true))
		return SF_SNARE;
	if (any({"clap"}, false) || any({"cp"}, true))
		return SF_CLAP;
	if (any({"hihat", "hi-hat", "hi hat", "hat"}, false) || any({"hh", "oh", "ch"}, true)) {
		if (any({"open"}, false) || any({"oh", "ohh"}, true))
			return SF_OH;
		return SF_CH;
	}
	if (any({"cymbal", "crash", "ride", "china", "splash"}, false) || any({"cym", "cy"}, true))
		return SF_CYMBAL;
	if (any({"cowbell"}, false))
		return SF_COWBELL;
	if (any({"conga", "bongo", "timbal"}, false))
		return SF_CONGA;
	if (any({"tom"}, false))
		return SF_TOM;
	if (any({"rimshot", "sidestick", "side stick"}, false) || any({"rim", "rs", "stick"}, true))
		return SF_RIM;
	if (any({"clave"}, false))
		return SF_CLAVE;
	if (any({"shaker", "maraca", "cabasa", "guiro", "shake"}, false))
		return SF_SHAKER;
	if (any({"tamb"}, false))
		return SF_TAMB;
	if (any({"wood", "block"}, false) || any({"log"}, true))
		return SF_WOOD;
	if (any({"triangle", "bell", "chime", "agogo", "metal"}, false))
		return SF_METAL;
	if (any({"electronic", "fx", "zap", "riser", "blip", "laser", "glitch"}, false))
		return SF_FX;
	if (any({"perc", "djembe", "tabla", "darbuka", "cajon", "udu", "hand drum"}, false))
		return SF_HAND;
	if (any({"bass", "sub"}, true))
		return SF_BASS;
	if (any({"keys", "pluck", "piano", "kalimba", "marimba", "mallet"}, false))
		return SF_TONAL;
	return -1;
}
/// The family of a file in folder `folder` (its own name, then the file's):
/// a hat folder sorts open and closed by the name, a bell folder its
/// cowbells, a wood folder its claves, a percussion folder what the name
/// says. -2: a folder to leave out (Ableton's Utility). -1: nothing known.
inline int sampleFamilyFor(const std::string& folder, const std::string& stem) {
	std::string fl = sampleLower(folder);
	if (fl == "utility")
		return -2;
	int ff = sampleFamilyOfName(folder), fn = sampleFamilyOfName(stem);
	if (ff == SF_CH || ff == SF_OH)
		return fn == SF_OH || fn == SF_CH ? fn : ff;
	if (ff == SF_METAL)
		return fn == SF_COWBELL ? SF_COWBELL : SF_METAL;
	if (ff == SF_WOOD)
		return fn == SF_CLAVE ? SF_CLAVE : SF_WOOD;
	if (ff == SF_HAND)
		return fn >= 0 ? fn : SF_HAND;
	return ff >= 0 ? ff : fn;
}
/// The display's two words of a file (eight characters each, upper case):
/// its name without the word that only repeats the family ("Hihat Closed
/// 808 Short" -> "808", "SHORT"); "Kick" alone stays "KICK".
inline void sampleWords(const std::string& stem, char* a, char* b) {
	std::vector<std::string> words;
	std::string cur;
	for (char c : stem) {
		if (c == ' ' || c == '_' || c == '-') {
			if (!cur.empty())
				words.push_back(cur);
			cur.clear();
		}
		else
			cur += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
	}
	if (!cur.empty())
		words.push_back(cur);
	// The family's own words first ("HIHAT CLOSED", "KICK", "E PERC").
	size_t from = 0;
	while (from + 1 < words.size()) {
		const std::string& w = words[from];
		bool family = sampleFamilyOfName(w) >= 0 || w == "CLOSED" || w == "OPEN" || w == "E" || w == "ONE" || w == "SHOT";
		if (!family)
			break;
		from++;
	}
	std::string first, second;
	size_t i = from;
	for (; i < words.size(); i++) {
		std::string next = first.empty() ? words[i] : first + " " + words[i];
		if (next.size() > 8 && !first.empty())
			break;
		first = next;
	}
	for (; i < words.size(); i++)
		second = second.empty() ? words[i] : second + " " + words[i];
	std::snprintf(a, 9, "%.8s", first.c_str());
	std::snprintf(b, 9, "%.8s", second.c_str());
}
/// The name a track takes with a sample of family `f` (what a kit calls
/// such a track, so that the sounds' browser files it there).
inline const char* sampleTrackName(int f) {
	static const char* const kNames[kSoundFamilies] = {"KICK", "CLAP", "SNARE", "HAT C", "HAT O", "CYMBAL", "TOM", "CONGA", "RIM", "CLAVE",
	                                                   "COWBELL", "WOOD", "SHAKER", "TAMB", "METAL", "PERC", "KEYS", "BASS", "ZAP", "SAMPLE"};
	return kNames[f < 0 || f >= kSoundFamilies ? SF_NONE : f];
}
inline bool sampleExtension(const std::filesystem::path& p) {
	std::string e = sampleLower(p.extension().u8string());
	return e == ".wav" || e == ".aif" || e == ".aiff" || e == ".aifc";
}

// --- decoding ---------------------------------------------------------------------------------
/// The name of the copy of `path` in the patch's storage: its file name, with
/// a hash of the whole path in front (two files of the same name do not meet).
inline std::string sampleStoredName(const std::string& path) {
	uint32_t h = 2166136261u;
	for (unsigned char c : path) {
		h ^= c;
		h *= 16777619u;
	}
	char head[24];
	std::snprintf(head, sizeof(head), "smp_%08x_", static_cast<unsigned>(h));
	return head + std::filesystem::u8path(path).filename().u8string();
}
/// The first kSampleReadMax bytes of a file at most (2026-11-04, fiabilité:
/// a huge file is no longer read whole).
inline bool sampleReadBytes(const std::filesystem::path& p, std::vector<uint8_t>& out, uintmax_t max = kSampleReadMax) {
	std::error_code ec;
	uintmax_t size = std::filesystem::file_size(p, ec);
	if (ec)
		return false;
	std::ifstream f(p, std::ios::binary);
	if (!f)
		return false;
	out.resize(static_cast<size_t>(std::min(size, max)));
	if (!out.empty())
		f.read(reinterpret_cast<char*>(out.data()), static_cast<std::streamsize>(out.size()));
	out.resize(static_cast<size_t>(f.gcount() < 0 ? 0 : f.gcount()));
	return true;
}
// --- (sons2, breaks) a break's slices -------------------------------------------------------
/// The cue points of a WAV file (its 'cue ' chunk: what RECOLTE writes with a
/// break, what an editor leaves), sample frames in order, into `out`; the
/// number read (0 = none, or no WAV).
inline int sampleCuePoints(const std::vector<uint8_t>& b, int* out, int maxOut) {
	if (b.size() < 12 || std::memcmp(&b[0], "RIFF", 4) != 0 || std::memcmp(&b[8], "WAVE", 4) != 0)
		return 0;
	auto u32 = [&b](size_t at) {
		return static_cast<uint32_t>(b[at]) | (static_cast<uint32_t>(b[at + 1]) << 8) | (static_cast<uint32_t>(b[at + 2]) << 16) |
		       (static_cast<uint32_t>(b[at + 3]) << 24);
	};
	size_t at = 12;
	while (at + 8 <= b.size()) {
		uint32_t size = u32(at + 4);
		if (std::memcmp(&b[at], "cue ", 4) == 0 && at + 12 <= b.size()) {
			uint32_t count = u32(at + 8);
			int n = 0;
			for (uint32_t k = 0; k < count && n < maxOut; k++) {
				size_t p = at + 12 + static_cast<size_t>(k) * 24;
				if (p + 24 > b.size())
					break;
				out[n++] = static_cast<int>(std::min<uint32_t>(u32(p + 20), 0x7FFFFFFFu));
			}
			std::sort(out, out + n);
			return n;
		}
		at += 8 + static_cast<size_t>(size) + (size & 1u);
	}
	return 0;
}
/// The bars a RECOLTE break says in its name ("... T3-BRK2"), 0 = none.
inline int sampleBarsOfTag(const std::string& stem) {
	size_t at = stem.rfind("BRK");
	if (at == std::string::npos || at + 3 >= stem.size() || !std::isdigit(static_cast<unsigned char>(stem[at + 3])))
		return 0;
	return std::max(1, std::min(16, std::atoi(stem.c_str() + at + 3)));
}
/// Entry `e` decoded (`bytes`: its file) cut into slices when it is a break:
/// the file's cue points when it has two or more, else its hits
/// (BreakCut.hpp) when it lasts half a second or more and has four or more
/// (a one-shot, a cymbal's long ring: none, the voice as before). Its bars:
/// RECOLTE's tag, else the BPM of its name, else the count of bars nearest
/// 130 BPM; the kind, the loudness and the sixteenth of each slice.
inline void sampleSlice(SampleEntry& e, const std::vector<uint8_t>& bytes, const std::string& stem) {
	e.nslices = 0;
	if (e.frames < breakcut::kHop * 8)
		return;
	int pts[kBreakSlices + 1];
	int n = sampleCuePoints(bytes, pts, kBreakSlices);
	// The first slice from the first frame; in the file, apart.
	int m = 0;
	if (n >= 1) {
		int at[kBreakSlices + 1];
		at[m++] = 0;
		for (int k = 0; k < n && m < kBreakSlices; k++)
			if (pts[k] > at[m - 1] + 16 && pts[k] < e.frames - 16)
				at[m++] = pts[k];
		std::copy(at, at + m, pts);
		n = m;
	}
	else if (e.frames >= static_cast<int>(0.5f * e.rate)) {
		int H = e.frames / breakcut::kHop;
		std::vector<float> lg(static_cast<size_t>(H));
		for (int h = 0; h < H; h++) {
			double acc = 0.0;
			for (int i = 0; i < breakcut::kHop; i++) {
				double x = e.data[static_cast<size_t>(h * breakcut::kHop + i)];
				acc += x * x;
			}
			lg[static_cast<size_t>(h)] = breakcut::logEnergy(acc / breakcut::kHop);
		}
		const float* d = e.data.data();
		auto mono = [d](int i) { return d[i]; };
		n = breakcut::pickHits(lg.data(), H, e.rate, e.frames, mono, pts, kBreakSlices);
		if (n < 4)
			n = 0;
	}
	else
		n = 0;
	if (n < 2)
		return;
	int bars = sampleBarsOfTag(stem);
	if (bars <= 0)
		bars = breakcut::barsOf(e.frames / static_cast<double>(e.rate), breakcut::bpmOfName(stem.c_str()));
	e.bars = static_cast<int8_t>(bars);
	for (int k = 0; k < n; k++)
		e.sliceAt[k] = pts[k];
	e.sliceAt[n] = e.frames;
	const float* d = e.data.data();
	auto mono = [d](int i) { return d[i]; };
	float low[kBreakSlices], high[kBreakSlices];
	for (int k = 0; k < n; k++) {
		breakcut::sliceFeatures(mono, e.sliceAt[k], e.sliceAt[k + 1], e.rate, 1.f, low[k], high[k], e.sliceLoud[k]);
		e.slice16[k] = static_cast<uint8_t>(breakcut::sixteenthOf(e.sliceAt[k], e.frames, bars));
	}
	breakcut::classify(low, high, e.sliceLoud, n, e.sliceKind);
	e.nslices = n;
}

/// A new entry for `path` (UI thread): the copy in `storeDir` first, then the
/// path; MISSING when neither is there, BAD when it is no WAV / AIFF it reads
/// (2026-11-04, fiabilité: or a path the system refuses, or no memory to
/// read it - never an exception out of here).
inline std::unique_ptr<SampleEntry> sampleDecodeOrThrow(const std::string& path, const std::string& storeDir);
inline std::unique_ptr<SampleEntry> sampleDecode(const std::string& path, const std::string& storeDir) {
	try {
		return sampleDecodeOrThrow(path, storeDir);
	}
	catch (...) {
	}
	auto e = std::make_unique<SampleEntry>();
	e->path = path;
	e->status = SST_BAD;
	return e;
}
/// (lot1512 liste, 17) The tempo of a loop whose name gives none (2 s and more, not a
/// drum of the families): RECOLTE's TempoDetect, then the tempo that makes the file a
/// whole number of bars when one is within 6 % (a loop cut on its bars). 0 = none sure.
inline float sampleLoopTempo(const grain::Sample& s, int family) {
	const bool drum = family >= 0 && family != SF_NONE && family != SF_TONAL && family != SF_BASS && family != SF_FX;
	const double seconds = s.frames / static_cast<double>(s.rate);
	if (drum || seconds < 2.0 || s.frames < 2)
		return 0.f;
	std::vector<int16_t> pcm(static_cast<size_t>(s.frames) * 2);
	for (size_t i = 0; i < pcm.size(); i++) {
		const float v = s.data[i];
		pcm[i] = static_cast<int16_t>(std::lround(32767.f * (v < -1.f ? -1.f : (v > 1.f ? 1.f : (std::isfinite(v) ? v : 0.f)))));
	}
	// A loop plays again from its start: under 8 s it is laid end to end (TempoDetect wants
	// 4 s and four beats at 70 BPM, and more beats give a surer tempo).
	const size_t one = pcm.size(), want = static_cast<size_t>(8.0 * s.rate) * 2;
	if (one < want) {
		const size_t times = (want + one - 1) / one;
		pcm.resize(one * times);
		for (size_t i = one; i < pcm.size(); i++)
			pcm[i] = pcm[i - one];
	}
	const recolte::TempoGuess g = recolte::detectTempo(pcm.data(), static_cast<int>(pcm.size() / 2), s.rate);
	if (!(g.bpm > 0.f))
		return 0.f;
	// A loop is cut on its bars: the tempos that make it 1, 2, 3, 4, 6, 8, 12 or 16 bars,
	// the nearest to what was found (or its double, half, 3/2, 2/3), within 6 %.
	static const double kBars[] = {1, 2, 3, 4, 6, 8, 12, 16};
	static const double kRel[] = {1.0, 2.0, 0.5, 1.5, 2.0 / 3.0};
	double best = 0.0, far = 0.06;
	for (double bars : kBars) {
		const double whole = bars * 4.0 * 60.0 / seconds;
		if (whole < recolte::kTempoLo || whole > recolte::kTempoHi)
			continue;
		for (double k : kRel) {
			const double d = std::fabs(std::log(whole / (g.bpm * k)));
			if (d < far) {
				far = d;
				best = whole;
			}
		}
	}
	if (best > 0.0)
		return static_cast<float>(best);
	return g.confidence >= recolte::kTempoSure ? g.bpm : 0.f;
}

inline std::unique_ptr<SampleEntry> sampleDecodeOrThrow(const std::string& path, const std::string& storeDir) {
	namespace fs = std::filesystem;
	auto e = std::make_unique<SampleEntry>();
	e->path = path;
	fs::path p = fs::u8path(path);
	std::string stem = p.stem().u8string();
	std::snprintf(e->name, sizeof(e->name), "%s", stem.c_str());
	sampleWords(stem, e->word1, e->word2);
	int f = sampleFamilyFor(p.parent_path().filename().u8string(), stem);
	e->family = static_cast<int8_t>(f >= 0 ? f : SF_NONE);
	e->hat = static_cast<int8_t>(e->family == SF_CH ? variant::H_CLOSED : e->family == SF_OH ? variant::H_OPEN : variant::H_NO);
	std::vector<uint8_t> bytes;
	std::error_code ec;
	bool read = false;
	if (!storeDir.empty()) {
		fs::path copy = fs::u8path(storeDir) / fs::u8path(sampleStoredName(path));
		if (fs::is_regular_file(copy, ec))
			read = sampleReadBytes(copy, bytes);
	}
	if (!read && fs::is_regular_file(p, ec))
		read = sampleReadBytes(p, bytes);
	if (!read) {
		e->status = SST_MISSING;
		return e;
	}
	grain::Sample s;
	if (!grain::parseAudio(bytes, s, kSampleSeconds + 0.001f) || s.frames < 2) {
		e->status = SST_BAD;
		return e;
	}
	// Longer than the cap: the parser stopped at it.
	e->truncated = s.frames >= static_cast<int>(kSampleSeconds * s.rate);
	e->rate = s.rate;
	e->frames = s.frames;
	e->data.resize(static_cast<size_t>(s.frames));
	for (int i = 0; i < s.frames; i++) {
		float v = 0.5f * (s.data[static_cast<size_t>(i) * 2] + s.data[static_cast<size_t>(i) * 2 + 1]);
		e->data[static_cast<size_t>(i)] = std::isfinite(v) ? v : 0.f;
	}
	e->buildMips();  // (2026-11-05, son) the copies a sample tuned up is read from
	e->bytes = e->data.size() * sizeof(float) + e->mipBytes();
	sampleSlice(*e, bytes, stem);  // (sons2, breaks) a break: its slices
	// (lot1512 liste, 17) Its tempo for SYNC: its name's, else a break's (its bars over its length).
	e->bpm = breakcut::bpmOfName(stem.c_str());
	if (!(e->bpm > 0.f) && e->isBreak() && e->bars > 0 && e->frames > 0)
		e->bpm = static_cast<float>(e->bars * 4 * 60.0 * e->rate / e->frames);
	if (!(e->bpm > 0.f) && !e->isBreak())  // (lot1512 liste, 17) a loop not named: its tempo found
		e->bpm = sampleLoopTempo(s, e->family);
	if (!(e->bpm >= 40.f && e->bpm <= 300.f))
		e->bpm = 0.f;
	// (lot1512 liste, 19) Its key, a tonal sound only (not a drum of the families, not a break).
	const bool drum = e->family >= 0 && e->family != SF_NONE && !e->isBreak() && e->family != SF_TONAL && e->family != SF_BASS && e->family != SF_FX;
	if (!drum && !e->isBreak()) {
		const core::KeyGuess k = core::detectKey(e->data.data(), e->frames, e->rate);
		e->keyRoot = static_cast<int8_t>(k.root);
		e->keyMinor = k.minor;
	}
	return e;
}

// --- the pool ---------------------------------------------------------------------------------
struct SamplePool {
	SampleTable table;
	std::string storeDir;  // UI: the patch's storage (a copy there is read first)
	size_t bytes = 0;      // UI: decoded in all
	SpscQueue<SampleData*, 512> trash;  // audio -> UI: entries nothing names any more

	SamplePool() = default;
	SamplePool(const SamplePool&) = delete;
	SamplePool& operator=(const SamplePool&) = delete;
	~SamplePool() {
		collect();
		for (auto& s : table.slot)
			delete static_cast<SampleEntry*>(s.exchange(nullptr));
		for (int i = 0; i < waitingCount; i++)
			delete static_cast<SampleEntry*>(waiting[i]);
	}
	const SampleEntry* at(int id) const { return static_cast<const SampleEntry*>(table.get(id)); }
	SampleEntry* atMutable(int id) const { return static_cast<SampleEntry*>(const_cast<SampleData*>(table.get(id))); }

	// --- UI thread ---
	/// The id of `path` loaded already, -1 = none (one the audio thread is
	/// letting go is none).
	int find(const std::string& path) const {
		for (int i = 0; i < kSampleSlots; i++) {
			const SampleEntry* e = at(i);
			if (e && e->pinned.load(std::memory_order_acquire) != SPIN_DYING && e->path == path)
				return i;
		}
		return -1;
	}
	/// Entry `e` kept from the audio thread's gc (on its way to a track).
	/// False: the audio thread is letting it go already (take it as absent).
	static bool pin(SampleEntry* e) {
		uint8_t s = SPIN_LIVE;
		return e->pinned.compare_exchange_strong(s, SPIN_PINNED, std::memory_order_acq_rel) || s == SPIN_PINNED;
	}
	/// An entry into a free id (-1 = none left: freed).
	int add(std::unique_ptr<SampleEntry> e) {
		for (int i = 0; i < kSampleSlots; i++)
			if (!table.slot[i].load(std::memory_order_acquire)) {
				bytes += e->bytes;
				table.slot[i].store(e.release(), std::memory_order_release);
				return i;
			}
		return -1;
	}
	/// `path` loaded (once): its id, -1 = no id left. A file too big for what
	/// is left is an entry FULL (silent, the path kept). `pin`: kept until
	/// unpin() (on its way to a track).
	int load(const std::string& path, bool pin) {
		collect();
		int id = find(path);
		// (2026-11-04, fiabilité) Pinned by compare-and-swap: the gc of the audio
		// thread may have taken it between the two; then it is read again.
		if (id >= 0) {
			SampleEntry* e = atMutable(id);
			if (e && (pin ? SamplePool::pin(e) : e->pinned.load(std::memory_order_acquire) != SPIN_DYING))
				return id;
		}
		std::unique_ptr<SampleEntry> e = sampleDecode(path, storeDir);
		if (e->bytes && bytes + e->bytes > kSampleBytes) {
			e->data.clear();
			e->data.shrink_to_fit();
			for (auto& m : e->mip) {
				m.clear();
				m.shrink_to_fit();
			}
			e->frames = 0;
			e->bytes = 0;
			e->status = SST_FULL;
		}
		e->pinned.store(pin ? SPIN_PINNED : SPIN_LIVE);
		return add(std::move(e));
	}
	void unpin(int id) {
		if (SampleEntry* e = atMutable(id)) {
			uint8_t s = SPIN_PINNED;
			e->pinned.compare_exchange_strong(s, SPIN_LIVE, std::memory_order_acq_rel);
		}
	}
	/// The entries the audio thread let go of, freed.
	void collect() {
		SampleData* d;
		while (trash.pop(d)) {
			SampleEntry* e = static_cast<SampleEntry*>(d);
			bytes -= std::min(bytes, e->bytes);
			delete e;
		}
	}
	/// UI thread: the files that were not found, read again (the patch's storage
	/// is known now: the module's onAdd). Each one found takes the place of its
	/// entry (the old one is kept aside until the pool goes: a voice may hold it).
	std::vector<std::unique_ptr<SampleEntry>> replaced;
	int retryMissing() {
		int found = 0;
		for (int i = 0; i < kSampleSlots; i++) {
			SampleEntry* e = atMutable(i);
			if (!e || e->status != SST_MISSING || e->pinned.load(std::memory_order_acquire) == SPIN_DYING)
				continue;
			std::unique_ptr<SampleEntry> n = sampleDecode(e->path, storeDir);
			if (n->status != SST_OK)
				continue;
			n->libGroup = e->libGroup.load();
			n->libIndex = e->libIndex.load();
			n->pinned.store(e->pinned.load(std::memory_order_acquire) == SPIN_PINNED ? SPIN_PINNED : SPIN_LIVE);  // on its way still
			SampleData* expected = e;
			if (table.slot[i].compare_exchange_strong(expected, n.get(), std::memory_order_acq_rel)) {
				bytes += n->bytes;
				n.release();
				replaced.emplace_back(e);
				found++;
			}
		}
		return found;
	}
	int count() const {
		int n = 0;
		for (int i = 0; i < kSampleSlots; i++)
			n += at(i) != nullptr;
		return n;
	}

	// --- audio thread ---
	// (2026-11-04, fiabilité) An entry let go goes to the trash; when the trash
	// is full it waits here (the audio thread's, room for every id), never put
	// back in its slot, where the UI may have put another one since.
	SampleData* waiting[kSampleSlots] = {};
	int waitingCount = 0;
	/// The entries waiting, into the trash while it has room.
	void flush() {
		int kept = 0;
		for (int i = 0; i < waitingCount; i++)
			if (!trash.push(waiting[i]))
				waiting[kept++] = waiting[i];
		waitingCount = kept;
	}
	/// Id `id` named by nothing: emptied, its entry handed to the UI thread.
	/// Each step by compare-and-swap: a pinned entry stays; an entry the UI
	/// put in its place meanwhile (retryMissing) stays.
	bool release(int id) {
		if (id < 0 || id >= kSampleSlots)
			return false;
		flush();
		SampleData* d = table.slot[id].load(std::memory_order_acquire);
		if (!d)
			return false;
		SampleEntry* e = static_cast<SampleEntry*>(d);
		uint8_t s = SPIN_LIVE;
		if (!e->pinned.compare_exchange_strong(s, SPIN_DYING, std::memory_order_acq_rel))
			return false;  // pinned (or going already)
		SampleData* expected = d;
		if (!table.slot[id].compare_exchange_strong(expected, nullptr, std::memory_order_acq_rel)) {
			e->pinned.store(SPIN_LIVE, std::memory_order_release);  // replaced meanwhile: the UI keeps it (replaced)
			return false;
		}
		if (!trash.push(d) && waitingCount < kSampleSlots)
			waiting[waitingCount++] = d;
		return true;
	}
};

// --- the library ------------------------------------------------------------------------------
enum SampleSource : uint8_t { SRC_MINE, SRC_ABLETON, SRC_MACHINES,
                              SRC_ATELIER };  // (lot2012 graine2) a RENDER of ATELIER (sampleNewestFirst)
/// The groups of the library: the fine families (KICK .. SYNTH/FX); a file
/// whose folder and name say nothing goes to HANDDRUM (PERC). The samples of a
/// family come after its sounds in the sounds' browser (PushForet.hpp).
constexpr int kSampleGroups = kSoundFamilies;

struct SampleFile {
	std::string path;
	std::string stem;
	char a[9] = {}, b[9] = {};
	int8_t group = SF_HAND;
	uint8_t source = SRC_MINE;
};
struct SampleRoot {
	std::string path;
	bool ableton = false;  // Ableton's Samples folder (One Shots\Drums, Multisamples\Drum Machines)
};

struct SampleLibrary {
	std::vector<SampleFile> files;   // by group, then his / Ableton's / the drum machines', then by name
	// (sons2, breaks) THE BREAKS: loops to play on the tempo (RECOLTE's Shift +
	// Browse lists them first): Ableton's Loops\Drums\Full, and his files in a
	// folder whose name says "break" or "loop" (they stay in their family of
	// `files` too). Not one of FORET's groups: its families are as before.
	std::vector<SampleFile> breaks;
	int first[kSampleGroups + 1] = {};
	std::vector<SampleRoot> roots;   // what was read (the panel says it)

	int count(int g) const { return g < 0 || g >= kSampleGroups ? 0 : first[g + 1] - first[g]; }
	const SampleFile& at(int g, int i) const { return files[static_cast<size_t>(first[g] + i)]; }
	int total() const { return static_cast<int>(files.size()); }
	/// The place of `path` (group, index), false = not listed.
	bool find(const std::string& path, int& g, int& i) const {
		for (int k = 0; k < kSampleGroups; k++)
			for (int j = 0; j < count(k); j++)
				if (at(k, j).path == path) {
					g = k;
					i = j;
					return true;
				}
		return false;
	}

	void add(const std::filesystem::path& p, int family, uint8_t source) {
		if (family == -2)
			return;
		SampleFile f;
		try {  // (2026-11-04, fiabilité) a name Windows cannot give in UTF-8: left out
			f.path = p.u8string();
			f.stem = p.stem().u8string();
		}
		catch (...) {
			return;
		}
		f.group = static_cast<int8_t>(family >= 0 && family < SF_NONE ? family : SF_HAND);  // a name that says nothing: PERC (HANDDRUM)
		f.source = source;
		sampleWords(f.stem, f.a, f.b);
		files.push_back(std::move(f));
	}
	/// (sons2, breaks) A loop for the breaks' list.
	void addBreak(const std::filesystem::path& p, uint8_t source) {
		SampleFile f;
		try {
			f.path = p.u8string();
			f.stem = p.stem().u8string();
		}
		catch (...) {
			return;
		}
		f.group = SF_NONE;
		f.source = source;
		sampleWords(f.stem, f.a, f.b);
		breaks.push_back(std::move(f));
	}
	/// Ableton's Samples folder: One Shots\Drums\<Family>\*, Multisamples\Drum Machines\<808, 909>\*.
	void scanAbleton(const std::filesystem::path& root) {
		namespace fs = std::filesystem;
		std::error_code ec;
		fs::path drums = root / "One Shots" / "Drums";
		for (fs::directory_iterator d(drums, ec), end; !ec && d != end; d.increment(ec)) {
			if (!d->is_directory(ec))
				continue;
			std::string folder = d->path().filename().u8string();
			for (fs::directory_iterator f(d->path(), ec), fend; !ec && f != fend; f.increment(ec))
				if (f->is_regular_file(ec) && sampleExtension(f->path()))
					add(f->path(), sampleFamilyFor(folder, f->path().stem().u8string()), SRC_ABLETON);
			ec.clear();
		}
		ec.clear();
		// (sons2, breaks) the drum loops (a break, a beat: "Break Scatty 174 bpm").
		ec.clear();
		for (fs::directory_iterator f(root / "Loops" / "Drums" / "Full", ec), fend; !ec && f != fend; f.increment(ec))
			if (f->is_regular_file(ec) && sampleExtension(f->path()))
				addBreak(f->path(), SRC_ABLETON);
		ec.clear();
		fs::path machines = root / "Multisamples" / "Drum Machines";
		for (const char* m : {"808", "909"})
			for (fs::directory_iterator f(machines / m, ec), fend; !ec && f != fend; f.increment(ec))
				if (f->is_regular_file(ec) && sampleExtension(f->path()))
					add(f->path(), sampleFamilyFor(m, f->path().stem().u8string()), SRC_MACHINES);
	}
	/// His folder: every WAV / AIFF down to four folders deep; the family of
	/// the nearest folder whose name says one, else the file's name, else PERC.
	void scanMine(const std::filesystem::path& root) {
		namespace fs = std::filesystem;
		std::error_code ec;
		fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, ec), end;
		for (; !ec && it != end; it.increment(ec)) {
			if (it.depth() > 4) {
				it.disable_recursion_pending();
				continue;
			}
			if (!it->is_regular_file(ec) || !sampleExtension(it->path()))
				continue;
			std::string stem = it->path().stem().u8string();
			int family = -1;
			for (fs::path d = it->path().parent_path(); family == -1 && d != root && d.has_relative_path() && d != d.parent_path(); d = d.parent_path()) {
				int f = sampleFamilyFor(d.filename().u8string(), stem);
				if (f >= 0 || f == -2)
					family = f;
			}
			if (family == -1)
				family = sampleFamilyOfName(stem);
			add(it->path(), family < -1 ? -2 : family, SRC_MINE);
			// (sons2, breaks) in a folder of breaks or loops: a break too.
			for (fs::path d = it->path().parent_path(); d != root && d.has_relative_path() && d != d.parent_path(); d = d.parent_path()) {
				std::string low = sampleLower(d.filename().u8string());
				if (low.find("break") != std::string::npos || low.find("loop") != std::string::npos) {
					addBreak(it->path(), SRC_MINE);
					break;
				}
			}
		}
	}
	/// Reads the roots, then sorts: by group, his first, by name.
	void build(const std::vector<SampleRoot>& from) {
		namespace fs = std::filesystem;
		files.clear();
		breaks.clear();  // (sons2, breaks)
		roots.clear();
		std::error_code ec;
		for (const SampleRoot& r : from) {
			fs::path p = fs::u8path(r.path);
			if (!fs::is_directory(p, ec))
				continue;
			roots.push_back(r);
			if (r.ableton)
				scanAbleton(p);
			else
				scanMine(p);
		}
		std::stable_sort(files.begin(), files.end(), [](const SampleFile& x, const SampleFile& y) {
			if (x.group != y.group)
				return x.group < y.group;
			if (x.source != y.source)
				return x.source < y.source;
			return sampleLower(x.stem) < sampleLower(y.stem);
		});
		// (sons2, breaks) his first, then by name.
		std::stable_sort(breaks.begin(), breaks.end(), [](const SampleFile& x, const SampleFile& y) {
			if (x.source != y.source)
				return x.source < y.source;
			return sampleLower(x.stem) < sampleLower(y.stem);
		});
		int at = 0;
		for (int g = 0; g < kSampleGroups; g++) {
			first[g] = at;
			while (at < total() && files[static_cast<size_t>(at)].group == g)
				at++;
		}
		first[kSampleGroups] = at;
	}
};

/// Ableton's Samples folder on this machine: any
/// <ProgramData>\Ableton\<a Live>\Resources\Core Library\Samples (the last by
/// name: the newest Live), "" = none.
/// (2026-11-04, fiabilité) A variable of the environment as a path: on Windows
/// read wide (a profile "Hélène" is no longer read in the code page and given
/// as UTF-8), else as it is. Empty = absent.
inline std::filesystem::path sampleEnvPath(const char* name) {
#ifdef _WIN32
	std::wstring w;
	for (const char* c = name; *c; c++)
		w += static_cast<wchar_t>(*c);
	const wchar_t* v = _wgetenv(w.c_str());
	return v && *v ? std::filesystem::path(std::wstring(v)) : std::filesystem::path();
#else
	const char* v = std::getenv(name);
	return v && *v ? std::filesystem::u8path(v) : std::filesystem::path();
#endif
}
inline std::string sampleAbletonRoot(const std::string& programData = std::string()) {
	namespace fs = std::filesystem;
	fs::path pd = !programData.empty() ? fs::u8path(programData) : sampleEnvPath("ProgramData");
	fs::path base = (pd.empty() ? fs::u8path("C:\\ProgramData") : pd) / "Ableton";
	std::error_code ec;
	std::vector<std::string> found;
	for (fs::directory_iterator d(base, ec), end; !ec && d != end; d.increment(ec)) {
		fs::path s = d->path() / "Resources" / "Core Library" / "Samples";
		if (fs::is_directory(s, ec))
			found.push_back(s.u8string());
	}
	std::sort(found.begin(), found.end());
	return found.empty() ? std::string() : found.back();
}
/// His own folder: <Documents>\PushRack\Samples (made at the first scan if
/// absent, so that he finds where to put them). `documents`: the system's
/// Documents folder (2026-11-04, fiabilité: the module asks Windows for it, a
/// Documents moved to OneDrive included), else <profile>\Documents.
inline std::string sampleUserRoot(const std::string& documents = std::string()) {
	namespace fs = std::filesystem;
	if (!documents.empty())
		return (fs::u8path(documents) / "PushRack" / "Samples").u8string();
	fs::path home = sampleEnvPath("USERPROFILE");
	if (home.empty())
		home = sampleEnvPath("HOME");
	if (home.empty())
		return std::string();
	return (home / "Documents" / "PushRack" / "Samples").u8string();
}

/// (lot2012 graine2) ATELIER's RENDER writes its WAV in <Rack user>/PushRack/atelier
/// (instruments/Atelier.cpp); GRAINE and FORET list them under "ATELIER".
constexpr const char* kAtelierFolder = "PushRack/atelier";
/// (lot2012 graine2) The WAV / AIFF of `dir` (not its sub-folders), the newest
/// first, as files of source `source`. Empty when the folder is not there (no
/// error). Disk: the UI thread or a worker, never the audio thread.
inline std::vector<SampleFile> sampleNewestFirst(const std::string& dir, uint8_t source = SRC_ATELIER) {
	namespace fs = std::filesystem;
	std::vector<SampleFile> out;
	std::error_code ec;
	fs::path root;
	try {
		root = fs::u8path(dir);
	}
	catch (...) {
		return out;
	}
	if (dir.empty() || !fs::is_directory(root, ec))
		return out;
	std::vector<std::pair<fs::file_time_type, fs::path>> found;
	for (fs::directory_iterator f(root, ec), end; !ec && f != end; f.increment(ec))
		if (f->is_regular_file(ec) && sampleExtension(f->path()))
			found.emplace_back(f->last_write_time(ec), f->path());
	std::stable_sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
	SampleLibrary one;
	for (const auto& p : found)
		one.addBreak(p.second, source);
	out = std::move(one.breaks);
	for (SampleFile& f : out)  // "ATELIER_PSY_LEAD_003": the words after ATELIER (style, family) on the display
		if (f.stem.size() > 8 && sampleLower(f.stem.substr(0, 8)) == "atelier_")
			sampleWords(f.stem.substr(8), f.a, f.b);
	return out;
}

// --- the questions of the audio thread ----------------------------------------------------------
// SP_ENTER (2026-11-05): VOICE turned past the last circuit voice of a family: its first file.
// SP_REC (2026-11-05, wave 3): Duplicate + Browse, REC 1 on the track (a sound of the track, its Undo).
enum SamplePurpose : uint8_t { SP_PREVIEW, SP_LOAD, SP_TURN, SP_ENTER, SP_REC };
/// (2026-11-05) wave 3: the group of RECOLTE's slices (core/SliceShelf.hpp),
/// after the families: index 0 = REC 1, the newest. VOICE walks there past the
/// last file of a family.
constexpr int kRecGroup = kSampleGroups;
/// (lot2012 graine2) The group of ATELIER's renders (Samples::atelierNow()),
/// index 0 = the newest. The sounds' browser lists it by machine, after MINE.
constexpr int kAtelierGroup = kRecGroup + 1;
struct AtelierList {
	std::vector<SampleFile> files;
};
struct SampleAsk {
	uint32_t serial = 0;
	int8_t track = 0;
	uint8_t purpose = SP_PREVIEW;
	int16_t group = 0, index = 0;
};
struct SampleAnswer {
	uint32_t serial = 0;
	int8_t track = 0;
	uint8_t purpose = SP_PREVIEW;
	int16_t group = 0, index = 0;
	int16_t id = -1;
};

struct Samples {
	SamplePool pool;
	std::atomic<const SampleLibrary*> library{nullptr};
	std::atomic<bool> scanWanted{false};
	std::vector<std::unique_ptr<SampleLibrary>> scans;  // UI: every scan kept (the audio thread reads the last)
	// UI: where to look. The module sets them (his Rack user folder); a test
	// gives a fake tree and turns the machine's own folders off.
	std::vector<SampleRoot> extraRoots;
	bool systemRoots = true;
	std::string documentsDir, programDataDir;  // UI: the system's folders (UTF-8; the module asks Windows), "" = from the environment
	SpscQueue<SampleAsk, 64> asks;
	SpscQueue<SampleAnswer, 64> answers;
	// (lot2012 graine2) ATELIER's renders: the folder (the module sets it; "" =
	// none), read again by the UI thread each time it is wanted (the sounds
	// opened). Every list kept (the audio thread reads the last); a list is
	// only made when the folder changed.
	std::string atelierDir;
	std::atomic<bool> atelierWanted{false};
	std::atomic<const AtelierList*> atelier{nullptr};
	std::vector<std::unique_ptr<AtelierList>> atelierLists;

	const SampleLibrary* lib() const { return library.load(std::memory_order_acquire); }
	/// (lot2012 graine2) Any thread: ATELIER's renders known now (0 until read).
	int atelierCount() const {
		const AtelierList* a = atelier.load(std::memory_order_acquire);
		return a ? static_cast<int>(a->files.size()) : 0;
	}
	const SampleFile* atelierAt(int i) const {
		const AtelierList* a = atelier.load(std::memory_order_acquire);
		return a && i >= 0 && i < static_cast<int>(a->files.size()) ? &a->files[static_cast<size_t>(i)] : nullptr;
	}
	/// (lot2012 graine2) UI thread: the folder of the renders read again.
	void atelierScan() {
		std::vector<SampleFile> now = sampleNewestFirst(atelierDir);
		const AtelierList* was = atelier.load(std::memory_order_acquire);
		bool same = was && was->files.size() == now.size();
		for (size_t i = 0; same && i < now.size(); i++)
			same = was->files[i].path == now[i].path;
		if (same || (!was && now.empty()))
			return;
		auto L = std::make_unique<AtelierList>();
		L->files = std::move(now);
		atelierLists.reserve(atelierLists.size() + 1);
		atelier.store(L.get(), std::memory_order_release);
		atelierLists.push_back(std::move(L));
	}

	/// UI thread: the folders read again (the first time, or the panel's Rescan).
	/// (2026-11-04, fiabilité) Never an exception out of here (it runs in the
	/// panel's step): a failure gives the library read so far, or an empty one.
	void scan() {
		try {
			scanOrThrow();
		}
		catch (...) {
			if (!lib()) {
				try {
					auto L = std::make_unique<SampleLibrary>();
					library.store(L.get(), std::memory_order_release);
					scans.push_back(std::move(L));
				}
				catch (...) {
				}
			}
		}
	}
	void scanOrThrow() {
		std::vector<SampleRoot> roots;
		if (systemRoots) {
			std::string mine = sampleUserRoot(documentsDir);
			if (!mine.empty()) {
				std::error_code ec;
				std::filesystem::create_directories(std::filesystem::u8path(mine), ec);
				roots.push_back({mine, false});
			}
		}
		for (const SampleRoot& r : extraRoots)
			roots.push_back(r);
		if (systemRoots) {
			std::string abl = sampleAbletonRoot(programDataDir);
			if (!abl.empty())
				roots.push_back({abl, true});
		}
		auto L = std::make_unique<SampleLibrary>();
		L->build(roots);
		scans.reserve(scans.size() + 1);  // kept before it is shown (no throw after the store)
		library.store(L.get(), std::memory_order_release);
		scans.push_back(std::move(L));
	}
	/// UI thread: the library, scanned now if it never was.
	const SampleLibrary& libraryNow() {
		if (!lib())
			scan();
		static const SampleLibrary none;
		return lib() ? *lib() : none;
	}
	/// UI thread, every frame (the panel's step; a test's frame): a scan
	/// wanted, the questions of the audio thread, the entries let go.
	void service() {
		try {
			serviceOrThrow();
		}
		catch (...) {  // (2026-11-04, fiabilité) nothing leaves the panel's step
		}
	}
	void serviceOrThrow() {
		if (scanWanted.exchange(false) && !lib())
			scan();
		if (atelierWanted.exchange(false))
			atelierScan();  // (lot2012 graine2)
		core::SliceShelf& shelf = core::SliceShelf::get();  // (2026-11-05) wave 3: a slice copied, to its file
		shelf.service();
		SampleAsk a;
		while (asks.pop(a)) {
			const SampleLibrary& L = libraryNow();
			SampleAnswer r;
			r.serial = a.serial;
			r.track = a.track;
			r.purpose = a.purpose;
			r.group = a.group;
			r.index = a.index;
			if (a.group == kRecGroup) {  // (2026-11-05) wave 3: REC n
				std::string path = shelf.pathOf(a.index);
				if (!path.empty()) {
					r.id = static_cast<int16_t>(pool.load(path, true));
					if (SampleEntry* e = pool.atMutable(r.id)) {
						e->libGroup = static_cast<int16_t>(kRecGroup);
						e->libIndex = a.index;
					}
				}
			}
			else if (a.group == kAtelierGroup) {  // (lot2012 graine2) a render of ATELIER
				if (const SampleFile* f = atelierAt(a.index)) {
					r.id = static_cast<int16_t>(pool.load(f->path, true));
					if (SampleEntry* e = pool.atMutable(r.id)) {
						e->libGroup = static_cast<int16_t>(kAtelierGroup);
						e->libIndex = a.index;
					}
				}
			}
			else if (a.index >= 0 && a.index < L.count(a.group)) {
				r.id = static_cast<int16_t>(pool.load(L.at(a.group, a.index).path, true));
				if (SampleEntry* e = pool.atMutable(r.id)) {
					e->libGroup = a.group;
					e->libIndex = a.index;
				}
			}
			if (!answers.push(r))
				pool.unpin(r.id);
		}
		pool.collect();
	}
	/// UI thread: a file anywhere (the panel's "Load a file..."), pinned until
	/// the audio thread puts it on its track. Its place in the library, if it is there.
	int loadFile(const std::string& path) {
		int id = pool.load(path, true);
		const SampleLibrary* L = lib();
		SampleEntry* e = pool.atMutable(id);
		int g, i;
		if (e && L && e->libGroup < 0 && L->find(path, g, i)) {
			e->libGroup = static_cast<int16_t>(g);
			e->libIndex = static_cast<int16_t>(i);
		}
		return id;
	}
};

}  // namespace foret
