#pragma once
// (v3-live, 2026-11-23) SETS: the whole rack saved in one file and called back
// in one gesture, on the bar, without a gap. Pure C++17, no Rack header
// (tests/test_live_sets.cpp). The Rack side (the files, the modules of the
// rack, Rack's engine) is core/LiveSetsRack.hpp; the Push side (the SETS page,
// User on the Session page) is in core/PushCore.cpp.
//
// A SET is every PushRack module of the rack as Rack itself saves it (its
// params and its data: the 32 patterns of each machine, its sounds, its MOD,
// its LIVE page...) plus Push Core (the mix, the strips, the inserts, the four
// buses and their effects, the rack scenes, their chain, the macros, the key,
// the tempo). Nothing is listed by hand: a machine added to the plugin
// tomorrow is in the sets it is in the rack of. Kept out (the player's, not
// the set's): the Push's MIDI ports, the recorder, the sync, the sets
// themselves, the Run / Metronome / Master params of Core.
//
// THE LANDING. A pad of the SETS page asks a set. The UI thread reads and
// parses its file (a worker thread), finds where each module goes (match()),
// prepares everything; only then (`ready`) does the audio thread place the
// landing: the next boundary of QUANT (a beat, 1, 2, 4, 8, 16 bars; NOW, or
// Shift + the pad, or the clock stopped: at once). kLeadTicks before that
// boundary it says GO; the UI thread then hands each module its state through
// Rack's engine (one module at a time, a short lock each) and says `landed`.
// The lead covers the UI thread's frame: the new set is in place as its first
// bar begins, not one frame after the downbeat (a kick missed). A set
// prepared too late for its boundary lands on the next one.
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "Meter.hpp"  // (lot2012 mesure) the bars follow the rack's meter

namespace livesets {

constexpr int kSets = 32;          // four rows of pads
/// (corr flux F2, analyse finale G36, T48) The set of before: what played before
/// the last recall, written to sets\.trash ("AVANT RAPPEL <date>.json") as each
/// recall begins; Shift + Undo on the SETS page puts it back. Past the 32 pads:
/// no pad, no name of its own, never saved over.
constexpr int kBeforeSlot = kSets;
constexpr int kBeforeKept = 8;  // the newest kept in .trash, the older ones removed
constexpr int kNameLen = 8;        // a column of the display
constexpr int kPPQN = 24;          // Core's ticks (core/Shared.hpp kPPQN)
/// Three ticks at least (a 32nd: 54 ms at 140 BPM) before the boundary: the UI
/// thread (30 to 60 frames a second, 17 to 33 ms) puts the set in place in
/// time. Each module is handed its state under Rack's engine lock, which waits
/// for the audio block under way: a busy rack takes longer. leadTicks() makes
/// the lead the UI frame plus what the last landing took, half again, at most
/// a beat.
constexpr int64_t kLeadTicks = 3;
constexpr int64_t kLeadTicksMax = kPPQN;
inline int64_t leadTicks(double lastLandMs, double bpm) {
	double sec = 0.035 + 1.5 * (lastLandMs > 0.0 ? lastLandMs : 0.0) / 1000.0;
	double t = sec * (bpm > 1.0 ? bpm : 120.0) / 60.0 * kPPQN;
	int64_t n = static_cast<int64_t>(t) + 1;
	return n < kLeadTicks ? kLeadTicks : (n > kLeadTicksMax ? kLeadTicksMax : n);
}

enum Quant { Q_NOW = 0, Q_BEAT, Q_BAR, Q_2BARS, Q_4BARS, Q_8BARS, Q_16BARS, Q_COUNT };
inline const char* quantName(int q) {
	static const char* k[Q_COUNT] = {"NOW", "BEAT", "1 BAR", "2 BARS", "4 BARS", "8 BARS", "16 BARS"};
	return q >= 0 && q < Q_COUNT ? k[q] : "?";
}
inline int clampQuant(int q) { return q < 0 ? 0 : (q >= Q_COUNT ? Q_COUNT - 1 : q); }

/// (corr flux F1, analyse finale V2) A set is being put in place on this thread
/// (LiveSetsRack::land(), around Rack's moduleFromJson): a machine's fromJson
/// may then read the set's text over what plays instead of rebuilding itself
/// under the engine's lock (BRUME: 320-375 ms of silence at each recall).
inline bool& landingFlag() {
	static thread_local bool on = false;
	return on;
}
inline bool landing() { return landingFlag(); }
struct Landing {
	bool was;
	Landing() : was(landingFlag()) { landingFlag() = true; }
	~Landing() { landingFlag() = was; }
};
/// The text of a machine is of today (it begins with `head`, "brume 3"): every
/// field its load() reads is written, it can be read over a machine that plays.
inline bool landsOver(const char* text, const char* head) {
	return text && head && !std::strncmp(text, head, std::strlen(head));
}
inline int64_t quantTicks(int q) {
	switch (clampQuant(q)) {
		case Q_NOW: return 0;
		case Q_BEAT: return kPPQN;
		case Q_BAR: return core::meter::bars(1);
		case Q_2BARS: return core::meter::bars(2);
		case Q_4BARS: return core::meter::bars(4);
		case Q_8BARS: return core::meter::bars(8);
		default: return core::meter::bars(16);
	}
}
/// The boundary a set asked at `tick` lands on: the next multiple of QUANT,
/// strictly after `tick` (asked on the line itself: the next one; the lead
/// already went by). NOW: `tick`.
inline int64_t landTick(int64_t tick, int q) {
	int64_t qt = quantTicks(q);
	if (qt <= 0)
		return tick;
	if (tick < 0)
		tick = 0;
	if (q == Q_BEAT)
		return (tick / qt + 1) * qt;
	// (lot2012 mesure) the next bar line of the rack's meter whose number is a
	// multiple of the bars asked (4/4 from 0: (tick / qt + 1) * qt as before)
	static const int kBars[Q_COUNT] = {0, 0, 1, 2, 4, 8, 16};
	return core::meter::nextBars(tick, kBars[clampQuant(q)]);
}
/// GO: the lead before the boundary has begun.
inline bool windowOpen(int64_t tick, int64_t land, int64_t lead = kLeadTicks) { return tick >= land - lead; }

/// "SET 01" (the slot's default name).
inline void defaultName(int slot, char* out, size_t size) { std::snprintf(out, size, "SET %02d", slot + 1); }
/// The file of slot `slot` in the sets folder: "SET 01.json" (the name the
/// player gives lives inside: the file never moves).
inline void fileName(int slot, char* out, size_t size) { std::snprintf(out, size, "SET %02d.json", slot + 1); }
/// The slot of a file name ("SET 07.json" -> 6), -1 for any other file.
inline int slotOfFile(const char* name) {
	int n = 0;
	char tail[8] = {};
	if (!name || std::sscanf(name, "SET %2d.%5s", &n, tail) != 2 || std::strcmp(tail, "json") != 0)
		return -1;
	if (std::strlen(name) != 11)
		return -1;
	return n >= 1 && n <= kSets ? n - 1 : -1;
}
/// A name made safe for the display: 8 characters at most of " A-Z 0-9 - _ + ! #"
/// (lower case taken as upper case), empty -> the slot's default.
inline void cleanName(const char* in, int slot, char* out, size_t size) {
	char buf[kNameLen + 1] = {};
	int n = 0;
	for (const char* p = in ? in : ""; *p && n < kNameLen; p++) {
		char c = *p;
		if (c >= 'a' && c <= 'z')
			c = static_cast<char>(c - 'a' + 'A');
		bool ok = (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '-' || c == '_' || c == '+' || c == '!' || c == '#';
		buf[n++] = ok ? c : '-';
	}
	while (n > 0 && buf[n - 1] == ' ')
		buf[--n] = 0;
	if (n == 0)
		defaultName(slot, buf, sizeof(buf));
	std::snprintf(out, size, "%s", buf);
}

// --- where each saved module goes -------------------------------------------------------
struct Mod {
	int64_t id = -1;
	std::string model;  // "PushRack/Foret": plugin and model slugs
};
/// (v10 console) False for the models a set leaves as they play: RECOLTE (its
/// loops are WAV files of the patch; a set held only its knobs, so its lengths
/// and scenes changed under the old loops). Neither saved into a set nor given one.
inline bool travels(const std::string& model) {
	const std::string tail = "/Recolte";
	return !(model.size() >= tail.size() && model.compare(model.size() - tail.size(), tail.size(), tail) == 0);
}
/// (lot 1212 jointures, ANALYSE_1212 chaine M4) A set saved with RECOLTE IN on
/// ("takes": its loops as WAV files beside it, "SET nn takes/<id>/") holds
/// RECOLTE too: the sketch with its guitar comes back whole. Off (the
/// default, on stage): as before, RECOLTE keeps its own.
inline bool travels(const std::string& model, bool takes) { return takes || travels(model); }
/// The line the SETS page says of a set touched: "12/12 04:48  140 BPM F MINOR +RECOLTE"
/// (`saved` as the file has it, "2026-12-12 04:48:10"; `what` the tempo and key at the save).
inline void infoText(const char* saved, const char* what, bool takes, char* out, size_t size) {
	char when[16] = "";
	if (saved && std::strlen(saved) >= 16)
		std::snprintf(when, sizeof(when), "%.2s/%.2s %.5s", saved + 8, saved + 5, saved + 11);
	std::snprintf(out, size, "%s%s%s%s", when, what && what[0] ? "  " : "", what ? what : "", takes ? " +RECOLTE" : "");
}
/// For each saved module, the index of the module of the rack it goes to (-1:
/// none, left out). First the same id of the same model (the same rack, the
/// usual case: the set was saved here); then, for those left, the modules of
/// the same model in their order (a set opened in another rack: its first
/// FORET to the first FORET left...). A module of the rack is given once at most.
inline std::vector<int> match(const std::vector<Mod>& saved, const std::vector<Mod>& live) {
	std::vector<int> out(saved.size(), -1);
	std::vector<bool> taken(live.size(), false);
	for (size_t s = 0; s < saved.size(); s++)
		for (size_t l = 0; l < live.size(); l++)
			if (!taken[l] && live[l].id == saved[s].id && live[l].model == saved[s].model) {
				out[s] = static_cast<int>(l);
				taken[l] = true;
				break;
			}
	for (size_t s = 0; s < saved.size(); s++) {
		if (out[s] >= 0)
			continue;
		for (size_t l = 0; l < live.size(); l++)
			if (!taken[l] && live[l].model == saved[s].model) {
				out[s] = static_cast<int>(l);
				taken[l] = true;
				break;
			}
	}
	return out;
}

// --- the slots, as the audio thread sees them ---------------------------------------------
/// What the UI thread found in the sets folder, published to the audio thread
/// (two copies behind an atomic index: the audio thread never waits).
struct Shelf {
	bool has[kSets] = {};
	char name[kSets][kNameLen + 1] = {};
	char info[kSets][48] = {};  // (lot 1212 jointures) its date, tempo, key ("" for a set of before)
	int count() const {
		int n = 0;
		for (bool h : has)
			n += h ? 1 : 0;
		return n;
	}
};
struct ShelfBox {
	Shelf s[2];
	std::atomic<int> front{0};
	const Shelf& read() const { return s[front.load(std::memory_order_acquire) & 1]; }
	/// The UI thread: fill the back copy, then publish it.
	Shelf& back() { return s[1 - (front.load(std::memory_order_relaxed) & 1)]; }
	void publish() { front.store(1 - (front.load(std::memory_order_relaxed) & 1), std::memory_order_release); }
};

// --- the landing ----------------------------------------------------------------------------
/// Between the audio thread (the pads, the clock) and the UI thread (the disk,
/// Rack's engine). Every field the other thread reads is an atomic.
struct Lander {
	// the audio thread writes
	std::atomic<int> asked{-1};     // the set the UI thread is to prepare (-1: none)
	std::atomic<int> go{-1};        // the set to put in place now
	std::atomic<int> saveAsk{-1};   // Duplicate + a pad: the rack into that slot
	std::atomic<int> eraseAsk{-1};  // Delete + a pad
	// the UI thread writes
	std::atomic<int> ready{-1};     // the set prepared (its file read and matched)
	std::atomic<int> landed{-1};    // the set just put in place (taken by the audio thread)
	std::atomic<int> failed{-1};    // a set that could not be read
	std::atomic<int> saved{-1};     // the slot just written
	// the audio thread's own
	int current = -1;    // the set that plays (the last recalled or saved), -1: the patch
	int quant = Q_BAR;
	bool now = false;    // NOW asked (Shift + the pad): no boundary
	int64_t land = -1;   // its boundary, once prepared
	int64_t lead = kLeadTicks;  // how early GO is said (leadTicks())
	uint32_t landings = 0;

	int pending() const { return asked.load(std::memory_order_relaxed); }
	/// A pad: set `slot` (again = taken back, while it waits).
	/// Returns false when it was a take-back.
	bool ask(int slot, bool atOnce) {
		if (asked.load(std::memory_order_relaxed) == slot && go.load(std::memory_order_relaxed) < 0) {
			cancel();
			return false;
		}
		go.store(-1, std::memory_order_relaxed);
		land = -1;
		now = atOnce;
		asked.store(slot, std::memory_order_release);
		return true;
	}
	void cancel() {
		asked.store(-1, std::memory_order_release);
		land = -1;
		now = false;
	}
	/// Every sample (cheap: a few atomics). `tick`: Core's tick (24 ppqn),
	/// `running`: the clock. Says GO when the set is ready and its boundary near.
	void step(int64_t tick, bool running) {
		int a = asked.load(std::memory_order_relaxed);
		if (a < 0 || go.load(std::memory_order_relaxed) >= 0)
			return;
		if (ready.load(std::memory_order_acquire) != a)
			return;  // still being read
		if (!running || now || quant == Q_NOW) {
			go.store(a, std::memory_order_release);
			return;
		}
		if (land < 0 || tick > land)  // first time ready, or ready too late for its boundary: the next one
			land = landTick(tick, quant);
		if (windowOpen(tick, land, lead))
			go.store(a, std::memory_order_release);
	}
	/// Every frame: the UI thread put a set in place. True once per landing.
	bool takeLanded() {
		int l = landed.exchange(-1, std::memory_order_acq_rel);
		if (l < 0)
			return false;
		current = l;
		landings++;
		if (asked.load(std::memory_order_relaxed) == l)
			asked.store(-1, std::memory_order_release);
		go.store(-1, std::memory_order_release);
		land = -1;
		now = false;
		return true;
	}
	/// Ticks until the landing (-1: not placed yet).
	int64_t ticksLeft(int64_t tick) const { return land >= 0 ? (land > tick ? land - tick : 0) : -1; }
};

/// "SET 03 > SET 05 in 2 bars" and the like, for the display.
inline void waitText(const Lander& l, int64_t tick, bool running, const char* name, char* out, size_t size) {
	int a = l.pending();
	if (a < 0) {
		out[0] = 0;
		return;
	}
	if (l.ready.load(std::memory_order_relaxed) != a) {
		std::snprintf(out, size, "> %s loading", name);
		return;
	}
	if (!running || l.now || l.quant == Q_NOW || l.land < 0) {
		std::snprintf(out, size, "> %s now", name);
		return;
	}
	int64_t left = l.ticksLeft(tick);
	const int tpb = core::meter::ticksPerBar();
	int bars = static_cast<int>(left / tpb);
	int beats = static_cast<int>((left % tpb + kPPQN - 1) / kPPQN);
	if (bars > 0)
		std::snprintf(out, size, "> %s in %d.%d", name, bars, beats);
	else
		std::snprintf(out, size, "> %s in %db", name, beats);  // (v6, L13) "in 3 beats" lost its end in 17
	// (lot 0812) A name of 8 and 10 bars or more: 18 characters, one over the
	// block; " in" goes ("> ABCDEFGH 12.3").
	if (std::strlen(out) > 17) {
		if (bars > 0)
			std::snprintf(out, size, "> %s %d.%d", name, bars, beats);
		else
			std::snprintf(out, size, "> %s %db", name, beats);
	}
}

}  // namespace livesets
