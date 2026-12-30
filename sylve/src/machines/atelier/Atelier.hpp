#pragma once
// ATELIER (lot1512 atelier) — the sound-design machine's heart: one sound of
// ONDE with everything the lot gave it (RACINE's circuits as filters, the
// tables GEN 1-2, six effects in an order), made by GEN (a style and a family),
// moved by MUTATE, thrown by LIBERTÉ; sixteen levels of Undo and a history of
// the gestures (each replayable: a GEN is its seed). Pure C++17, no Rack header:
// tests/test_lot1512_atelier_machine.cpp drives it; the Rack module and the
// Push surface are to come (RAPPORT_LOT1512_atelier.md, « Pas fait »).
//
// Threads: the gestures (gen, mutate, liberte, undo, the GEN tables, render)
// are the worker's (the module's thread, or a test calling service()): they
// write `cur` and publish it (a triple buffer, nothing locked on the audio
// side). The audio thread posts its gestures as asks (post(): a lock-free
// queue, each one numbered), calls take() at the top of a block (the sound
// published once every ask posted before is served: an edit never jumps back;
// the effects handed to their chain: they fade, no click) then process()
// every sample. `bench` (a mutex of the worker and the UI thread only: the
// patch) keeps `cur` to one of them at a time.
//
// GEN keeps ONDE's law of before (Engine::gen, the same seed the same sound in
// CANOPÉE) and adds, from dice of its own, what only ATELIER has: unison
// spreads, the sixteen tables more, a table B, RACINE's circuits, LFO 5-8 on
// a destination, the textures of NOISE, one to three effects. The level is
// matched after (a render of 0.4 s: the sound as loud as ONDE's GEN made it).
#include "../onde/Onde.hpp"
#include "../onde/OndeFx.hpp"
#include "../onde/OndeGenTable.hpp"
#include "../onde/OndeModels.hpp"
#include "../onde/OndeSend.hpp"
#include "../LevelMatch.hpp"
#include "../brume/arbhar/Wav.hpp"
#include "../../core/FbGuard.hpp"
#include "../../core/DuckUnder.hpp"
#include "../../core/SpscQueue.hpp"
#include "../../core/Liberty.hpp"
#include "../../core/GenFilter.hpp"
#include "../../core/RackXfade.hpp"
#include "../../core/SendPlaces.hpp"  // (1.7) where SEND goes
#include "Seq.hpp"
#include "Drawn.hpp"  // (lot2012 atelier3) the table DRAWN
#include "Blender.hpp"  // (1.4) BLEND: two sounds made one
#include "Imager.hpp"   // (1.6) IMAGE: a picture made a sound

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <filesystem>
#include <fstream>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace atelier {

constexpr int kUndo = 16;
/// (1.6) The laws of GEN's draws (the surfaces' drawLaw; "drawLaw" in the patch, absent: the first).
/// 2: the force of a note moves the volume and the brightness more (Atelier::force), a line in an
/// empty pattern has two bars, four in the slow styles, a rhythm is none of the last four.
constexpr int kDrawLaw1 = 1, kDrawLaw2 = 2, kDrawLawLast = kDrawLaw2;
constexpr int kHistory = 64;
/// The families of GEN: ONDE's roles (CANOPÉE's categories), then ATELIER's own (lot8, Families.hpp).
enum Family {
	FAM_ZAP = onde::R_COUNT, FAM_PERC, FAM_HIT, FAM_STAB, FAM_WHOOSH,
	FAM_GLITCH, FAM_BUBBLE, FAM_TRIPPY, FAM_ALIEN, FAM_SIREN,
	FAM_RISER, FAM_FALLER, FAM_PULSE, FAM_DRONE,
	kFamilies
};
constexpr const char* kFamilyNames[kFamilies] = {"PAD", "STRINGS", "LEAD", "BASS", "KEYS", "PLUCK", "BELL", "BRASS", "TEXTURE", "FX",
                                                 "ZAP", "PERC", "HIT", "STAB", "WHOOSH", "GLITCH", "BUBBLE", "TRIPPY", "ALIEN", "SIREN",
                                                 "RISER", "FALLER", "PULSE", "DRONE"};
/// Their groups: the name over the family, Shift + the encoder goes from one to the next.
constexpr int kFamilyGroups = 4;
constexpr int kGroupAt[kFamilyGroups + 1] = {0, FAM_ZAP, FAM_GLITCH, FAM_RISER, kFamilies};
constexpr const char* kGroupNames[kFamilyGroups] = {"NOTES", "ONE SHOT", "TRIPPY", "MOTION"};
inline int groupOf(int fam) {
	int g = 0;
	while (g < kFamilyGroups - 1 && fam >= kGroupAt[g + 1])
		g++;
	return g;
}
/// One family on (or back); `group`: the first of the group after (or before). Round.
inline int familyTurn(int fam, int d, bool group) {
	if (!group)
		return (fam + (d > 0 ? 1 : kFamilies - 1)) % kFamilies;
	return kGroupAt[(groupOf(fam) + (d > 0 ? 1 : kFamilyGroups - 1)) % kFamilyGroups];
}
// (lot2012 atelier5) the styles: Styles.hpp (original six first)

/// What a sound is: ONDE's params (the GEN tables' settings among them) and its effects.
/// (parts D, E) ATELIER's options outside ONDE's params (its hosts hold 320 at
/// most): CURVE A / B timed point by point, the filters oversampled. Off by default.
enum Opt { OPT_TIMEDA, OPT_TIMEDB, OPT_OVERSAMPLE, kOpts };
constexpr int kOptMax[kOpts] = {1, 1, 2};  // OVERSAMPLE: OFF, 2X, 4X
constexpr int kExtraTimes = 2 * onde::kCurvePts;  // the asks' index: the times, then the options
constexpr int kExtraDuck = kExtraTimes + kOpts, kExtras = kExtraDuck + 2;  // (corrlis) then DUCK and its release
constexpr float kTimeDefault = 0.3f;              // a knob of ONDE's seconds(): about 30 ms
struct Sound {
	float v[onde::P_COUNT] = {};
	onde::FxState fx;
	float ct[2][onde::kCurvePts];  // the time of each point (a knob 0..1: onde seconds())
	uint8_t opt[kOpts] = {};
	// (lot2012 atelier3) The player's tables of USER 1-8: the file of each slot,
	// an index into Atelier::userPaths plus one (0 = empty, ANALOG plays). The
	// sound's: Undo, the history and the patch bring the file back with it.
	int16_t user[onde::kUserSlots] = {};
	// (lot2012 atelier3) The table DRAWN on the pads (DRAW, its third mode): the sound's.
	Drawn drawn;
	float duck[2] = {0.f, core::kDuckUnderRelease};  // (corrlis) DUCK under the kick: depth, release (kept by GEN and MUTATE)
	// (corrfiltres, S2) The level: a gain after the effects that GEN's match sets (LevelMatch, as it
	// plays), never LEVEL, which stays the hand's. `match`: the GEN it belongs to (0: none, `trim`
	// as it is), `settled` once it was heard, `hand` when something was turned before.
	float trim = 1.f;
	uint32_t match = 0;
	uint8_t settled = 0, hand = 0;
	Sound() {
		for (auto& c : ct)
			for (float& x : c)
				x = kTimeDefault;
	}
};

enum Gesture { G_GEN, G_MUTATE, G_LIBERTE, G_EDIT, G_INIT, G_COUNT };
constexpr const char* kGestureNames[G_COUNT] = {"GEN", "MUTATE", "FREEDOM", "EDIT", "INIT"};
struct Step {
	uint8_t gesture = G_GEN;
	uint8_t style = 0, family = 0;
	uint32_t seed = 0;
	float amount = 0.f;
	uint8_t law = kDrawLaw1;  // (1.6)
};

/// Small dice of ATELIER's own (ONDE's `rng` and `rng2` untouched).
struct Dice {
	uint32_t s;
	explicit Dice(uint32_t seed) : s(seed * 2654435761u + 0x5A7E11E5u) {
		if (!s)
			s = 1;
	}
	uint32_t next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return s;
	}
	float uni() { return static_cast<float>(next() >> 8) * (1.f / 16777216.f); }
	int below(int n) { return n > 0 ? static_cast<int>(next() % static_cast<uint32_t>(n)) : 0; }
	bool chance(float p) { return uni() < p; }
	template <size_t N>
	int pick(const int (&a)[N]) { return a[below(static_cast<int>(N))]; }
};

// The sixteen tables more by family (OndeTables.hpp: SUB REESE HOOVER ACID WARMPAD
// GLASS AIR SAW+OCT VOX AH VOX OO FM BELL BARS GONG NOISE DIGI NZ PLUCK).
inline int moreTableFor(int family, Dice& d) {
	static const int kPad[] = {4, 5, 6, 8, 9}, kStr[] = {4, 7, 9}, kLead[] = {2, 3, 7, 1}, kBass[] = {0, 1, 3, 7},
	                 kKeys[] = {11, 10, 15}, kPluck[] = {15, 11, 10}, kBell[] = {10, 12, 11, 5}, kBrass[] = {7, 8, 2},
	                 kTex[] = {13, 14, 6, 5}, kFx[] = {14, 13, 12, 2};
	switch (family) {
		case onde::R_PAD: return d.pick(kPad);
		case onde::R_STRINGS: return d.pick(kStr);
		case onde::R_LEAD: return d.pick(kLead);
		case onde::R_BASS: return d.pick(kBass);
		case onde::R_KEYS: return d.pick(kKeys);
		case onde::R_PLUCK: return d.pick(kPluck);
		case onde::R_BELL: return d.pick(kBell);
		case onde::R_BRASS: return d.pick(kBrass);
		case onde::R_TEXTURE: return d.pick(kTex);
		default: return d.pick(kFx);
	}
}
// RACINE's circuits by style (racine::FilterType: 303 LADDER MS-20 POLIVOKS SEM
// WASP JUPITER PROPHET POLYSIX ODYSSEY LPG FORMANT HP24 BP BELGRAD).
inline int modelFor(int style, Dice& d) {
	static const int kPsy[] = {0, 2, 3, 9}, kChill[] = {4, 6, 7, 8}, kTechno[] = {0, 1, 2, 5}, kDark[] = {3, 5, 2, 14},
	                 kAmb[] = {10, 11, 14, 4};
	switch (style) {
		case onde::ST_PSY: return d.pick(kPsy);
		case onde::ST_CHILL: return d.pick(kChill);
		case onde::ST_TECHNO: return d.pick(kTechno);
		case onde::ST_DARK: return d.pick(kDark);
		case onde::ST_AMBIENT: return d.pick(kAmb);
		default: return d.below(onde::kCircuits);
	}
}
// The effects' families by family of sound (core::InsertFamily).
inline int fxFamilyFor(int family, Dice& d) {
	static const int kPad[] = {core::IFAM_SPACE, core::IFAM_REVERB, core::IFAM_MOTION, core::IFAM_DELAYS, core::IFAM_MODFX},
	                 kLead[] = {core::IFAM_DELAYS, core::IFAM_DRIVE, core::IFAM_ECHO, core::IFAM_MODFX, core::IFAM_CLIP},
	                 kBass[] = {core::IFAM_DRIVE, core::IFAM_CLIP, core::IFAM_FILTER, core::IFAM_DYN, core::IFAM_TAPEAMP},
	                 kKeys[] = {core::IFAM_ROTARY, core::IFAM_SPACE, core::IFAM_TAPEAMP, core::IFAM_REVERB, core::IFAM_CLASSIC},
	                 kFx[] = {core::IFAM_GLITCH, core::IFAM_DESIGN, core::IFAM_PITCH, core::IFAM_LOFI, core::IFAM_RHYTHM, core::IFAM_ECHO};
	switch (family) {
		case onde::R_PAD: case onde::R_STRINGS: case onde::R_TEXTURE: return d.pick(kPad);
		case onde::R_LEAD: case onde::R_BRASS: return d.pick(kLead);
		case onde::R_BASS: return d.pick(kBass);
		case onde::R_KEYS: case onde::R_PLUCK: case onde::R_BELL: return d.pick(kKeys);
		default: return d.pick(kFx);
	}
}
inline int insRoleOf(int family) {
	using namespace core::insdice;
	switch (family) {
		case onde::R_BASS: return R_BASS;
		case onde::R_LEAD: case onde::R_BRASS: case onde::R_PLUCK: return R_LEAD;
		case onde::R_PAD: case onde::R_STRINGS: case onde::R_TEXTURE: return R_PAD;
		default: return R_ANY;
	}
}
}  // namespace atelier
#include "Styles.hpp"  // (lot2012 atelier5) each style its colour, four recipes each
#include "GenSet.hpp"  // (atgen) the settings of GEN: Mod Speed Length Bright Dirt Rich FX, KEEP
#include "Families.hpp"  // (lot8) fourteen families more: one-shots, trippy, movements
namespace atelier {

/// What the audio thread asks the worker (Atelier::post, Atelier::service).
enum AskKind : uint8_t { A_EDIT, A_LINK, A_GEN, A_MUTATE, A_LIBERTE, A_UNDO, A_REDO, A_FXFAM, A_FXMIX, A_SEND, A_RENDER, A_REPLAY, A_DRAWN, A_EXTRA,
	// (lot2012 atelier3) USER 1-8: a file of the list into slot `a` (`b` 1: one drawn
	// at random), the name of file `p` asked (the display), the folder read again,
	// slot `a` emptied.
	A_USERFILE, A_USERPEEK, A_USERSCAN, A_USERCLEAR,
	// (lot2012 atelier3) DRAWN: a point of frame `a` (`b` its view, DK_*) at `p` set to `x`;
	// an operation `a` (DrawOp) on frame `b`, its argument `p`.
	A_DRAWPT, A_DRAWOP,
	// (lot2012 atelier4) an edit of the sequence (the surface's): an entry of Undo that takes it back
	A_SEQKEEP,
	// (lot2012 atelier5) the sound of the bank (User / Browse) read into bankIn: in place, one Undo
	A_BANKLOAD, A_COPY, A_RECALL, A_INTO,
	// (atelier fx) the effect of slot `a` chosen by hand: a step of the catalogue (`p`
	// its way, `b` 1: a family), effect `p` itself, setting `b` turned by `p` (`x` 1:
	// fine), setting `b` set at `x` (its own units)
	A_FXSTEP, A_FXPICK, A_FXTURN, A_FXSET,
	A_UNLINK,  // (inserts6) link `a` of the MATRIX deleted, one Undo
	A_UNLINKTO,  // (atgen) every link onto param `p` deleted, one Undo
	A_CLEARSLOT, // (atgen) pattern `p` emptied (`first`: its notes, the surface's), its own sound with it
	A_INIT,    // (atgen) the sound from nothing: one saw
	A_ANCHOR,  // (fus2312) back to the anchor, one Undo
	A_BLEND,   // (1.4) the page BLEND: `a` what (BlendOp), `b` which place, knob or slot, `p`, `x`, `seed`
	A_IMAGE,   // (1.6) the page IMAGE: `a` what (ImageOp), `b` which slot, `seed`
	A_COUNT };
enum DrawOp : uint8_t { DO_VIEW, DO_POINTS, DO_FRAMES, DO_COPY, DO_FROM, DO_CLEAR };
struct Ask {
	uint8_t kind = A_EDIT;
	uint8_t a = 0, b = 0;   // A_GEN: style, family; A_LINK: the source (a + 256 b); A_FX*: the slot
	uint8_t first = 0;      // the first turn of a run (Undo keeps the sound before it)
	uint8_t law = kDrawLaw1;  // (1.6) A_GEN, A_LIBERTE, A_INTO: the law of the draw
	int p = 0;              // a param
	float x = 0.f;          // a value, an amount
	uint32_t seed = 0;
	uint32_t serial = 0;    // set by post()
	GenSet set;             // (atgen) A_GEN, A_LIBERTE, A_INTO: the settings of GEN
	core::SendTo to;        // (1.7) A_SEND: where; `p`, `x` the note and the length, for a machine that plays files
};

// Full sounds live on the worker. Only the controls used for a strip
// morph and the occupied mask travel with the publication.
struct Scene {
	Sound sound;
	int style = 0, family = onde::R_LEAD;
	uint32_t seed = 1;
	bool valid = false;
};
struct UndoEntry {
	Scene was;
	int slot = 0;
	bool notes = false, sound = false;
};
struct Atelier {
	float sr = 48000.f;
	std::unique_ptr<onde::Engine> eng;    // the audio thread's
	std::unique_ptr<onde::OndeModels> models;
	std::unique_ptr<onde::GenTables> tables;
	std::unique_ptr<onde::FxChain> chain;
	Sound cur;                            // the UI thread's: what the gestures write
	// The publication (worker -> audio): three buffers, `latest` the one last written.
	struct Pub {
		Sound s;
		float targets[kSeqPatterns][onde::P_COUNT] = {};
		uint32_t occupied = 0;
		int active = 0;
		uint32_t serial = 0;  // the asks served when it was written
		int style = 0, family = 0, undos = 0, redos = 0, hist = 0;  // what the surface shows
		uint32_t histGestures = 0, histLost = 0;  // the gestures logged (the edits aside), the entries dropped, since the start
	};
	std::unique_ptr<Pub[]> pub{new Pub[3]};
	static constexpr int kFresh = 4;
	std::atomic<int> latest{1};
	int back = 0;       // the worker's
	int front = 2;      // the audio thread's
	uint32_t served = 0, lastPublished = 0;
	// The asks (audio -> worker).
	SpscQueue<Ask, 1024> asks;
	uint32_t genPosted = 0;  // audio thread only, wait for GEN without chasing later knob edits
	std::atomic<uint32_t> postedN{0};  // one producer, also read by the patch save barrier
	std::mutex bench;
	// What the worker says (the surface shows it two seconds): text, then its number.
	char saidText[40] = {};
	std::atomic<uint32_t> saidN{0};
	std::string renderDir;  // where RENDER writes (the module's user folder); empty: none
	int renderN = 0;
	std::vector<UndoEntry> undo, redo;
	std::unique_ptr<Scene[]> scenes{new Scene[kSeqPatterns]};
	int active = 0;
	bool sceneMode = false;  // old patches share a sound until the first scene edit
	static bool validSlot(int i) { return i >= 0 && i < kSeqPatterns; }
	Scene current() const { return {cur, style, family, seed, true}; }
	Scene sceneAt(int i) const { return i == active ? current() : scenes[i]; }
	void loadScene(const Scene& s) {
		cur = s.sound;
		style = s.style;
		family = s.family;
		seed = s.seed;
		recipeNow = recipeIn(style, family, seed);
	}
	void recall(int i) {
		if (!validSlot(i) || i == active)
			return;
		if (sceneMode) {
			scenes[active] = current();
			if (scenes[i].valid)
				loadScene(scenes[i]);
			else
				anchors[i] = anchors[active];  // it goes on with the same sound
		}
		active = i;
		anchorSay();
	}
	// (fus2312) THE ANCHOR (charter: Delete + New, as every machine): the sound GEN, LIBERTE,
	// INIT or the bank gave, else the one before the first MUTATE; one a pattern once they have
	// their own sounds. Not in the patch. The worker's; `anchored`: what the rack asks.
	std::unique_ptr<Scene[]> anchors{new Scene[kSeqPatterns]};
	std::atomic<bool> anchored{false};
	void anchorSay() { anchored.store(anchors[active].valid, std::memory_order_release); }
	void anchorHere() {
		for (int i = 0; i < kSeqPatterns; i++)
			if (i == active || !sceneMode)
				anchors[i] = current();
		anchorSay();
	}
	void anchorsClear() {
		for (int i = 0; i < kSeqPatterns; i++)
			anchors[i] = Scene();
		anchorSay();
	}
	/// (corrlis) Select + a scene: pattern `i`'s own sound back to its anchor, one Undo.
	bool slotToAnchor(int i) {
		if (i == active || !sceneMode)
			return toAnchor();
		if (!validSlot(i) || !anchors[i].valid)
			return false;
		rememberSlot(i, false, true);
		scenes[i] = anchors[i];
		changed();
		return true;
	}
	bool toAnchor() {
		if (!anchors[active].valid)
			return false;
		remember();
		loadScene(anchors[active]);
		log(G_EDIT);
		changed();
		return true;
	}
	Step hist[kHistory];
	// (atgen) with each step: the settings of GEN, and the sound KEEP kept parts of
	// (null: none kept), so that a replay makes the same sound whatever came after.
	GenSet histSet[kHistory];
	std::shared_ptr<const Sound> histKept[kHistory];
	std::shared_ptr<const Sound> histSound[kHistory];  // what a MUTATE gave (it starts from the sound of then)
	int histN = 0;
	uint32_t histGestures = 0, histLost = 0;  // Pub's
	bool idleRun = false;    // a run of turns began against its end: its entry of Undo is owed to the first that moves
	bool replayRun = false;  // the last entry of Undo is the sound before this run of History
	int style = onde::ST_PSY, family = onde::R_LEAD;
	uint32_t seed = 1;
	int recipeNow = 0;  // (lot2012 atelier5) the recipe of the style the last GEN drew (its line)
	// (lot2012 atelier5) THE BANK (User, Browse > USER; core/UserBank.hpp): the sound a file of
	// the bank gave (the UI thread decodes it under `bench`), taken by the worker (A_BANKLOAD).
	Sound bankIn;
	int bankStyle = 0, bankFamily = 0;
	uint32_t bankSeed = 1;
	uint32_t builtGen[onde::kGenTables] = {0xFFFFFFFFu, 0xFFFFFFFFu};
	/// (part C) The sample of GEN SAMPLE: mono, its rate, its period (samples a
	/// cycle, found by pitchOf), where it came from. The worker's and the UI
	/// thread's, under `bench`; saved by its path.
	struct Sample {
		std::vector<float> mono;
		float rate = 48000.f;
		double period = 0.0;
		std::string path, name;
		uint32_t n = 0;  // loads so far (the GEN tables rebuilt)
	} smp;
	// (lot2012 atelier3) USER 1-8, the player's tables (WAV, Serum's 'clm ', Vital's
	// exports), read as RACINE and SPORE read them (neurotable::Shelf: the same
	// folder Documents/PushRack/Wavetables, then the plugin's twelve). The files
	// are the sound's (Sound::user): publish() asks the shelf for what the sound
	// names; the shelf reads them on the worker (service()), the audio thread
	// takes them (take(): an atomic exchange, the table before kept while a voice
	// reads it). Nothing read from the disk on the audio thread.
	std::unique_ptr<neurotable::Shelf> shelf;
	std::vector<std::string> userPaths;          // the worker's (under `bench`): the files ever named
	int16_t userAsked[onde::kUserSlots] = {};    // what the shelf was last asked, slot by slot
	std::vector<std::string> files;              // the worker's: the folder, then the plugin's
	bool filesRead = false;
	std::atomic<int> filesCount{-1};             // -1: not read yet
	char fileText[40] = {};                      // the name of the file asked last (A_USERPEEK)
	std::atomic<uint32_t> fileN{0};
	// (lot2012 atelier3) DRAWN: built on the worker from cur.drawn (three buffers), the
	// audio thread takes it when `drawnMade` moves (and says so in `drawnSeen`): the
	// worker never writes a buffer it may still read (one build ahead at most).
	DrawnTable drawnTab;
	uint32_t drawnKey = 0;
	bool drawnBuilt = false;
	std::atomic<uint32_t> drawnMade{0}, drawnSeen{0};
	std::atomic<int> userIdx[onde::kUserSlots] = {};  // where each slot's file sits in the list (-1: not in it)
	std::unique_ptr<onde::SentTables> sentTables{new onde::SentTables};  // (lot2012 atelier4) SEND's, the worker's

	Atelier() : eng(new onde::Engine), models(new onde::OndeModels), tables(new onde::GenTables), chain(new onde::FxChain), shelf(new neurotable::Shelf) {
		eng->models = models.get();
		std::memcpy(cur.v, eng->v, sizeof(cur.v));
		std::memcpy(ctNow, cur.ct, sizeof(ctNow));
		extrasToEngine();
		undo.reserve(kUndo);
		redo.reserve(kUndo);
		for (int i = 0; i < 3; i++)
			pub[i].s = cur;
		for (auto& x : userIdx)
			x.store(-1, std::memory_order_relaxed);
	}
	void setSampleRate(float rate) {
		sr = rate;
		eng->setSampleRate(rate);
		models->setSampleRate(rate);
		chain->setSampleRate(rate);
	}

	// --- the audio thread ------------------------------------------------------------------------
	/// At the top of a block: the sound published, taken (once it holds every ask posted).
	bool take() {
		takeUser();
		takeDrawn();
		if (!(latest.load(std::memory_order_acquire) & kFresh))
			return false;
		front = latest.exchange(front, std::memory_order_acq_rel) & 3;
		const Pub& p = pub[front];
		if (static_cast<int32_t>(p.serial - postedN) < 0)
			return false;  // an edit of this thread still on its way: the next publication has it
		for (int k = 0; k < onde::P_COUNT; k++)
			if (!onde::keptParam(k))
				eng->v[k] = p.s.v[k];
		for (int g = 0; g < onde::kGenTables; g++)
			eng->genTable[g] = tables->live(g);
		chain->take(p.s.fx);
		std::memcpy(ctNow, p.s.ct, sizeof(ctNow));
		std::memcpy(optNow, p.s.opt, sizeof(optNow));
		std::memcpy(duckNow, p.s.duck, sizeof(duckNow));
		extrasToEngine();
		levelTake(p.s);
		return true;
	}
	/// (lot2012 atelier3) DRAWN built again: handed to the engine (a pointer, nothing freed).
	void takeDrawn() {
		const uint32_t m = drawnMade.load(std::memory_order_acquire);
		if (m != drawnSeen.load(std::memory_order_relaxed)) {
			eng->drawnTable = drawnTab.live();
			drawnSeen.store(m, std::memory_order_release);
		}
	}
	/// (lot2012 atelier3) The tables of USER 1-8 that came from the shelf (one look a
	/// slot, nothing freed here): handed to the engine.
	void takeUser() {
		for (int s = 0; s < onde::kUserSlots; s++)
			shelf->take([this](const neurotable::Table* t) { return eng->reads(t); });
		for (int s = 0; s < onde::kUserSlots; s++)
			eng->user[s] = shelf->at(s);
	}
	// (parts D, E) The options as they play (the audio thread's: the surface writes
	// them at once, as eng->v; take() brings the worker's back).
	float ctNow[2][onde::kCurvePts] = {};
	uint8_t optNow[kOpts] = {};
	float duckNow[2] = {0.f, core::kDuckUnderRelease};  // (corrlis)
	core::DuckUnder duck;
	float duckIn = 0.f;  // the side-chain bus, the module's at each sample
	void extrasToEngine() {
		for (int c = 0; c < 2; c++) {
			for (int i = 0; i < onde::kCurvePts; i++)
				eng->curveSec[c][i] = onde::Engine::seconds(ctNow[c][i]);
			eng->curveTimed[c] = optNow[OPT_TIMEDA + c] != 0;
		}
		eng->oversample = 1 << (optNow[OPT_OVERSAMPLE] > 2 ? 2 : optNow[OPT_OVERSAMPLE]);
	}
	/// The surface's turn of an option: heard at once (index: kExtraTimes and after = an option).
	void extraNow(int k, float x) {
		if (k >= 0 && k < kExtraTimes)
			ctNow[k / onde::kCurvePts][k % onde::kCurvePts] = onde::clamp01(x);
		else if (k >= kExtraTimes && k < kExtraTimes + kOpts)
			optNow[k - kExtraTimes] = static_cast<uint8_t>(std::max(0, std::min(kOptMax[k - kExtraTimes], static_cast<int>(std::lround(x)))));
		else if (k >= kExtraDuck && k < kExtras)
			duckNow[k - kExtraDuck] = onde::clamp01(x);
		extrasToEngine();
	}
	/// The publication the audio thread holds (what it plays; the surface reads it).
	const Pub& shown() const { return pub[front]; }
	/// A gesture for the worker; false: the queue is full (the gesture is lost, nothing waits on it).
	bool post(Ask a) {
		a.serial = postedN.load(std::memory_order_relaxed) + 1;
		if (!asks.push(a))
			return false;
		if (a.kind == A_GEN || a.kind == A_INTO || a.kind == A_LIBERTE || a.kind == A_MUTATE)
			genPosted = a.serial;
		postedN.store(a.serial, std::memory_order_release);
		return true;
	}
	// What the jacks and CV OUT read of the notes (the audio thread's).
	bool keyDown[128] = {};
	int heldN = 0, lastKey = 60, lastVel = 100;
	uint32_t noteN = 0;   // notes started (the routes' ENV, VEL)
	float envNow = 0.f;   // the loudest voice's amplitude envelope (envFollow())
	// (corrlis) BOUNCE: the tape plays, the engine is not computed. The keys are still
	// followed; at the thaw those held start on the engine (its voices were emptied).
	bool taped = false;
	uint8_t keyVel[128] = {};
	void tape(bool on) {
		if (on == taped)
			return;
		taped = on;
		if (on) {
			eng->kill();
			return;
		}
		const int key = lastKey, vel = lastVel;
		for (int k = 0; k < 128; k++)
			if (keyDown[k] && k != key)
				eng->noteOn(k, keyVel[k]);
		if (key >= 0 && key < 128 && keyDown[key])  // the last played on top (LEGATO)
			eng->noteOn(key, vel);
	}
	/// A sound handed that is not the one on the tape: its number moves.
	uint32_t soundKey() const {
		const Sound& s = shown().s;
		uint32_t k = s.drawn.key();
		auto add = [&k](const void* p, size_t n) {
			const uint8_t* b = static_cast<const uint8_t*>(p);
			for (size_t i = 0; i < n; i++)
				k = (k ^ b[i]) * 16777619u;
		};
		add(s.v, sizeof(s.v));
		add(s.ct, sizeof(s.ct));
		add(s.opt, sizeof(s.opt));
		add(s.duck, sizeof(s.duck));
		add(s.user, sizeof(s.user));
		add(s.fx.order, sizeof(s.fx.order));
		for (const core::InsertState& i : s.fx.slot)
			add(&i, sizeof(i));
		return k;
	}
	void noteOn(int key, int vel) {
		if (!taped)
			eng->noteOn(key, vel);
		if (key >= 0 && key < 128)
			keyVel[key] = static_cast<uint8_t>(std::max(1, std::min(127, vel)));
		if (key >= 0 && key < 128 && !keyDown[key]) {
			keyDown[key] = true;
			heldN++;
		}
		lastKey = key;
		lastVel = vel;
		noteN++;
	}
	/// (lot2012 atelier4) The sequencer's SLIDE: the voice of `from` glides to `to` (false: none).
	bool slideTo(int from, int to, int vel) {
		if (taped ? !(from >= 0 && from < 128 && keyDown[from]) : !eng->slideTo(from, to))
			return false;
		if (to >= 0 && to < 128)
			keyVel[to] = static_cast<uint8_t>(std::max(1, std::min(127, vel)));
		if (from >= 0 && from < 128 && keyDown[from]) {
			keyDown[from] = false;
			heldN--;
		}
		if (to >= 0 && to < 128 && !keyDown[to]) {
			keyDown[to] = true;
			heldN++;
		}
		lastKey = to;
		lastVel = vel;
		return true;
	}
	void noteOff(int key) {
		eng->noteOff(key);
		if (key >= 0 && key < 128 && keyDown[key]) {
			keyDown[key] = false;
			heldN--;
		}
	}
	/// The loudest voice's ENV 1 (CV OUT @ENV): once a block.
	void envFollow() {
		float e = 0.f;
		for (const auto& vo : eng->voice)
			if (vo.active() && vo.env[0].out > e)
				e = vo.env[0].out;
		envNow = e;
	}
	// --- (corrfiltres, S2) the level of a GEN, matched as it plays --------------------------------
	static constexpr float kGenLufs = -19.f;                   // SPORE, CANOPEE, ROSEE land at -18 to -19.5
	static constexpr float kTrimMin = 0.0631f, kTrimMax = 15.8f;  // +-24 dB
	static constexpr float kTrimCeiling = 8.f;                 // volts, the loudest crest after it
	levelmatch::Matcher level;     // the audio thread's
	uint32_t levelFor = 0;         // the GEN it hears, or heard
	bool levelHeard = false;
	float trimWant = 1.f, trimNow = 1.f;
	std::atomic<uint64_t> levelSays{0};  // audio -> worker: the GEN (31 bits), settled, the gain
	uint64_t levelRead = 0;        // the worker's
	uint32_t matchN = 0;           // the worker's: one a GEN
	void levelSay(bool settled) {
		uint32_t g;
		std::memcpy(&g, &trimWant, sizeof(g));
		levelSays.store((static_cast<uint64_t>(levelFor << 1 | (settled ? 1u : 0u)) << 32) | g, std::memory_order_release);
	}
	/// (corrlis) What the match of the sound that plays had heard when the patch was saved
	/// (written before the sound is published), and the GEN of this machine it goes to.
	std::string heardText;
	uint32_t heardFor = 0;
	std::string levelSave() const {
		core::KeepOut o;
		if (level.active && levelHeard && levelFor == cur.match)
			levelmatch::Matcher(level).keep(o);
		return o.text;
	}
	/// The sound just taken: its own gain, or the match of the GEN that made it.
	void levelTake(const Sound& s) {
		if (!s.match || (s.match != levelFor && (s.settled || s.hand))) {  // turned since: it stays where it is
			levelFor = s.match;
			level.stop();
			trimWant = s.trim;
		}
		else if (s.match != levelFor) {
			levelFor = s.match;
			trimWant = s.trim;
			levelHeard = false;
			level.setRate(sr);
			level.start(kGenLufs, s.trim);
			level.ceiling = kTrimCeiling;
			level.riseDb = 3.f;
			level.doneBlocks = levelmatch::Matcher::kBlocksMax;
			if (heardFor == s.match) {  // (corrlis) read from a patch: what it had heard counts
				core::KeepIn in(heardText.c_str());
				level.keep(in);
				if (!in.whole() || !level.active)
					level.start(kGenLufs, s.trim);
			}
			if (heldN <= 0 && !eng->sounding())
				trimNow = trimWant;
		}
		else if (s.hand && level.active) {
			level.stop();
			levelSay(true);
		}
	}
	void levelStep(float& l, float& r) {
		if (level.active && (levelHeard || std::fabs(l) + std::fabs(r) > 1e-3f)) {
			levelHeard = true;  // it waits for the first note, however late
			const int seen = level.seen;
			const bool done = level.feed(l, r);
			if (level.seen != seen) {
				trimWant = onde::clampf(level.want, kTrimMin, kTrimMax);
				levelSay(done);
			}
		}
		levelmatch::glide(trimNow, trimWant, sr);
		if (trimNow != 1.f) {
			l *= trimNow;
			r *= trimNow;
		}
	}
	/// The worker: what the match found, into every copy of that GEN's sound.
	void levelKeep() {
		const uint64_t say = levelSays.load(std::memory_order_acquire);
		if (say == levelRead)
			return;
		levelRead = say;
		const uint32_t id = static_cast<uint32_t>(say >> 33), bits = static_cast<uint32_t>(say);
		const uint8_t settled = static_cast<uint8_t>((say >> 32) & 1u);
		float g;
		std::memcpy(&g, &bits, sizeof(g));
		if (!id || !std::isfinite(g))
			return;
		auto put = [&](Sound& s) {
			if (s.match == id) {
				s.trim = g;
				s.settled = settled;
			}
		};
		put(cur);
		for (int i = 0; i < kSeqPatterns; i++) {
			put(scenes[i].sound);
			put(anchors[i].sound);
		}
		for (UndoEntry& u : undo)
			put(u.was.sound);
		for (UndoEntry& u : redo)
			put(u.was.sound);
	}
	/// A GEN of sound `s` (`was`: before it; `set`: what it kept): its first gain from a render, then the ear.
	void levelAsk(Sound& s, int fam, const Sound& was, const GenSet& set) {
		if (set.keeps(KEEP_OSC) && set.keeps(KEEP_FILTER) && set.keeps(KEEP_MOD)) {
			s.trim = was.trim;  // all that makes its level is kept: the level too
			s.match = 0;
			return;
		}
		if (fams::own(fam)) {  // (lot8) heard at its loudest, its crest held: nothing left for the ear to look for
			double crest = 0.;
			const double loud = loudest(s, fam, &crest);
			const double g = loud > 1e-4 ? kGenVolts / loud : 4.;
			s.trim = onde::clampf(static_cast<float>(std::min(g, crest > 1e-4 ? kOwnCrest / crest : g)), 0.2f, 6.f);
			s.match = 0;
			s.settled = s.hand = 0;
			return;
		}
		float now = static_cast<float>(loudness(s, fam));
		// A draw next to silent: its filter lets nothing through (a band above a plucked note's
		// partials: FUNK, TECHNO). The band comes down, a low-pass opens, until it speaks.
		for (int k = 0; k < 4 && now < 0.1f && !set.keeps(KEEP_FILTER) && s.v[onde::envP(0, 0)] < 0.45f; k++) {
			Sound o = s;
			for (int f = 0; f < 2; f++) {
				const int t = static_cast<int>(std::lround(o.v[onde::filtP(f, onde::FP_TYPE)]));
				float &c = o.v[onde::filtP(f, onde::FP_CUTOFF)], &e = o.v[onde::filtP(f, onde::FP_ENVAMT)];
				if (t == onde::F_OFF)
					continue;
				const bool band = t == onde::F_BP12 || t == onde::F_HP12;
				c = onde::clampf(c + (band ? -0.1f : 0.1f), 0.f, 1.f);
				if (band)
					e *= 0.6f;
			}
			const float x = static_cast<float>(loudness(o, fam));
			if (x > now) {
				s = o;
				now = x;
			}
			else
				break;
		}
		s.trim = onde::clampf(now > 1e-4f ? kGenVolts / now : kTrimMax, 0.25f, 6.f);
		s.match = ++matchN & 0x7FFFFFFFu;
		s.settled = s.hand = 0;
	}
	static constexpr float kGenVolts = 0.8f;  // RMS of the render for kGenLufs, near enough for the first note
	static constexpr float kOwnCrest = 6.f;   // (lot8) volts, the crest of a one-shot
	void process(float& l, float& r) {
		sound(l, r);
		levelStep(l, r);
		blend.play(l, r);  // (1.4) A, B or the two melted, heard from the page BLEND
		image.play(l, r);  // (1.6) the picture, heard from the page IMAGE
		// (mot5 son) a crest the match had not heard yet (it holds those it heard under 8 V): 10.4 V on a
		// GEN of LO-FI, more while its first gain is still being worked out. Untouched under 8 V.
		l = core::fbguard::softCeiling(l);
		r = core::fbguard::softCeiling(r);
	}
	void sound(float& l, float& r) {
		eng->process(nullptr, l, r);
		afterOsc(l,r);
	}
	// The same chain for a signal blended with another instrument before the effects.
	void afterOsc(float& l, float& r) {
		const float dl = l, dr = r, m = onde::clamp01(eng->v[onde::P_FXMIX]);  // FX MIX: dry .. wet
		chain->process(l, r);
		if (m < 1.f) {
			l = dl + (l - dl) * m;
			r = dr + (r - dr) * m;
		}
		if (duckNow[0] > 0.001f) {  // (corrlis) under the kick
			duck.follow(duckIn, duckNow[1], eng->sr);
			const float g = duck.gain(duckNow[0]);
			l *= g;
			r *= g;
		}
	}
	/// The UI thread, often: the effects' big buffers; the GEN tables rebuilt when their settings moved.
	void serviceUi() {
		chain->serviceUi();
		buildTables();
	}

	// --- the gestures (UI thread) ----------------------------------------------------------------
	// Entries name their destination. Undo after a launch must never put
	// the previous scene's sound on the currently playing pattern.
	void rememberSlot(int slot, bool notes, bool sound) {
		if (static_cast<int>(undo.size()) >= kUndo)
			undo.erase(undo.begin());
		undo.push_back({sceneAt(slot), slot, notes, sound});
		redo.clear();
		replayRun = idleRun = false;
	}
	void remember(bool seqEdit = false) { rememberSlot(active, seqEdit, !seqEdit); }
	std::atomic<uint32_t> seqUndos{0}, seqRedos{0};
	bool restore(std::vector<UndoEntry>& from, std::vector<UndoEntry>& to, std::atomic<uint32_t>& counter) {
		if (from.empty())
			return false;
		const UndoEntry& u = from.back();
		const int i = sceneMode ? u.slot : active;
		to.push_back({sceneAt(i), i, u.notes, u.sound});
		if (u.sound) {
			if ((i == active || !sceneMode) && u.was.valid)
				loadScene(u.was);
			else {
				sceneMode = true;
				scenes[i] = u.was;
			}
		}
		if (u.notes)
			counter.fetch_add(1, std::memory_order_release);
		from.pop_back();
		replayRun = false;
		changed();
		return true;
	}
	bool undoOnce() { return restore(undo, redo, seqUndos); }
	bool redoOnce() { return restore(redo, undo, seqRedos); }
	void log(int g, float amount = 0.f, const GenSet& set = GenSet(), std::shared_ptr<const Sound> kept = nullptr, int law = kDrawLaw1) {
		Step s;
		s.gesture = static_cast<uint8_t>(g);
		s.style = static_cast<uint8_t>(style);
		s.family = static_cast<uint8_t>(family);
		s.seed = seed;
		s.amount = amount;
		s.law = static_cast<uint8_t>(law);
		if (histN == kHistory) {
			for (int i = 1; i < kHistory; i++) {
				hist[i - 1] = hist[i];
				histSet[i - 1] = histSet[i];
				histKept[i - 1] = std::move(histKept[i]);
				histSound[i - 1] = std::move(histSound[i]);
			}
			histN--;
			histLost++;
		}
		histGestures += g != G_EDIT;
		histSet[histN] = set;
		histKept[histN] = std::move(kept);
		histSound[histN] = g == G_MUTATE ? std::make_shared<const Sound>(cur) : nullptr;
		hist[histN++] = s;
	}
	/// `cur` handed to the audio thread (the worker's, or a thread holding `bench`).
	void publish() {
		syncUser();
		pub[back].s = cur;
		pub[back].active = active;
		pub[back].occupied = sceneMode ? (1u << active) : 0u;
		for (int i = 0; i < kSeqPatterns; i++) {
			if (!scenes[i].valid || i == active)
				continue;
			pub[back].occupied |= 1u << i;
			std::memcpy(pub[back].targets[i], scenes[i].sound.v, sizeof(cur.v));
		}
		pub[back].serial = lastPublished = served;
		pub[back].style = style;
		pub[back].family = family;
		pub[back].undos = static_cast<int>(undo.size());
		pub[back].redos = static_cast<int>(redo.size());
		pub[back].hist = histN;
		pub[back].histGestures = histGestures;
		pub[back].histLost = histLost;
		back = latest.exchange(back | kFresh, std::memory_order_acq_rel) & 3;
	}
	void changed() { publish(); }
	void say(const char* fmt, ...) __attribute__((format(printf, 2, 3))) {
		va_list ap;
		va_start(ap, fmt);
		std::vsnprintf(saidText, sizeof(saidText), fmt, ap);
		va_end(ap);
		saidN.fetch_add(1, std::memory_order_release);
	}
	/// "LEAD PSY": the family and the style of the sound.
	void soundName(char* out, size_t n) const { std::snprintf(out, n, "%s %s", kFamilyNames[family], kStyleNames[style]); }

	// --- the worker ------------------------------------------------------------------------------
	/// Every ask posted, served in order; the sound published after each one; the GEN
	/// tables and the effects' buffers kept. The module's thread calls it every 2 ms.
	void service() {
		std::unique_ptr<Rendering> whole;
		{
			std::lock_guard<std::mutex> lock(bench);
			Ask a;
			const uint32_t before = served;
			levelKeep();
			while (asks.pop(a)) {
				served = a.serial;
				if (a.kind != A_EDIT || !filterType(a.p)) {
					filterLevel();
					filterWas.reset();
				}
				serve(a);
			}
			filterLevel();
			// Even non-edit requests advance the serial required by take().
			if (served != before && served != lastPublished)
				publish();
			serviceUi();
			syncDrawn();  // (lot2012 atelier3) a build put off (the audio thread had not taken the last)
			if (rendering && renderSome(*rendering, 0.01))
				whole = std::move(rendering);
			if (!rendering && !renderNext.empty()) {
				rendering = std::move(renderNext.front());
				renderNext.pop_front();
			}
			sentService();  // (1.7)
		}
		if (whole) {
			char name[64];
			std::string path;
			std::error_code ec;
			std::filesystem::create_directories(std::filesystem::u8path(renderDir), ec);  // taken away since the machine came
			do {  // the first number no file has: a render of another session stays
				std::snprintf(name, sizeof(name), "%s_%03d.wav", whole->name.c_str(), ++renderN);
				path = renderDir + "/" + name;
			} while (std::filesystem::exists(std::filesystem::u8path(path), ec));
			const bool ok = writeWav(path, std::move(whole->out), 48000.f);
			std::lock_guard<std::mutex> lock(bench);
			if (ok && whole->send)  // (1.7) the window's thread loads it there (AtelierWidget::step)
				sentFiles.push_back({path, whole->to}), sentReady.store(true, std::memory_order_release);
			else if (ok)
				say("%.34s", name);
			else
				say(whole->send ? "SEND: no WAV written, nothing sent" : "RENDER: not written");
		}
		blendService();  // (1.4)
		imageService();  // (1.6)
		shelf->service();  // (lot2012 atelier3) the files of USER 1-8 read, the tables handed back freed
#ifdef PUSHRACK_APP
		wavesService();
#endif
	}
	void serve(const Ask& a) {
		switch (a.kind) {  // (corrfiltres, S2) turned by hand: GEN's match stops where it is
			case A_EDIT: case A_LINK: case A_UNLINK: case A_UNLINKTO: case A_DRAWN: case A_EXTRA: case A_FXFAM: case A_FXMIX:
			case A_FXSTEP: case A_FXPICK: case A_FXTURN: case A_FXSET: case A_USERFILE: case A_USERCLEAR: case A_DRAWPT: case A_DRAWOP:
				cur.hand = 1;
				break;
			default:
				break;
		}
		switch (a.kind) {
			case A_EDIT:
				edit(a.p, a.x, a.first != 0);
				break;
			case A_LINK:
				linkTurn(a.a + 256 * a.b, a.p, a.x, a.first != 0);
				break;
			case A_UNLINKTO: {
				Sound was = cur;
				if (onde::deleteLinksTo(was.v, a.p)) {
					remember();
					log(G_EDIT);
					cur = was;
					changed();
				}
				break;
			}
			case A_UNLINK:
				if (!onde::linkEmpty(cur.v, a.a)) {
					remember();
					log(G_EDIT);
					onde::deleteLink(cur.v, a.a);
					changed();
				}
				break;
			case A_DRAWN:  // a point drawn on the pads: one Undo for a stroke
				edit(a.p, a.x, a.first != 0);
				break;
			case A_EXTRA:
				extra(a.p, a.x, a.first != 0);
				break;
			case A_GEN: {
				char n[24];
				gen(a.a, a.b, a.seed, a.x, a.set, a.law, a.first != 0);
				anchorHere();
				soundName(n, sizeof(n));
				say("GEN %s %s", n, recipeName(style, family, recipeNow));  // (lot2012 atelier5) its recipe
				break;
			}
			case A_MUTATE:
				if (!anchors[active].valid)
					anchorHere();  // the first MUTATE of a sound with no GEN
				mutate(a.x, a.seed);
				say("MUTATE %d %%", static_cast<int>(std::lround(a.x * 100.f)));
				break;
			case A_INIT:
				init(a.first != 0);
				anchorHere();
				if (a.p > 0)  // the jacks and the routes are the hand's, out of Undo: left, and said
					say("INIT: one saw  (%d MOD still on)", a.p);
				else
					say("INIT: a saw, no filter, link or FX");
				break;
			case A_LIBERTE: {
				char n[24];
				liberte(a.seed, a.set, a.law);
				anchorHere();
				soundName(n, sizeof(n));
				say("FREEDOM %s", n);
				break;
			}
			case A_BLEND:  // (1.4)
				blendServe(a);
				break;
			case A_IMAGE:  // (1.6)
				imageServe(a);
				break;
			case A_ANCHOR:
				if (a.a) {  // (corrlis) pattern a.a - 1
					say(slotToAnchor(a.a - 1) ? "SOUND RELOADED  Undo = back" : "ANCHOR: none (GEN makes one)");
					break;
				}
				say(toAnchor() ? "ANCHOR: back to it" : "ANCHOR: none (GEN makes one)");
				break;
			case A_UNDO:
				{
					const bool done = undoOnce();  // first: the size said is the one after it
					say(done ? "UNDO (%d left)" : "UNDO: nothing (%d)", static_cast<int>(undo.size()));
				}
				break;
			case A_REDO:
				{
					const bool done = redoOnce();  // first: the size said is the one after it
					say(done ? "REDO (%d left)" : "REDO: nothing (%d)", static_cast<int>(redo.size()));
				}
				break;
			case A_FXFAM:
				fxFamily(a.a, a.p, a.seed);
				break;
			case A_FXSTEP:
				fxStep(a.a, a.p, a.b != 0, a.first != 0);
				break;
			case A_FXPICK:
				fxPick(a.a, a.p, a.first != 0);
				break;
			case A_FXTURN:
				fxTurn(a.a, a.b, a.p, a.x > 0.5f, a.first != 0);
				break;
			case A_FXSET:
				fxSet(a.a, a.b, a.x, a.first != 0);
				break;
			case A_FXMIX:
				fxMix(a.a, a.x, a.first != 0);
				break;
			case A_SEND:
				send(a.to, a.p, a.x);
				break;
			case A_RENDER:
				syncDrawn();
				renderFile(a.p, a.x);
				break;
			case A_REPLAY:
				if (replay(a.p, a.first != 0))
					say("HISTORY %d: %s", a.p + 1, kGestureNames[hist[a.p].gesture]);
				else if (a.p >= 0 && a.p < histN)
					say("HISTORY %d: by hand, not played", a.p + 1);
				break;
			case A_USERFILE:
				userFile(a.a, a.p, a.b != 0, a.seed);
				break;
			case A_USERPEEK:
				peekFile(a.p);
				break;
			case A_USERSCAN:
				scanFiles();
				break;
			case A_USERCLEAR:
				if (a.a < onde::kUserSlots && cur.user[a.a]) {
					userSet(a.a, std::string());
					say("USER %d emptied", a.a + 1);
				}
				break;
			case A_DRAWPT:
				drawPoint(a.a, a.b, a.p, a.x, a.first != 0);
				break;
			case A_DRAWOP:
				drawOp(a.a, a.b, a.p);
				break;
			case A_SEQKEEP:  // (lot2012 atelier4)
				remember(true);
				publish();
				break;
			case A_RECALL:
				recall(a.p);
				publish();
				break;
			case A_CLEARSLOT: {
				if (!validSlot(a.p))
					break;
				const bool sound = a.p != active && scenes[a.p].valid;  // the one that plays keeps its sound
				rememberSlot(a.p, a.first != 0, sound);
				if (sound)
					scenes[a.p] = anchors[a.p] = Scene();
				publish();
				break;
			}
			case A_COPY:
			case A_INTO: {
				const int dst = a.p;
				if (!validSlot(dst) || (a.kind == A_COPY && !validSlot(a.a)))
					break;
				const bool notes = a.first != 0;
				const bool sound = a.kind == A_COPY || a.b < kFamilies;
				rememberSlot(dst, notes, sound);
				if (sound) {
					sceneMode = true;
					Scene out = sceneAt(a.kind == A_COPY ? a.a : dst);
					if (!out.valid)
						out = current();
					if (a.kind == A_INTO) {
						out.style = a.a < kStyles ? a.a : 0;
						out.family = a.b;
						out.seed = a.seed;
						const Sound was = out.sound;
						draw(out.sound, out.style, out.family, out.seed, 1.f + 1.2f * a.x, a.x, a.set);
						if (a.law >= kDrawLaw2)
							force(out.sound, out.family, a.set);
						levelAsk(out.sound, out.family, was, a.set);
					}
					if (dst == active)
						loadScene(out);
					else
						scenes[dst] = out;
					anchors[dst] = a.kind == A_COPY && anchors[a.a].valid ? anchors[a.a] : out;
					anchorSay();
				}
				publish();
				break;
			}
			case A_BANKLOAD:  // (lot2012 atelier5) a sound of the bank: Undo takes the one before back
				remember();
				cur = bankIn;
				style = bankStyle;
				family = bankFamily;
				seed = bankSeed;
				anchorHere();
				log(G_EDIT);
				changed();
				break;
			default:
				break;
		}
	}
	/// FX: slot `k` to family `fam` (core::IFAM_*; IFAM_NONE: the slot emptied), an effect of it drawn.
	void fxFamily(int k, int fam, uint32_t sd) {
		if (k < 0 || k >= onde::kFxSlots)
			return;
		remember();
		if (fam <= core::IFAM_NONE || fam >= core::IFAM_COUNT) {
			cur.fx.slot[k].clear();
			cur.fx.slot[k].pos = core::INS_POST;
			say("FX %d: none", k + 1);
		}
		else {
			const int f = onde::fxDice(cur.fx, k, fam, insRoleOf(family), sd);
			say("FX %d: %s", k + 1, f == core::IFX_NONE ? "none" : core::kInsertSpecs[f].name);
		}
		changed();
	}
	/// (atelier fx) A run of turns whose first moved nothing (the end of the catalogue,
	/// of a switch): its entry of Undo is owed, kept at the first turn that moves.
	bool fxOwed = false;
	void fxKeep(bool firstOfRun) {
		if (firstOfRun || fxOwed)
			remember();
		fxOwed = false;
	}
	/// (atelier fx) Slot `k` to effect `f`, any of the catalogue (the dice leaves some
	/// out, the hand does not); IFX_NONE: the slot emptied, its settings kept.
	void fxPick(int k, int f, bool firstOfRun) {
		if (k < 0 || k >= onde::kFxSlots || f < core::IFX_NONE || f >= core::IFX_COUNT)
			return;
		core::InsertState& s = cur.fx.slot[k];
		if (s.fx == f) {
			fxOwed = fxOwed || firstOfRun;
			return;
		}
		fxKeep(firstOfRun);
		if (s.fx == core::IFX_NONE && s.mix > 0.999f)
			s.mix = 0.5f;  // a slot never used: half, so that a delay or a reverb does not take the sound's place
		s.fx = static_cast<uint8_t>(f);
		s.edit = 0;
		s.pos = core::INS_POST;
		say("FX %d: %s", k + 1, f == core::IFX_NONE ? "none" : core::kInsertSpecs[f].name);
		changed();
	}
	/// The effect after (d > 0) or before in the catalogue (core::insertWalk: "none"
	/// first), or the first of the next family.
	void fxStep(int k, int d, bool byFamily, bool firstOfRun) {
		if (k < 0 || k >= onde::kFxSlots)
			return;
		const int was = cur.fx.slot[k].fx;
		fxPick(k, byFamily ? core::insertJump(was, d) : core::insertStep(was, d), firstOfRun);
	}
	void fxTurn(int k, int enc, int delta, bool fine, bool firstOfRun) {
		if (k < 0 || k >= onde::kFxSlots)
			return;
		core::InsertState s = cur.fx.slot[k];
		s.edit = 0;
		if (!core::insertTurn(s, 1, enc, delta, fine)) {
			fxOwed = fxOwed || firstOfRun;
			return;
		}
		fxKeep(firstOfRun);
		cur.fx.slot[k] = s;
		changed();
	}
	void fxSet(int k, int i, float x, bool firstOfRun) {
		if (k < 0 || k >= onde::kFxSlots)
			return;
		core::InsertState& s = cur.fx.slot[k];
		const core::InsertSpec& sp = core::insertSpec(s.fx);
		if (i < 0 || i >= sp.count)
			return;
		const float to = core::InsertState::clampSetting(x, sp.p[i].steps);
		if (to == s.p[s.fx][i]) {  // at its end: no empty entry of Undo
			fxOwed = fxOwed || firstOfRun;
			return;
		}
		fxKeep(firstOfRun);
		s.p[s.fx][i] = to;
		changed();
	}
	void fxMix(int k, float x, bool firstOfRun) {
		if (k < 0 || k >= onde::kFxSlots || cur.fx.slot[k].fx == core::IFX_NONE)
			return;
		x = onde::clampf(x, 0.f, 1.f);
		if (x == cur.fx.slot[k].mix) {
			idleRun = idleRun || firstOfRun;
			return;
		}
		if (firstOfRun || idleRun)
			remember();
		cur.fx.slot[k].mix = x;
		changed();
	}
	void (*sendWhole)(const Atelier&, const core::SendTo&, uint32_t) = nullptr;  // (lisiere) the module's: SoundBus.hpp postWhole
	/// SEND: the sound to the address `to` (1.7: core/SendPlaces.hpp): to the ONDE of a machine (onde::SendBus), whole
	/// (LISIERE, another ATELIER), or as a file of the note `key`, `seconds` long, loaded there.
	void send(const core::SendTo& to, int key, float seconds) {
		if (to.way == core::SW_FILE) {
			sendFile(to, key, seconds);
			return;
		}
		const uint32_t ticket = core::SendTickets::get().next();
		const bool all = to.id < 0 && to.type == onde::SEND_ALL;
		if (sendWhole && (all || to.way == core::SW_WHOLE))
			sendWhole(*this, to, ticket);  // (lisiere) with its effects, curves' times and options
		if (sent.size() >= 16)
			sent.erase(sent.begin());
		sent.push_back({ticket, to, std::chrono::steady_clock::now() + std::chrono::seconds(3)});  // LISIERE's worker may be at a GEN
		if (to.way == core::SW_WHOLE)
			return;
		char n[24];
		soundName(n, sizeof(n));
		// (lot2012 atelier4) the files of USER 1-8 and the drawing go with it: the host plays them
		onde::SentTables& t = *sentTables;
		t = onde::SentTables();
		for (int s = 0; s < onde::kUserSlots; s++)
			t.setPath(s, userPath(s).c_str());
		if (drawnUsed()) {
			t.drawn = cur.drawn;
			t.drawnOn = 1;
		}
		onde::SendBus::get().post(cur.v, to, ticket, n, &t, cur.trim);  // (1.6) its level with it
	}
	/// To every machine of a kind (onde::SendTarget), each where it always put it: as before the addresses.
	void send(int target) {
		core::SendTo to;
		to.type = static_cast<uint8_t>(target < 0 || target >= onde::kSendTargets ? 0 : target);
		onde::sendKind(to);
		send(to, 60, 4.f);
	}
	struct Sent {
		uint32_t ticket;
		core::SendTo to;
		std::chrono::steady_clock::time_point until;
	};
	std::vector<Sent> sent;  // what no machine has answered yet
	/// (1.7) SENT is said when the machine has the sound, not before; a machine that is switched off, or gone, does not.
	void sentService() {
		for (size_t i = 0; i < sent.size();) {
			const Sent& q = sent[i];
			int place = core::kSendOpen;
			if (core::SendTickets::get().isDone(q.ticket, place)) {
				const char* const cut = std::strchr(q.to.name, ',');
				const int len = cut ? static_cast<int>(cut - q.to.name) : static_cast<int>(std::strlen(q.to.name));
				if (place == core::kSendNoRoom)
					say("%.*s: NO EMPTY TRACK, NOT SENT", len > 16 ? 16 : len, q.to.name);
				else if (q.to.place == core::kSendEmpty && place >= 0)
					say("SENT > %.*s, TRACK %d", len > 18 ? 18 : len, q.to.name, place + 1);
				else
					say("SENT > %s", q.to.name);
			}
			else if (std::chrono::steady_clock::now() >= q.until) {
				core::SendTickets::get().drop(q.ticket);
				say("%.26s: NOT TAKEN", q.to.name);
			}
			else {
				i++;
				continue;
			}
			sent.erase(sent.begin() + static_cast<std::ptrdiff_t>(i));
		}
	}
	struct SentFile {
		std::string path;
		core::SendTo to;
	};
	std::vector<SentFile> sentFiles;  // under `bench`: written, to be loaded
	std::atomic<bool> sentReady{false};  // there is one
	/// A render under way: its own engine, and a copy of the tables it reads (they are
	/// made again, or freed, between two slices).
	struct Rendering {
		std::unique_ptr<onde::Engine> e;
		std::unique_ptr<onde::OndeModels> mo;
		std::unique_ptr<onde::FxChain> fx;
		std::vector<float> gen[onde::kGenTables], drawn;
		neurotable::Table user[onde::kUserSlots];
		std::vector<float> out;
		int key = 60, at = 0, n = 0, off = 0;
		float trim = 1.f;
		std::string name;  // its file's, without the number
		bool send = false;  // (1.7) SEND's: loaded in `to` once written
		core::SendTo to;
	};
	std::unique_ptr<Rendering> rendering;
	std::deque<std::unique_ptr<Rendering>> renderNext;  // (1.7) sounds sent one after the other, each as it was
	/// The machine leaves: a file nobody would load is not made.
	void dropSends() {
		std::lock_guard<std::mutex> lock(bench);
		renderNext.clear();
		if (rendering && rendering->send)
			rendering.reset();
	}
	// --- (1.4) BLEND (Blender.hpp) ------------------------------------------------------------
	Blender blend;
	int blendGives = -1, blendSlot = 0;  // what was asked of it (BO_TABLE, BO_SOUND, BO_WAV), given once it is made
	uint32_t blendKeySeen = 0;
	std::chrono::steady_clock::time_point blendStill;
	static constexpr int kBlendKey = 48;  // the note a place SOUND is played on
	uint32_t curKey() const {
		uint32_t k = cur.drawn.key() ^ 2166136261u;
		auto add = [&k](const void* p, size_t n) {
			const uint8_t* b = static_cast<const uint8_t*>(p);
			for (size_t i = 0; i < n; i++) k = (k ^ b[i]) * 16777619u;
		};
		add(cur.v, sizeof(cur.v)), add(cur.user, sizeof(cur.user)), add(cur.opt, sizeof(cur.opt));
		for (const core::InsertState& s : cur.fx.slot) add(&s.fx, sizeof(s.fx)), add(&s.mix, sizeof(s.mix)), add(s.p[s.fx], sizeof(s.p[s.fx]));
		return k;
	}
	void blendServe(const Ask& a) {
		blend.trouble.clear();
		switch (a.a) {
			case BO_KNOB: blend.set(a.b, a.x); break;
			case BO_PICK: blend.pick(a.b, a.p); break;
			case BO_SWAP: blend.swap(); break;
			case BO_DICE: blend.dice(a.seed); break;
			case BO_TABLE: case BO_SOUND: case BO_WAV: blendGives = a.a, blendSlot = a.b; break;
			case BO_OPEN:
				if (blend.open == (a.p != 0)) break;
				blend.open = a.p != 0;
				if (blend.open) blend.list();  // each time: files come and go
				break;
			case BO_TAKEN: {
				const std::string path = freshFile("TAKE");
				const size_t n = blend.takenFrames();
				std::vector<float> lr(blend.taken.get(), blend.taken.get() + 2 * n);
				for (float& v : lr) v *= 10.f;
				if (writeWav(path, std::move(lr), sr)) {
					blend.list(), blend.put(blend.takeFor, BP_FILES, path);
					say("%s: %.2f s of the rack", blend.takeFor ? "B" : "A", static_cast<double>(n / sr));
				}
				else say("TAKE: not written");
				blend.take = Blender::TK_OFF;
				break;
			}
			default: break;
		}
	}
	/// The UI thread (a menu, a drop): `path` into A or B.
	void blendFile(int which, const std::string& path) {
		std::lock_guard<std::mutex> lock(bench);
		blend.put(which, BP_FILES, path);
	}
	/// The first name no file has, in the renders' folder: NAME_001.wav.
	std::string freshFile(const std::string& name) const {
		std::error_code ec;
		std::string path;
		char n[16];
		for (int k = 1; k < 10000; k++) {
			std::snprintf(n, sizeof(n), "_%03d.wav", k);
			path = renderDir + "/" + name + n;
			if (!std::filesystem::exists(std::filesystem::u8path(path), ec)) break;
		}
		return path;
	}
	std::string blendName() const {
		std::string n = blend.place[0].name().substr(0, 14) + "+" + blend.place[1].name().substr(0, 14);
		for (char& c : n)
			if (std::strchr("\\/:*?\"<>|", c) || static_cast<unsigned char>(c) < 32) c = '-';
		while (!n.empty() && (static_cast<unsigned char>(n.back()) & 0xC0u) == 0x80u) n.pop_back();  // a letter cut in two
		if (!n.empty() && static_cast<unsigned char>(n.back()) >= 0xC0u) n.pop_back();
		return n;
	}
	/// The worker, `bench` free: the two sounds read or rendered, melted, heard, given.
	void blendService() {
		std::shared_ptr<const Blender::Sound> s[2];
		int kind[2];
		std::string path[2], why;
		std::unique_ptr<Rendering> ren;
		core::blend::Settings set;
		uint32_t job;
		const float rate = sr;
		{
			std::lock_guard<std::mutex> lock(bench);
			blend.sweep();
			if (blend.result && blend.result->sound.rate != static_cast<double>(rate)) {  // the card has changed its rate: read again
				for (auto& p : blend.place) p.sound.reset();
				blend.result.reset(), blend.ready = false, blend.changed();
			}
			const bool mine = blend.place[0].pick == BP_SOUND || blend.place[1].pick == BP_SOUND;
			if (blend.open && mine) {  // the sound of ATELIER moved, and stands still
				const uint32_t k = curKey();
				const auto now = std::chrono::steady_clock::now();
				if (k != blendKeySeen) blendKeySeen = k, blendStill = now;
				else if (k != blend.soundKey && std::chrono::duration<double>(now - blendStill).count() > 0.25) {
					for (auto& p : blend.place) if (p.pick == BP_SOUND) p.sound.reset();
					blend.changed();
				}
			}
			if (blend.asked == blend.made || (!blend.open && blend.hearNext < 0 && blendGives < 0)) {
				blendGive();
				return;
			}
			job = blend.asked, set = blend.settings();
			for (int k = 0; k < 2; k++) kind[k] = blend.place[k].pick, path[k] = blend.place[k].path, s[k] = blend.place[k].sound;
			if ((!s[0] && kind[0] == BP_SOUND) || (!s[1] && kind[1] == BP_SOUND)) syncDrawn(), blend.soundKey = blendKeySeen = curKey(), ren = renderStart(kBlendKey, 1.f, 1.6f, rate);
			blend.busy = true;
		}
		std::shared_ptr<const Blender::Sound> own;
		if (ren) {
			renderSome(*ren, 0.0);
			auto x = std::make_shared<Blender::Sound>();
			x->rate = rate, x->l.resize(static_cast<size_t>(ren->n)), x->r.resize(x->l.size());
			for (size_t i = 0; i < x->l.size(); i++) x->l[i] = 0.1f * ren->out[2 * i], x->r[i] = 0.1f * ren->out[2 * i + 1];
			own = x;
		}
		std::shared_ptr<core::blend::Result> r;
		for (int k = 0; k < 2; k++)
			if (!s[k]) s[k] = kind[k] == BP_SOUND ? own : blend.load(kind[k], path[k], rate, why);
		if (s[0] && s[1]) r = std::make_shared<core::blend::Result>(core::blend::make(*s[0], *s[1], set));
		std::lock_guard<std::mutex> lock(bench);
		for (int k = 0; k < 2; k++)
			if (blend.place[k].pick == kind[k] && blend.place[k].path == path[k]) blend.place[k].sound = s[k];
		blend.made = job, blend.busy = false, blend.result = r, blend.ready = r != nullptr;
		if (r) {
			blend.locks = r->followed;
			blend.hand(*s[0], *s[1], r->sound, blend.hearNext);
		}
		else {
			blend.trouble = why;
			say("BLEND: %.30s", why.empty() ? "not read" : why.c_str());
		}
		blend.hearNext = -1;
		blendGive();
	}
	/// ATELIER is about to play the blend: a place that held its sound keeps the one it had, as a file. (Else the next
	/// blend would be made of this one.)
	void blendKeep() {
		for (auto& p : blend.place) {
			if (p.pick != BP_SOUND || !p.sound) continue;
			const Blender::Sound& x = *p.sound;
			std::vector<float> lr(2 * x.l.size());
			for (size_t i = 0; i < x.l.size(); i++) lr[2 * i] = 10.f * x.l[i], lr[2 * i + 1] = 10.f * (x.r.empty() ? x.l[i] : x.r[i]);
			const std::string path = freshFile("SOUND");
			if (writeWav(path, std::move(lr), static_cast<float>(x.rate))) p.pick = BP_FILES, p.path = Blender::proper(path);
		}
		blend.list();
	}
	void blendGive() {
		if (blendGives < 0 || blend.asked != blend.made) return;
		const int what = blendGives;
		blendGives = -1;
		if (!blend.result) { say("BLEND: nothing to give"); return; }
		const core::blend::Result& r = *blend.result;
		if (what == BO_WAV) {
			std::vector<float> lr(2 * r.sound.l.size());
			for (size_t i = 0; i < r.sound.l.size(); i++) lr[2 * i] = 10.f * r.sound.l[i], lr[2 * i + 1] = 10.f * (r.sound.r.empty() ? r.sound.l[i] : r.sound.r[i]);
			const std::string path = freshFile("BLEND_" + blendName());
			if (!writeWav(path, std::move(lr), static_cast<float>(r.sound.rate))) { say("BLEND: not written"); return; }
			blend.list();
			say("WAV %.34s", Blender::stem(path).c_str());
			return;
		}
		if (r.table.empty()) { say("A has no pitch: no table, a WAV only"); return; }
		const std::string folder = shelf->folder();
		if (folder.empty()) { say("BLEND: no folder for the tables"); return; }
		std::string path;
		std::error_code ec;
		std::filesystem::create_directories(std::filesystem::u8path(folder), ec);
		for (int k = 1; k < 10000; k++) {
			path = folder + "/BLEND " + blendName() + " " + std::to_string(k) + ".wav";
			if (!std::filesystem::exists(std::filesystem::u8path(path), ec)) break;
		}
		if (!writeCycles(path, r.table)) { say("BLEND: table not written"); return; }
		scanFiles();
		blendKeep();
		const int slot = blendSlot < 0 || blendSlot >= onde::kUserSlots ? 0 : blendSlot;
		userSet(slot, path);
		if (what != BO_SOUND) {
			say("USER %d plays the blend", slot + 1);
			return;
		}
		blendSound(slot, r);  // the same entry of Undo
		anchorHere();
		changed();
		const int key = static_cast<int>(std::lround(69.0 + 12.0 * std::log2(std::max(8.f, r.hz) / 440.0)));
		static const char* const kNotes[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
		say("The whole sound: play %s%d", kNotes[((key % 12) + 12) % 12], key / 12 - 1);
	}
	/// ATELIER's sound made the blend itself: its table going by once, the fall of its pitch, its loudness.
	void blendSound(int slot, const core::blend::Result& r) {
		initSound(cur);
		Dice d(1u);
		fams::Kit k{cur.v, d};
		cur.v[onde::oscP(0, onde::OP_TABLE)] = static_cast<float>(onde::kTables + slot);
		cur.v[onde::oscP(0, onde::OP_LEVEL)] = 0.8f;
		cur.v[onde::oscP(0, onde::OP_POS)] = 0.5f;
		// A fall as an envelope draws it, (1 - t / T) ^ p: the T and the p nearest to what was heard
		auto fit = [](const std::vector<float>& x, float top, float& T, float& p) {
			double best = 1e30;
			for (int i = 0; i < 48; i++)
				for (int j = 0; j <= 16; j++) {
					const double t = 0.02 * std::pow(200.0, i / 47.0), q = std::pow(2.0, 2.0 * (j - 8) / 8.0);
					double e = 0.0;
					for (size_t n = 0; n < x.size(); n++) {
						const double at = 0.005 * n / t, y = at < 1.0 ? std::pow(1.0 - at, q) : 0.0, w = x[n] / top - y;
						e += w * w;
					}
					if (e < best) best = e, T = static_cast<float>(t), p = static_cast<float>(0.5 * std::log2(q));
				}
		};
		float T = 0.3f, c = 0.5f;
		fit(r.loud, 1.f, T, c);
		k.shot(T, c, 0.f);
		const float up = r.fall.empty() ? 0.f : std::min(60.f, *std::max_element(r.fall.begin(), r.fall.begin() + static_cast<long>(std::min<size_t>(4, r.fall.size()))));
		if (up > 0.5f) {
			fit(r.fall, up, T, c);
			k.env(2, 0.f, T, 0.f, T, c);
			k.pitch(onde::SRC_ENV3, up);
		}
		if (r.cycles > 1) {
			k.lfo(1, onde::SH_SAW, 1.f / std::max(0.05f, r.seconds), onde::LM_ONESHOT);
			k.link(onde::SRC_LFO2, onde::oscP(0, onde::OP_POS), 0.5f);
		}
		// (1.6) As loud as it was heard on the page (a crest of 5 V), a long one held under it: the bare table came 7 to
		// 9 dB lower. The blend itself is what is measured, its table not being read yet, at its crest in the engine.
		levelmatch::KWeight kw;
		kw.setRate(static_cast<float>(r.sound.rate));
		const float crest = std::max(1e-6f, std::max(core::blend::top(r.sound.l), core::blend::top(r.sound.r)));
		const size_t hop = std::max<size_t>(1, static_cast<size_t>(0.05 * r.sound.rate));
		double part[4] = {}, best = 0.0;
		for (size_t i = 0, h = 0; i < r.sound.l.size() || h < 4; h++) {
			double sum = 0.0;
			for (size_t q = 0; q < hop; q++, i++) {
				const float y = kw.process(i < r.sound.l.size() ? r.sound.l[i] * kBare / crest : 0.f);
				sum += static_cast<double>(y) * y;
			}
			part[h % 4] = sum / static_cast<double>(hop);
			best = std::max(best, 0.25 * (part[0] + part[1] + part[2] + part[3]));
		}
		const float loud = static_cast<float>(std::sqrt(best));
		cur.trim = onde::clampf(std::min(loud > 1e-4f ? 2.f * kGenVolts / loud : 1.f, 5.f / kBare), 0.25f, 6.f), cur.match = 0;
	}
	static constexpr float kBare = 1.9f;  // volts, the crest of a table at LEVEL 80 %

#ifdef PUSHRACK_APP
	// --- (app) the tables of the three oscillators, for the page: nine waves of each along Position --------
	static constexpr int kWaveRows = 9, kWavePts = 48;
	struct Waves {
		std::atomic<bool> looked{false};  // the page shows them: to be read again
		std::mutex ink;
		int8_t y[onde::kOsc][kWaveRows][kWavePts] = {};  // -100..100, the tallest wave of a table at 100
	} waves;
	/// As Engine::tableBase, for the worker.
	const float* waveTable(int t, int& frames, const onde::Layout*& lay) const {
		frames = onde::kFrames;
		lay = &onde::houseLayout();
		if (t >= onde::kTableDrawnAt)
			return drawnBuilt ? drawnTab.live() : nullptr;
		if (t >= onde::kTableGenAt)
			return tables->live((t - onde::kTableGenAt) % onde::kGenTables);
		if (t >= onde::kTableMoreAt)
			return onde::Bank::get().table(onde::bankTableOf(t));
		if (t >= onde::kTables) {
			const neurotable::Table* u = shelf->raw((t - onde::kTables) % onde::kUserSlots);
			if (u && u->frames > 0) {
				frames = u->frames;
				lay = &onde::neuroLayout();
				return u->base();
			}
			t = 0;  // an empty USER slot plays ANALOG
		}
		return onde::Bank::get().table(t < 0 ? 0 : t);
	}
	/// The worker's: it is the one that makes these tables and frees them.
	void wavesService() {
		if (!waves.looked.exchange(false))
			return;
		int8_t y[onde::kOsc][kWaveRows][kWavePts] = {};
		{
			std::lock_guard<std::mutex> lock(bench);
			for (int k = 0; k < onde::kOsc; k++) {
				int frames = 0;
				const onde::Layout* lay = nullptr;
				const float* base = waveTable(static_cast<int>(std::lround(cur.v[onde::oscP(k, onde::OP_TABLE)])), frames, lay);
				if (!base || !lay || frames < 1)
					continue;
				float v[kWaveRows][kWavePts], top = 1e-6f;
				for (int r = 0; r < kWaveRows; r++) {
					const float* c = base + static_cast<size_t>(r * (frames - 1) / (kWaveRows - 1)) * static_cast<size_t>(lay->frame) + lay->off[0];
					for (int i = 0; i < kWavePts; i++) {
						v[r][i] = c[i * lay->len[0] / kWavePts];
						top = std::max(top, std::fabs(v[r][i]));
					}
				}
				for (int r = 0; r < kWaveRows; r++)
					for (int i = 0; i < kWavePts; i++)
						y[k][r][i] = static_cast<int8_t>(std::lround(100.f * v[r][i] / top));
			}
		}
		std::lock_guard<std::mutex> lock(waves.ink);
		std::memcpy(waves.y, y, sizeof(y));
	}
#endif

	// --- (1.6) IMAGE (Imager.hpp) -------------------------------------------------------------
	Imager image;
	void imageServe(const Ask& a) {
		switch (a.a) {
			case IO_GEN: image.gen(a.seed), say("IMAGE %s", imagesound::kKindNames[image.lastKind()]); break;
			case IO_MUTATE: image.mutate(a.seed), say("IMAGE: moved"); break;
			case IO_UNDO: say(image.back(false) ? "IMAGE: undone" : "IMAGE: nothing to undo"); break;
			case IO_REDO: say(image.back(true) ? "IMAGE: redone" : "IMAGE: nothing to redo"); break;
			case IO_CLEAR: image.clear(), say("IMAGE: black, Undo brings it back"); break;
			case IO_NEGATIVE: image.negative(); break;
			case IO_TABLE: case IO_SOUND: case IO_WAV: image.gives = a.a, image.slot = a.b; break;
			default: break;
		}
	}
	/// UI thread (a menu): the same as a pad.
	void imageAsk(int op, int slot = 0, uint32_t seed = 0) {
		Ask a;
		a.kind = A_IMAGE, a.a = static_cast<uint8_t>(op), a.b = static_cast<uint8_t>(slot), a.seed = seed;
		std::lock_guard<std::mutex> lock(bench);
		imageServe(a);
	}
	/// The worker, `bench` free: a file read, the picture made a sound, heard, given.
	void imageService() {
		image.sweep();
		std::string path;
		{
			std::lock_guard<std::mutex> lock(image.ink);
			path.swap(image.wanted);
		}
		if (!path.empty()) {
			Imager::Raw raw;
			std::string why;
			const bool ok = image.read && image.read(path, raw, why) && raw.w > 0 && raw.h > 0;
			if (ok) image.place(raw);
			std::lock_guard<std::mutex> lock(bench);
			if (ok) say("IMAGE %.32s", Blender::stem(path).c_str());
			else say("IMAGE: %.30s", why.empty() ? "not read" : why.c_str());
		}
		const float rate = sr, bar = image.barSeconds.load();
		const int notes = image.scale.load();
		const bool wants = image.up.load() || image.hearNext.load() || image.gives >= 0;
		if (!wants) return;
		if (image.result && (rate != image.rateMade || (image.knob[IK_LENGTH].load() >= kImageBars && std::fabs(bar - image.barMade) > 0.005f * bar)
		                     || (image.knob[IK_KEY].load() > 0.5f && notes != image.scaleMade)))
			image.result.reset(), image.changed(false);  // the card, the tempo or the key has changed
		const uint32_t job = image.asked.load();
		if (job == image.made.load()) {
			if (image.hearNext.exchange(false)) image.hear();
			if (image.gives < 0) return;
			std::lock_guard<std::mutex> lock(bench);
			imageGive();
			return;
		}
		const auto now = std::chrono::steady_clock::now();
		if (job != image.seen) image.seen = job, image.still = now;
		auto since = [&now](std::chrono::steady_clock::time_point t) { return std::chrono::duration<double>(now - t).count(); };
		if (since(image.still) < 0.06 && since(image.worked) < 0.3) return;  // a hand is turning: three times a second
		image.busy = true;
		imagesound::Picture p;
		{
			std::lock_guard<std::mutex> lock(image.ink);
			p = image.pic;
		}
		auto r = std::make_shared<imagesound::Result>(imagesound::make(p, image.settings(rate)));
		image.rateMade = rate, image.barMade = bar, image.scaleMade = notes;
		image.silent = r->empty;
		if (!r->empty) image.hand(r->sound, image.hearNext.exchange(false));
		else image.hearNext = false, image.stop();
		image.result = r, image.made = job, image.busy = false, image.worked = std::chrono::steady_clock::now();
		std::lock_guard<std::mutex> lock(bench);
		imageGive();
	}
	void imageGive() {
		if (image.gives < 0 || image.asked.load() != image.made.load() || !image.result) return;
		const int what = image.gives;
		image.gives = -1;
		const imagesound::Result& r = *image.result;
		if (r.empty) { say("IMAGE: black, draw or GEN"); return; }
		if (what == IO_WAV) {
			std::vector<float> lr(2 * r.sound.l.size());
			for (size_t i = 0; i < r.sound.l.size(); i++) lr[2 * i] = 10.f * r.sound.l[i], lr[2 * i + 1] = 10.f * r.sound.r[i];
			const std::string path = freshFile("IMAGE");
			if (!writeWav(path, std::move(lr), static_cast<float>(r.sound.rate))) { say("IMAGE: not written"); return; }
			blend.list();
			say("WAV %.34s", Blender::stem(path).c_str());
			return;
		}
		const std::string folder = shelf->folder();
		if (folder.empty()) { say("IMAGE: no folder for the tables"); return; }
		std::string path;
		std::error_code ec;
		std::filesystem::create_directories(std::filesystem::u8path(folder), ec);
		for (int k = 1; k < 10000; k++) {
			path = folder + "/IMAGE " + std::to_string(k) + ".wav";
			if (!std::filesystem::exists(std::filesystem::u8path(path), ec)) break;
		}
		if (!writeCycles(path, r.table)) { say("IMAGE: table not written"); return; }
		scanFiles();
		const int slot = image.slot < 0 || image.slot >= onde::kUserSlots ? 0 : image.slot;
		userSet(slot, path);
		if (what != IO_SOUND) {
			say("USER %d plays the picture", slot + 1);
			return;
		}
		imageSound(slot, r);  // the same entry of Undo
		anchorHere();
		changed();
		say("ATELIER plays the picture: hold a note");
	}
	/// ATELIER's sound made the picture: a note held goes over it once, from left to right, and stays on its last column.
	void imageSound(int slot, const imagesound::Result& r) {
		initSound(cur);
		Dice d(1u);
		fams::Kit k{cur.v, d};
		cur.v[onde::oscP(0, onde::OP_TABLE)] = static_cast<float>(onde::kTables + slot);
		cur.v[onde::oscP(0, onde::OP_LEVEL)] = 0.8f;
		cur.v[onde::oscP(0, onde::OP_POS)] = 0.5f;
		k.env(0, 0.004f, 0.3f, 1.f, 0.25f);
		k.lfo(1, onde::SH_SAW, 1.f / std::max(0.05f, r.seconds), onde::LM_ONESHOT);
		k.link(onde::SRC_LFO2, onde::oscP(0, onde::OP_POS), 0.5f);
		cur.trim = onde::clampf(std::min(r.loud > 1e-4f ? kGenVolts / (kBare * r.loud) : 1.f, kOwnCrest / kBare), 0.25f, 6.f), cur.match = 0;
	}
	/// RENDER: the sound played on `key`, `seconds` long (held 70 %), into a WAV of renderDir. Begun
	/// here, a slice at each service() (the asks and a save of the patch go in between).
	void renderFile(int key, float seconds) {
		if (rendering) {
			say("RENDER: busy, wait for its file");
			return;
		}
		if (renderDir.empty()) {
			say("RENDER: no folder");
			return;
		}
		rendering = renderNamed(key, seconds);
	}
	std::unique_ptr<Rendering> renderNamed(int key, float seconds) const {
		seconds = onde::clampf(seconds, 0.5f, 30.f);
		auto r = renderStart(key, 0.7f * seconds, seconds, 48000.f);
		r->name = std::string("ATELIER_") + kStyleNames[style] + "_" + kFamilyNames[family];
		return r;
	}
	/// (1.7) SEND to a machine that plays files: RENDER's file, then loaded at its place.
	void sendFile(const core::SendTo& to, int key, float seconds) {
		if (renderDir.empty()) {
			say("SEND: no folder for the WAV");
			return;
		}
		if (renderNext.size() >= 3) {
			say("SEND: busy, again in a moment");
			return;
		}
		syncDrawn();
		auto r = renderNamed(key, seconds);
		r->send = true;
		r->to = to;
		if (rendering)
			renderNext.push_back(std::move(r));
		else
			rendering = std::move(r);
		say("WAV > %.32s", to.name);
	}

	/// GEN: a sound of family `fam` in style `st` from `sd` (the same three, the same sound).
	/// (atgen) `set`: the settings of GEN; what it keeps is the sound's now.
	void gen(int st, int fam, uint32_t sd, float dose = 0.f, const GenSet& set = GenSet(), int law = kDrawLaw1, bool notes = false) {
		rememberSlot(active, notes, true);
		const Sound was = cur;
		auto kept = keptNow(set);
		style = st < 0 || st >= kStyles ? 0 : st;
		family = fam < 0 || fam >= kFamilies ? 0 : fam;
		seed = sd;
		recipeNow = draw(cur, style, family, seed, 1.f + 1.2f * dose, dose, set, kept.get());
		if (law >= kDrawLaw2)
			force(cur, family, set);
		levelAsk(cur, family, was, set);
		log(G_GEN, dose, set, kept, law);
		changed();
	}
	/// (atgen) INIT, a sound made by hand from nothing: OSC 1 alone, ANALOG's pure saw, both
	/// filters off, no link, no effect, no fold, no drift, ENV 1 open (Sustain 100 %). What
	/// stays: Tune, Quality, the tables USER and DRAWN, the family and the style.
	/// `locks`: the surface takes the locks off the pattern's steps too (they would colour the
	/// saw again); the same entry of Undo brings both back.
	void init(bool locks = false) {
		rememberSlot(active, locks, true);
		initSound(cur);
		log(G_INIT);
		changed();
	}
	static void initSound(Sound& s) {
		Sound out;
		for (int p = 0; p < onde::P_COUNT; p++)
			out.v[p] = onde::keptParam(p) && p != onde::P_LINK ? s.v[p] : onde::params()[p].def;
		for (int i = 0; i < onde::kLinks; i++)
			genset::clearLinkOf(out.v, i);
		for (int k = 1; k < onde::kOsc; k++)
			out.v[onde::oscP(k, onde::OP_LEVEL)] = 0.f;
		out.v[onde::oscP(0, onde::OP_TABLE)] = 0.f;
		out.v[onde::oscP(0, onde::OP_POS)] = 0.5f;  // SAW, pure (P_SHAPES 1)
		for (int f = 0; f < 2; f++) {
			out.v[onde::filtP(f, onde::FP_TYPE)] = onde::F_OFF;
			out.v[onde::filtP(f, onde::FP_ENVAMT)] = 0.f;
		}
		out.v[onde::envP(0, 2)] = 1.f;
		out.v[onde::P_DRIFT] = 0.f;
		std::memcpy(out.user, s.user, sizeof(out.user));
		out.drawn = s.drawn;
		out.opt[OPT_OVERSAMPLE] = s.opt[OPT_OVERSAMPLE];
		s = out;
	}
	/// (atgen) The sound KEEP takes parts of (null: nothing kept).
	std::shared_ptr<const Sound> keptNow(const GenSet& set) const { return set.keep ? std::make_shared<const Sound>(cur) : nullptr; }
	/// (corrfiltres) SCREAM and SYNTHI drawn or moved by the dice: their RESO under their own
	/// whistle, unless it was higher before (`was`, null: a new sound).
	static void tameReso(float* v, const float* was) {
		for (int f = 0; f < 2; f++) {
			const int t = static_cast<int>(std::lround(v[onde::filtP(f, onde::FP_TYPE)])) - onde::F_MODEL;
			const int m = t == racine::FT_SCREAM ? core::OF_SCREAM : t == racine::FT_SYNTHI ? core::OF_SYNTHI : core::OF_OWN;
			float& r = v[onde::filtP(f, onde::FP_RESO)];
			r = core::genfilter::drawnReso(m, was ? was[onde::filtP(f, onde::FP_RESO)] : 0.f, r);
		}
	}
	/// (1.6) The force of a note in a sound GEN draws (law 2). Vel>Amp stayed at 50 % for every family:
	/// force 40 played 1.9 to 3.4 dB under force 100, as bright. The volume goes as far as VEL>VOL does
	/// elsewhere (core/VelVol.hpp): -5.6 dB for a bass, -7.2 for a lead and what is struck or plucked,
	/// -4.8 for what is held; a low-pass closes by an octave and a half. At force 100, the sound drawn.
	static void force(Sound& s, int fam, const GenSet& set) {
		// and a tail that ends: RAINMAKR's comb, drawn above its middle, howled for ever on some of its types (1.3 V)
		for (auto& x : s.fx.slot)
			if (x.fx == core::IFX_RAIN && !set.keeps(KEEP_FX))
				x.p[core::IFX_RAIN][5] = std::min(0.5f, x.p[core::IFX_RAIN][5]);
		float* v = s.v;
		const bool struck = fam == FAM_ZAP || fam == FAM_PERC || fam == FAM_HIT || fam == FAM_STAB;
		if (fams::own(fam) && !struck)
			return;  // a siren, a riser, a drone: no touch in them
		if (!set.keeps(KEEP_ENV))
			v[onde::P_VELAMP] = fam == onde::R_BASS || struck ? 0.83f
			                    : fam == onde::R_PAD || fam == onde::R_STRINGS || fam == onde::R_TEXTURE || fam == onde::R_FX ? 0.75f : 0.95f;
		if (set.keeps(KEEP_MOD) || set.keeps(KEEP_FILTER) || !genset::lowpass(v, 0))
			return;
		const int to = onde::destOf(onde::filtP(0, onde::FP_CUTOFF));
		const float want = 0.32f * std::min(1.f, 0.01f * static_cast<float>(set.k[GK_MOD]));
		float& cut = v[onde::filtP(0, onde::FP_CUTOFF)];
		bool room = false;
		for (int i = 0; i < onde::kLinks; i++) {
			room = room || genset::at(v, onde::linkP(i, onde::LK_SRC)) == onde::SRC_OFF;
			if (genset::at(v, onde::linkP(i, onde::LK_SRC)) == onde::SRC_VEL && genset::at(v, onde::linkP(i, onde::LK_DST)) == to) {
				float& amount = v[onde::linkP(i, onde::LK_AMT)];
				if (amount <= 0.f || amount >= want)
					return;
				cut = onde::clampf(cut - (want - amount) * (100.f / 127.f), 0.f, 1.f);
				amount = want;
				return;
			}
		}
		if (!room || want < 0.01f)
			return;
		Dice none(1u);
		fams::Kit k{v, none};
		k.link(onde::SRC_VEL, onde::filtP(0, onde::FP_CUTOFF), want);
		cut = onde::clampf(cut - want * (100.f / 127.f), 0.f, 1.f);
	}
	/// MUTATE: ONDE's MUTATE (its dice of before on its params), the effects' mixes moved,
	/// an effect drawn again in its family now and then. (1.6) As loud as the sound it started from
	/// (its filter alone moved it by 10 dB and more), GEN's ear goes on; one 12 dB weaker, or more than its
	/// gain can give back, is drawn again: as far, then with half the amount, then a quarter.
	void mutate(float amount, uint32_t sd) {
		remember();
		seed = sd;
		const Sound was = cur;
		const double before = loudness(was, family);
		double after = before;
		float dose = amount;
		const double most = std::max(6.f, was.trim);
		for (int turn = 0; turn < 4; turn++) {
			if (turn > 1)
				dose *= 0.5f;
			auto e = scratch(was);
			e->mutate(sd + 0x9E3779B9u * static_cast<uint32_t>(turn), dose);
			tameReso(e->v, was.v);
			std::memcpy(cur.v, e->v, sizeof(cur.v));
			after = loudness(cur, family);
			if (before < 1e-3 || (after > 0.25 * before && was.trim * before <= most * after))
				break;
		}
		if (before > 1e-3 && after > 1e-4) {
			cur.trim = onde::clampf(cur.trim * static_cast<float>(before / after), std::min(0.25f, cur.trim), std::max(6.f, cur.trim));
			if (cur.match && !cur.hand && !fams::own(family)) {
				cur.match = ++matchN & 0x7FFFFFFFu;
				cur.settled = 0;
			}
			else
				cur.match = 0;
		}
		Dice d(sd ^ 0x3C6EF372u);
		for (int k = 0; k < onde::kFxSlots; k++) {
			core::InsertState& s = cur.fx.slot[k];
			if (s.fx == core::IFX_NONE)
				continue;
			s.mix = onde::clampf(s.mix + (d.uni() - 0.5f) * 0.4f * amount, 0.1f, 0.9f);
			if (d.chance(0.25f * amount))
				onde::fxDice(cur.fx, k, core::kInsertSpecs[s.fx].family, insRoleOf(family), d.next());
		}
		log(G_MUTATE, amount);
		changed();
	}
	/// LIBERTÉ: anything — a family and a style thrown, every option of ATELIER more likely.
	void liberte(uint32_t sd, const GenSet& set = GenSet(), int law = kDrawLaw1) {
		remember();
		const Sound was = cur;
		auto kept = keptNow(set);
		Dice d(sd ^ 0x7F4A7C15u);
		style = d.below(kStyles);
		family = d.below(kFamilies);
		seed = sd;
		recipeNow = draw(cur, style, family, seed, 2.2f, 0.f, set, kept.get());
		if (law >= kDrawLaw2)
			force(cur, family, set);
		levelAsk(cur, family, was, set);
		log(G_LIBERTE, 0.f, set, kept, law);
		changed();
	}
	/// A param turned by hand (an encoder): Undo keeps the sound before the first turn of a run.
	void edit(int p, float x, bool firstOfRun) {
		if (p < 0 || p >= onde::P_COUNT)
			return;
		if (firstOfRun) {
			remember();
			log(G_EDIT);
		}
		const onde::ParamDef& dp = onde::params()[p];
		x = onde::clampf(x, dp.lo, dp.hi);
		x = onde::shapesTurn(cur.v, p, cur.v[p], x);  // (lot2012 onde) ANALOG's Pos stops on its shapes
		x = dp.stepped ? std::round(x) : x;
		if (filterType(p) && x != cur.v[p] && !fams::own(family)) {
			if (!filterWas) {
				filterWas = std::make_unique<Sound>(cur);
				filterRef = -1.;
			}
			filterTurned = true;
		}
		cur.v[p] = x;
		if (!filterTurned)
			changed();
	}
	/// (1.6) Another filter keeps the level, as in RACINE and SPORE: from a ladder to the 303, 13 dB. 9 dB at most
	/// each way: what a high-pass takes away stays away. Against the sound the turn started from, so that a type is
	/// as loud whatever was passed on the way; once for all the notches turned since the last time (a chord is
	/// played, 0.05 s): the sound is given out after it.
	std::unique_ptr<Sound> filterWas;
	double filterRef = -1.;
	bool filterTurned = false;
	static bool filterType(int p) { return p == onde::filtP(0, onde::FP_TYPE) || p == onde::filtP(1, onde::FP_TYPE); }
	void filterLevel() {
		if (!filterTurned)
			return;
		filterTurned = false;
		if (filterRef < 0.)
			filterRef = loudness(*filterWas, family);
		if (filterRef > 1e-3) {
			const double after = loudness(cur, family);
			cur.trim = onde::clampf(filterWas->trim * onde::clampf(static_cast<float>(filterRef / std::max(1e-4, after)), 0.35f, 1.f / 0.35f), kTrimMin, kTrimMax);
			cur.match = 0;  // its own gain from now on: the match of its GEN would put the old one back
		}
		changed();
	}
	/// (parts D, E) A time of a point, or an option, turned: kept with the sound.
	void extra(int k, float x, bool firstOfRun) {
		if (k < 0 || k >= kExtras)
			return;
		const bool opt = k >= kExtraTimes && k < kExtraDuck;
		const int o = opt ? std::max(0, std::min(kOptMax[k - kExtraTimes], static_cast<int>(std::lround(x)))) : 0;
		float* const f = opt ? nullptr : k < kExtraTimes ? &cur.ct[k / onde::kCurvePts][k % onde::kCurvePts] : &cur.duck[k - kExtraDuck];
		if (opt ? o == cur.opt[k - kExtraTimes] : onde::clamp01(x) == *f) {  // at its end: no empty entry of Undo
			idleRun = idleRun || firstOfRun;
			return;
		}
		if (firstOfRun || idleRun) {
			remember();
			log(G_EDIT);
		}
		if (opt)
			cur.opt[k - kExtraTimes] = static_cast<uint8_t>(o);
		else
			*f = onde::clamp01(x);
		changed();
	}
	/// A source held, an encoder turned: the link from it to that param (ONDE's linkTurn).
	int linkTurn(int src, int p, float amount, bool firstOfRun) {
		auto e = scratch(cur);
		const int at = e->linkTurn(src, p, amount);
		if (!std::memcmp(cur.v, e->v, sizeof(cur.v))) {  // at its end, or no link free: no empty entry of Undo
			idleRun = idleRun || firstOfRun;
			return at;
		}
		if (firstOfRun || idleRun) {
			remember();
			log(G_EDIT);
		}
		std::memcpy(cur.v, e->v, sizeof(cur.v));
		changed();
		return at;
	}
	/// The history replayed up to step `n` (its GEN, its MUTATEs: the same sound). One entry
	/// of Undo a run of turns (`first`): sixteen notches do not push the player's sound out.
	bool replay(int n, bool first = true) {
		if (n < 0 || n >= histN || hist[n].gesture == G_EDIT)
			return false;
		const Step s = hist[n];
		const GenSet set = histSet[n];
		const std::shared_ptr<const Sound> kept = histKept[n];
		if (first || !replayRun)
			remember();
		replayRun = true;
		const Sound was = cur;
		style = s.style;
		family = s.family;
		seed = s.seed;
		if (s.gesture == G_LIBERTE)
			recipeNow = draw(cur, style, family, seed, 2.2f, 0.f, set, kept.get());
		else if (s.gesture == G_GEN)
			recipeNow = draw(cur, style, family, seed, 1.f + 1.2f * s.amount, s.amount, set, kept.get());
		else if (s.gesture == G_INIT)
			initSound(cur);
		else if (histSound[n])
			cur = *histSound[n];  // the sound of then, its effects and its level with it
		else {
			auto e = scratch(cur);
			e->mutate(s.seed, s.amount);
			tameReso(e->v, cur.v);
			std::memcpy(cur.v, e->v, sizeof(cur.v));
		}
		if (s.gesture == G_LIBERTE || s.gesture == G_GEN) {
			if (s.law >= kDrawLaw2)
				force(cur, family, set);
			levelAsk(cur, family, was, set);
		}
		changed();
		return true;
	}

	// --- (lot2012 atelier3) USER 1-8 (the worker, or a thread holding `bench`) -------------------
	/// The file of slot `s` in sound `snd` ("" = empty).
	std::string userPathOf(const Sound& snd, int s) const {
		const int id = s >= 0 && s < onde::kUserSlots ? snd.user[s] - 1 : -1;
		return id >= 0 && id < static_cast<int>(userPaths.size()) ? userPaths[static_cast<size_t>(id)] : std::string();
	}
	std::string userPath(int s) const { return userPathOf(cur, s); }
	int16_t internPath(const std::string& path) {
		if (path.empty())
			return 0;
		for (size_t i = 0; i < userPaths.size(); i++)
			if (userPaths[i] == path)
				return static_cast<int16_t>(i + 1);
		if (userPaths.size() >= 30000)
			return 0;
		userPaths.push_back(path);
		return static_cast<int16_t>(userPaths.size());
	}
	/// The shelf asked for what the sound names (the same file: nothing moves).
	void syncUser() {
		for (int s = 0; s < onde::kUserSlots; s++)
			if (cur.user[s] != userAsked[s]) {
				userAsked[s] = cur.user[s];
				shelf->restore(s, userPath(s), neurotable::CY_AUTO);
			}
	}
	/// True while an oscillator (its table or its table B) plays table choice `t`.
	bool choiceUsed(int t) const {
		for (int k = 0; k < onde::kOsc; k++)
			if (static_cast<int>(cur.v[onde::oscP(k, onde::OP_TABLE)]) == t || static_cast<int>(cur.v[onde::P_TABLEB + k]) == t)
				return true;
		return false;
	}
	/// Slot `s` holds `path` ("" = emptied), one entry of Undo; OSC 1 plays it when no
	/// oscillator plays that slot yet (heard at once). A missing file: an empty slot
	/// that keeps its name (ANALOG plays), no error.
	void userSet(int s, const std::string& path) {
		if (s < 0 || s >= onde::kUserSlots)
			return;
		remember();
		log(G_EDIT);
		cur.user[s] = internPath(path);
		userIdx[s].store(filesRead ? fileIndexOf(path) : -1, std::memory_order_relaxed);
		if (!path.empty() && !choiceUsed(onde::kTables + s)) {
			cur.v[onde::oscP(0, onde::OP_TABLE)] = static_cast<float>(onde::kTables + s);
			if (cur.v[onde::oscP(0, onde::OP_LEVEL)] < 0.05f)
				cur.v[onde::oscP(0, onde::OP_LEVEL)] = 0.7f;
		}
		changed();
		if (!path.empty())
			say("USER %d %.28s", s + 1, neurotable::stemOf(path).c_str());
	}
	/// UI thread (the menu, a drop): the same, `bench` taken.
	void userSetUi(int s, const std::string& path) {
		std::lock_guard<std::mutex> lock(bench);
		userSet(s, path);
	}
	/// The folder read (made if absent), then the plugin's tables.
	void scanFiles() {
		const std::string f = shelf->folder();
		files = f.empty() ? std::vector<std::string>() : neurotable::listFolder(f);
		for (const std::string& x : shelf->factoryFiles())
			files.push_back(x);
		filesRead = true;
		filesCount.store(static_cast<int>(files.size()), std::memory_order_release);
	}
	/// The name of file `i` of the list for the display (the folder read once).
	void peekFile(int i) {
		if (!filesRead)
			scanFiles();
		const int n = static_cast<int>(files.size());
		if (n == 0)
			std::snprintf(fileText, sizeof(fileText), "no WAV");
		else
			std::snprintf(fileText, sizeof(fileText), "%.39s", neurotable::stemOf(files[static_cast<size_t>(i < 0 ? 0 : (i >= n ? n - 1 : i))]).c_str());
		fileN.fetch_add(1, std::memory_order_release);
	}
	/// File `i` of the list (`random`: one drawn from `sd`) into slot `s`.
	void userFile(int s, int i, bool random, uint32_t sd) {
		if (!filesRead)
			scanFiles();
		const int n = static_cast<int>(files.size());
		if (n == 0) {
			say("Put WAVs in PushRack/Wavetables");
			return;
		}
		if (random) {
			Dice d(sd);
			i = d.below(n);
			if (n > 1 && files[static_cast<size_t>(i)] == userPath(s))
				i = (i + 1 + d.below(n - 1)) % n;
		}
		i = i < 0 ? 0 : (i >= n ? n - 1 : i);
		userSet(s, files[static_cast<size_t>(i)]);
		peekFile(i);
	}
	/// Where the file of slot `s` sits in the list (-1: not in it).
	int fileIndexOf(const std::string& path) const {
		for (size_t i = 0; i < files.size(); i++)
			if (files[i] == path)
				return static_cast<int>(i);
		return -1;
	}

	// --- (lot2012 atelier3) DRAWN (the worker, `bench` held) -----------------------------------
	/// True while an oscillator plays DRAWN (its table or its table B).
	bool drawnUsed() const { return choiceUsed(onde::kTableDrawnAt); }
	/// The table built again when the drawing moved (or DRAWN came into play), unless the
	/// audio thread has not taken the build before the last (then the next pass).
	void syncDrawn() {
		const uint32_t k = cur.drawn.key();
		if (drawnBuilt && k == drawnKey)
			return;
		if (!drawnBuilt && !drawnUsed())
			return;  // never played yet: no build (a machine loaded costs nothing)
		const uint32_t made = drawnMade.load(std::memory_order_relaxed);
		if (made - drawnSeen.load(std::memory_order_acquire) > 1u)
			return;
		drawnTab.build(cur.drawn);
		drawnKey = k;
		drawnBuilt = true;
		drawnMade.store(made + 1, std::memory_order_release);
	}
	/// OSC 1 on DRAWN when no oscillator plays it yet (heard at once).
	void drawnHeard() {
		if (drawnUsed())
			return;
		cur.v[onde::oscP(0, onde::OP_TABLE)] = static_cast<float>(onde::kTableDrawnAt);
		if (cur.v[onde::oscP(0, onde::OP_LEVEL)] < 0.05f)
			cur.v[onde::oscP(0, onde::OP_LEVEL)] = 0.7f;
	}
	/// A pad of DRAW TABLE: point `i` of frame `f` in view `kind` (WAVE -1..1, HARM 0..1).
	void drawPoint(int f, int kind, int i, float x, bool firstOfStroke) {
		if (f < 0 || f >= kDrawFrames || i < 0)
			return;
		if (firstOfStroke) {
			remember();
			log(G_EDIT);
		}
		Drawn& d = cur.drawn;
		if (d.kind[f] != kind)
			d.flip(f);
		if (kind == DK_HARM) {
			if (i < kDrawHarm)
				d.h[f][i] = onde::clamp01(x);
		}
		else if (i < d.points())
			d.w[f][i] = x < -1.f ? -1.f : (x > 1.f ? 1.f : x);
		if (f >= d.framesUsed())
			d.frames = static_cast<uint8_t>(f + 1);
		drawnHeard();
		changed();
	}
	/// One cycle of what OSC 1 plays at its place (its table, its Pos): `out` 512 samples.
	bool osc1Cycle(float* out) const {
		auto e = scratch(cur);
		handTables(*e);
		int frames = 0, harm0 = 0;
		const onde::Layout* lay = nullptr;
		const int t = e->iv(onde::oscP(0, onde::OP_TABLE));
		const float* base = e->tableBase(t, frames, harm0, lay);
		if (!base || !lay || frames < 1)
			return false;
		const int fr = static_cast<int>(std::lround(onde::clamp01(cur.v[onde::oscP(0, onde::OP_POS)]) * (frames - 1)));
		const float* c = base + static_cast<size_t>(fr) * static_cast<size_t>(lay->frame) + lay->off[0];
		const int len = lay->len[0];
		for (int i = 0; i < kDrawCycle; i++) {
			const double u = static_cast<double>(i) * len / kDrawCycle;
			const int j = static_cast<int>(u);
			const double t2 = u - j;
			out[i] = static_cast<float>(c[j % len] * (1.0 - t2) + c[(j + 1) % len] * t2);
		}
		return true;
	}
	/// VIEW (WAVE <> HARM), POINTS (16 / 32), FRAMES (1-4), COPY > (frame f into the
	/// next), FROM (OSC 1's shape at its place into frame f), CLEAR (frame f a sine).
	void drawOp(int op, int f, int arg) {
		if (f < 0 || f >= kDrawFrames)
			return;
		Drawn& d = cur.drawn;
		const Drawn was = d;
		switch (op) {
			case DO_VIEW: d.flip(f); break;
			case DO_POINTS: d.setPoints(arg); break;
			case DO_FRAMES: d.frames = static_cast<uint8_t>(arg < 1 ? 1 : (arg > kDrawFrames ? kDrawFrames : arg)); break;
			case DO_COPY:
				if (f + 1 >= kDrawFrames) {
					say("DRAWN: D is the last");
					return;
				}
				d.kind[f + 1] = d.kind[f];
				std::memcpy(d.w[f + 1], d.w[f], sizeof(d.w[f]));
				std::memcpy(d.h[f + 1], d.h[f], sizeof(d.h[f]));
				if (d.framesUsed() < f + 2)
					d.frames = static_cast<uint8_t>(f + 2);
				say("DRAWN: %c > %c", 'A' + f, 'A' + f + 1);
				break;
			case DO_FROM: {
				float c[kDrawCycle];
				if (!osc1Cycle(c))
					return;
				if (d.kind[f] == DK_HARM)
					Drawn::harmonicsOf(c, kDrawCycle, d.h[f]);
				else
					d.pointsFrom(f, c, kDrawCycle);
				say("DRAWN %c from OSC 1", 'A' + f);
				break;
			}
			case DO_CLEAR: {
				const Drawn fresh;
				d.kind[f] = fresh.kind[f];
				std::memcpy(d.w[f], fresh.w[f], sizeof(d.w[f]));
				std::memcpy(d.h[f], fresh.h[f], sizeof(d.h[f]));
				if (d.points() != 16)
					for (int i = 0; i < kDrawPts; i++)
						d.w[f][i] = static_cast<float>(std::sin(6.283185307179586 * i / kDrawPts));
				break;
			}
			default: return;
		}
		if (!std::memcmp(&was, &d, sizeof(Drawn)))
			return;
		Drawn now = d;
		d = was;
		remember();
		log(G_EDIT);
		d = now;
		if (op == DO_FROM || op == DO_COPY)
			drawnHeard();
		changed();
	}

	// --- the GEN tables (UI thread) --------------------------------------------------------------
	uint32_t genKey(const float* v, int g) const {
		const int b = onde::P_GENT + 4 * g;
		const uint32_t k = static_cast<uint32_t>(v[b]) * 100003u + static_cast<uint32_t>(v[b + 1]) * 7919u +
		                   static_cast<uint32_t>(v[b + 2] * 1000.f) * 31u + static_cast<uint32_t>(v[b + 3] * 1000.f) + 1u;
		return static_cast<int>(v[b]) == onde::GK_SAMPLE ? k ^ (smp.n * 0x9E3779B1u) : k;
	}
	bool tableUsed(int g) const {
		for (int k = 0; k < onde::kOsc; k++)
			if (static_cast<int>(cur.v[onde::oscP(k, onde::OP_TABLE)]) == onde::kTableGenAt + g ||
			    static_cast<int>(cur.v[onde::P_TABLEB + k]) == onde::kTableGenAt + g)
				return true;
		return false;
	}
	void buildTables() {
		for (int g = 0; g < onde::kGenTables; g++) {
			if (!tableUsed(g))
				continue;
			const uint32_t key = genKey(cur.v, g);
			if (key == builtGen[g])
				continue;
			builtGen[g] = key;
			const int b = onde::P_GENT + 4 * g;
			const int kind = static_cast<int>(cur.v[b]);
			std::vector<float> cyc;
			if (kind == onde::GK_SOUND)
				cyc = cycles();
			else if (kind == onde::GK_SAMPLE)
				cyc = sampleCycles(cur.v[b + 2], cur.v[b + 3]);
			tables->build(g, kind, static_cast<uint32_t>(cur.v[b + 1]), cur.v[b + 2], cur.v[b + 3], cyc.empty() ? nullptr : cyc.data());
			changed();
		}
	}
	/// SOUND: the sound frozen — 32 cycles of 512 samples of a render at 93.75 Hz
	/// (the GEN tables' own oscillators set back to ANALOG in that render).
	std::vector<float> cycles() const {
		Sound s = cur;
		for (int k = 0; k < onde::kOsc; k++)
			if (static_cast<int>(s.v[onde::oscP(k, onde::OP_TABLE)]) >= onde::kTableGenAt)
				s.v[onde::oscP(k, onde::OP_TABLE)] = 0.f;
		auto e = scratch(s);
		e->setSampleRate(48000.f);
		const float hz = 48000.f / onde::kGenSoundPeriod;
		e->bendSemi = static_cast<float>(12.0 * std::log2(hz / 440.0) - std::round(12.0 * std::log2(hz / 440.0)));
		e->noteOn(static_cast<int>(std::round(69.0 + 12.0 * std::log2(hz / 440.0))), 100);
		std::vector<float> out(static_cast<size_t>(onde::kFrames) * onde::kGenSoundPeriod);
		float l, r;
		for (int i = 0; i < 2400; i++)
			e->process(nullptr, l, r);
		for (size_t i = 0; i < out.size(); i++) {
			e->process(nullptr, l, r);
			out[i] = 0.5f * (l + r);
		}
		return out;
	}

	// --- (part C) a table from a sample -------------------------------------------------------
	/// The period of `x` (samples a cycle) where it is loudest: the first peak
	/// of its normalized autocorrelation between 30 Hz and 2 kHz; 0 = no pitch.
	static double pitchOf(const std::vector<float>& x, float rate) {
		const int n = static_cast<int>(x.size());
		const int win = std::min(n / 2, 4096);
		const int minLag = std::max(2, static_cast<int>(rate / 2000.f)), maxLag = std::min(win - 1, static_cast<int>(rate / 30.f));
		if (win < 64 || maxLag <= minLag)
			return 0.0;
		int at = 0;  // the loudest window
		double best = -1.0;
		for (int s = 0; s + 2 * win <= n; s += win / 2) {
			double e = 0.0;
			for (int i = 0; i < win; i++)
				e += static_cast<double>(x[s + i]) * x[s + i];
			if (e > best) {
				best = e;
				at = s;
			}
		}
		std::vector<double> nsdf(static_cast<size_t>(maxLag + 1), 0.0);
		for (int lag = minLag; lag <= maxLag; lag++) {
			double ac = 0.0, m = 0.0;
			for (int i = 0; i < win; i++) {
				const double a = x[at + i], b = x[at + i + lag];
				ac += a * b;
				m += a * a + b * b;
			}
			nsdf[lag] = m > 1e-12 ? 2.0 * ac / m : 0.0;
		}
		double top = 0.0;
		for (int lag = minLag; lag <= maxLag; lag++)
			top = std::max(top, nsdf[lag]);
		if (top < 0.5)
			return 0.0;
		for (int lag = minLag + 1; lag < maxLag; lag++)  // the first peak near the top: the period, not a multiple
			if (nsdf[lag] >= 0.9 * top && nsdf[lag] >= nsdf[lag - 1] && nsdf[lag] >= nsdf[lag + 1]) {
				const double a = nsdf[lag - 1], b = nsdf[lag], c = nsdf[lag + 1], d = a - 2.0 * b + c;
				return lag + (std::fabs(d) > 1e-12 ? 0.5 * (a - c) / d : 0.0);
			}
		return 0.0;
	}
	/// A WAV into GEN SAMPLE (UI thread, `bench` held): 20 s at most, mono. GEN 1
	/// becomes SAMPLE and OSC 1 plays it (one entry of Undo) unless a table
	/// plays SAMPLE already (`play` false: a patch read, nothing changed).
	/// False: not read (`error` says why).
	bool loadSampleHeld(const std::string& path, std::string& error, bool play = true) {
		arbhar::WavData w;
		if (!arbhar::readWav(path, w, 20.f, error))
			return false;
		if (w.frames < 256) {
			error = "too short";
			return false;
		}
		smp.mono.assign(w.frames, 0.f);
		for (size_t i = 0; i < w.frames; i++)
			smp.mono[i] = 0.5f * (w.lr[2 * i] + w.lr[2 * i + 1]);
		smp.rate = w.rate > 1000.f ? w.rate : 48000.f;
		smp.period = pitchOf(smp.mono, smp.rate);
		smp.path = path;
		const size_t slash = path.find_last_of("/\\");
		smp.name = slash == std::string::npos ? path : path.substr(slash + 1);
		smp.n++;
		if (play) {
			bool used = false;
			for (int g = 0; g < onde::kGenTables; g++)
				used = used || (static_cast<int>(cur.v[onde::P_GENT + 4 * g]) == onde::GK_SAMPLE && tableUsed(g));
			if (!used) {
				remember();
				log(G_EDIT);
				cur.v[onde::P_GENT] = static_cast<float>(onde::GK_SAMPLE);
				cur.v[onde::oscP(0, onde::OP_TABLE)] = static_cast<float>(onde::kTableGenAt);
				if (cur.v[onde::oscP(0, onde::OP_LEVEL)] < 0.05f)
					cur.v[onde::oscP(0, onde::OP_LEVEL)] = 0.7f;
			}
			if (smp.period > 0.0)
				say("SAMPLE %.0f Hz %.18s", static_cast<double>(smp.rate / smp.period), smp.name.c_str());
			else
				say("SAMPLE no pitch %.16s", smp.name.c_str());
		}
		buildTables();
		changed();
		return true;
	}
	bool loadSample(const std::string& path, std::string& error, bool play = true) {
		std::lock_guard<std::mutex> lock(bench);
		return loadSampleHeld(path, error, play);
	}
	/// The 32 cycles of GEN SAMPLE (512 samples each): one period of the sample
	/// each, from `a` (where it starts along the sample) over `b` (how far the
	/// frames spread: 0 one place, 1 the rest of the sample). A sample with no
	/// pitch: windows of 10 ms. Empty: no sample (ADDITIV plays).
	std::vector<float> sampleCycles(float a, float b) const {
		std::vector<float> out;
		const int n = static_cast<int>(smp.mono.size());
		if (n < 256)
			return out;
		const double per = smp.period > 0.0 ? smp.period : 0.01 * smp.rate;
		const double last = std::max(0.0, n - per - 2.0);
		const double from = onde::clamp01(a) * last, to = from + onde::clamp01(b) * (last - from);
		out.assign(static_cast<size_t>(onde::kFrames) * onde::kGenSoundPeriod, 0.f);
		for (int f = 0; f < onde::kFrames; f++) {
			const double start = from + (to - from) * f / (onde::kFrames - 1);
			float* c = out.data() + static_cast<size_t>(f) * onde::kGenSoundPeriod;
			for (int i = 0; i < onde::kGenSoundPeriod; i++) {
				const double t = start + per * i / onde::kGenSoundPeriod;
				const int k = std::min(n - 2, static_cast<int>(t));
				const float fr = static_cast<float>(t - k);
				c[i] = smp.mono[k] + (smp.mono[k + 1] - smp.mono[k]) * fr;
			}
			// the cycle's ends joined: a ramp takes the jump out (no click in the table)
			const float jump = c[onde::kGenSoundPeriod - 1] - c[0];
			for (int i = 0; i < onde::kGenSoundPeriod; i++)
				c[i] -= jump * (static_cast<float>(i) / onde::kGenSoundPeriod - 0.5f);
		}
		return out;
	}

	// --- rendering (UI thread) -------------------------------------------------------------------
	/// The sound played offline: `key` held `hold` seconds then let go, `total` seconds,
	/// through its effects (stereo, interleaved; for GRAINE, FORÊT SAMPLE, RÉCOLTE).
	std::vector<float> render(int key, float hold, float total, float rate) const {
		auto r = renderStart(key, hold, total, rate);
		renderSome(*r, 0.0);
		return std::move(r->out);
	}
	std::unique_ptr<Rendering> renderStart(int key, float hold, float total, float rate) const {
		auto r = std::make_unique<Rendering>();
		r->e = scratch(cur);
		r->e->setSampleRate(rate);
		r->mo = std::make_unique<onde::OndeModels>();
		r->mo->setSampleRate(rate);
		r->e->models = r->mo.get();
		r->e->bpm = eng->bpm;  // (lot8) its LFOs in time run at the rack's tempo there too
		handTables(*r->e);
		constexpr size_t house = static_cast<size_t>(onde::kFrames) * onde::kHouseFrame;
		for (int g = 0; g < onde::kGenTables; g++)
			if (const float* t = r->e->genTable[g]) {
				r->gen[g].assign(t, t + house);
				r->e->genTable[g] = r->gen[g].data();
			}
		if (const float* t = r->e->drawnTable) {
			r->drawn.assign(t, t + house);
			r->e->drawnTable = r->drawn.data();
		}
		for (int s = 0; s < onde::kUserSlots; s++)
			if (r->e->user[s]) {
				r->user[s] = *r->e->user[s];
				r->e->user[s] = &r->user[s];
			}
		r->fx = std::make_unique<onde::FxChain>();
		r->fx->setSampleRate(rate);
		r->fx->serviceUi();
		r->fx->take(cur.fx);
		r->fx->serviceUi();
		r->key = key;
		r->n = static_cast<int>(total * rate);
		r->off = static_cast<int>(hold * rate);
		r->trim = cur.trim;
		r->out.resize(static_cast<size_t>(2 * r->n));
		r->e->noteOn(key, 100);
		return r;
	}
	/// `seconds` of work on it at most (0: to its end). True: the whole of it is there.
	static bool renderSome(Rendering& w, double seconds) {
		const auto from = std::chrono::steady_clock::now();
		for (; w.at < w.n; w.at++) {
			const int i = w.at;
			if (seconds > 0.0 && (i & 63) == 63 && std::chrono::duration<double>(std::chrono::steady_clock::now() - from).count() > seconds)
				return false;
			if (i == w.off)
				w.e->noteOff(w.key);
			if ((i & 4095) == 0)
				w.fx->serviceUi();
			float l, r;
			w.e->process(nullptr, l, r);
			const float dl = l, dr = r, m = onde::clamp01(w.e->v[onde::P_FXMIX]);
			w.fx->process(l, r);
			if (m < 1.f) {  // FX MIX, as sound()
				l = dl + (l - dl) * m;
				r = dr + (r - dr) * m;
			}
			w.out[static_cast<size_t>(2 * i)] = l * w.trim;  // as it is heard
			w.out[static_cast<size_t>(2 * i + 1)] = r * w.trim;
		}
		return true;
	}
	/// 24-bit WAV, full scale 10 V (Rack's +-10 V), the tail of silence cut.
	static bool writeWav(const std::string& path, std::vector<float> lr, float rate) {
		size_t end = lr.size();
		while (end > 2 && std::fabs(lr[end - 1]) < 1e-4f && std::fabs(lr[end - 2]) < 1e-4f)
			end -= 2;
		lr.resize(end);
		std::ofstream f(std::filesystem::u8path(path), std::ios::binary);  // (corr 2212) accents, and a full disk is told
		if (!f)
			return false;
		const uint32_t frames = static_cast<uint32_t>(lr.size() / 2), data = frames * 6;
		auto u32 = [&](uint32_t x) { f.write(reinterpret_cast<const char*>(&x), 4); };
		auto u16 = [&](uint16_t x) { f.write(reinterpret_cast<const char*>(&x), 2); };
		f.write("RIFF", 4);
		u32(36 + data);
		f.write("WAVEfmt ", 8);
		u32(16);
		u16(1);
		u16(2);
		u32(static_cast<uint32_t>(rate));
		u32(static_cast<uint32_t>(rate) * 6);
		u16(6);
		u16(24);
		f.write("data", 4);
		u32(data);
		for (float x : lr) {
			float y = onde::clampf(x / 10.f, -1.f, 1.f);
			const int32_t s = static_cast<int32_t>(std::lround(y * 8388607.f));
			const uint8_t b[3] = {static_cast<uint8_t>(s), static_cast<uint8_t>(s >> 8), static_cast<uint8_t>(s >> 16)};
			f.write(reinterpret_cast<const char*>(b), 3);
		}
		f.close();
		return !f.fail();
	}
	/// The sound sent to an ONDE of another machine (CANOPÉE, RACINE, SPORE, ROSÉE):
	/// its params; what that host does not hold (RACINE's circuits, GEN tables,
	/// the effects) plays there as its fallback (LADDER, ANALOG, none).
	void sendTo(onde::Engine& host) const {
		for (int p = 0; p < onde::P_COUNT; p++)
			if (!onde::keptParam(p))
				host.v[p] = cur.v[p];
	}

	/// (lot2012 atelier3) The tables the machine holds, handed to a scratch engine (RENDER):
	/// GEN 1-2 and USER 1-8 (the worker frees a table of the shelf only in service(),
	/// this thread: the ones playing stay alive through the render).
	void handTables(onde::Engine& e) const {
		for (int g = 0; g < onde::kGenTables; g++)
			e.genTable[g] = tables->live(g);
		for (int s = 0; s < onde::kUserSlots; s++) {
			const neurotable::Table* t = shelf->raw(s);
			e.user[s] = t && t->frames > 0 ? t : nullptr;
		}
		e.drawnTable = drawnBuilt ? drawnTab.live() : nullptr;  // (lot2012 atelier3)
	}

	// --- GEN -------------------------------------------------------------------------------------
	/// A scratch engine holding sound `s` (UI thread: 1 MB on the heap).
	std::unique_ptr<onde::Engine> scratch(const Sound& s) const {
		auto e = std::make_unique<onde::Engine>();
		e->setSampleRate(sr);
		std::memcpy(e->v, s.v, sizeof(s.v));
		for (int c = 0; c < 2; c++) {  // (parts D, E) the options
			for (int i = 0; i < onde::kCurvePts; i++)
				e->curveSec[c][i] = onde::Engine::seconds(s.ct[c][i]);
			e->curveTimed[c] = s.opt[OPT_TIMEDA + c] != 0;
		}
		e->oversample = 1 << (s.opt[OPT_OVERSAMPLE] > 2 ? 2 : s.opt[OPT_OVERSAMPLE]);
		return e;
	}
	/// (lot8) One note of `s` (no effects), heard as LevelMatch hears (the K weighting): the RMS of
	/// its loudest 200 ms, and its crest. A RISER runs over its bars at four times the tempo.
	double loudest(const Sound& s, int fam, double* crest = nullptr) const {
		auto e = scratch(s);
		constexpr float rate = 48000.f;
		constexpr int kHop = 2400, kWin = 4;
		e->setSampleRate(rate);
		auto mo = std::make_unique<onde::OndeModels>();
		mo->setSampleRate(rate);
		e->models = mo.get();
		handTables(*e);
		const float beats = fams::beatsOf(s.v);
		e->bpm = beats > 0.f ? 480.f : 120.f;
		const float held = beats > 0.f ? beats * 60.f / 480.f + 0.25f
		                               : (fam == FAM_WHOOSH ? 2.6f : groupOf(fam) == 1 ? 1.6f : fam == FAM_DRONE ? 0.6f + onde::Engine::seconds(s.v[onde::envP(0, 0)]) : 2.f);
		levelmatch::Biquad shelf[2], pass[2];
		for (int c = 0; c < 2; c++) {
			shelf[c].highShelf(rate, 1681.974f, 3.999843f, 0.7071752f);
			pass[c].highPass(rate, 38.13547f, 0.5003270f);
		}
		e->noteOn(60, 100);
		double part[kWin] = {}, best = 0., top = 0.;
		const int hops = std::max(kWin, static_cast<int>(held * rate) / kHop);
		for (int h = 0; h < hops; h++) {
			double sum = 0.;
			for (int i = 0; i < kHop; i++) {
				float x[2];
				e->process(nullptr, x[0], x[1]);
				top = std::max(top, static_cast<double>(std::max(std::fabs(x[0]), std::fabs(x[1]))));
				for (int c = 0; c < 2; c++) {
					const float y = pass[c].process(shelf[c].process(x[c]));
					sum += 0.5 * static_cast<double>(y) * y;
				}
			}
			part[h % kWin] = sum / kHop;
			double w = 0.;
			for (double p : part)
				w += p / kWin;
			best = std::max(best, w);
			if (h >= kWin && !e->sounding())
				break;
		}
		if (crest)
			*crest = top;
		return std::sqrt(best);
	}
	/// RMS of 0.4 s of a chord (or a bass note) of sound `s` (no effects).
	double loudness(const Sound& s, int fam) const {
		if (fams::own(fam))
			return loudest(s, fam);
		auto e = scratch(s);
		e->setSampleRate(48000.f);
		auto mo = std::make_unique<onde::OndeModels>();
		mo->setSampleRate(48000.f);
		e->models = mo.get();
		const int keys[3] = {fam == onde::R_BASS ? 36 : 48, 55, 60};
		const int nk = fam == onde::R_BASS ? 1 : 3;
		for (int i = 0; i < nk; i++)
			e->noteOn(keys[i], 100);
		double sum = 0.0;
		float l, r;
		for (int i = 0; i < 19200; i++) {
			e->process(nullptr, l, r);
			sum += 0.5 * (static_cast<double>(l) * l + static_cast<double>(r) * r);
		}
		return std::sqrt(sum / 19200.0);
	}
	/// ONDE's GEN of before, then ATELIER's dice; `more` > 1: each option more likely (LIBERTÉ).
	/// (lot2012 atelier5) ONDE's GEN of the style's ONDE style, ATELIER's dice, then the
	/// style's colour and one of its four recipes (Styles.hpp): the recipe drawn, returned.
	/// (atgen) `set` moves what was drawn (GenSet.hpp: nothing at its defaults), `kept` = the
	/// sound whose parts KEEP keeps (null: `s`).
	int draw(Sound& s, int st, int fam, uint32_t sd, float more, float dose = 0.f, const GenSet& set = GenSet(), const Sound* kept = nullptr) const {
		if (fams::own(fam))
			return drawOwn(s, st, fam, sd, more, dose, set, kept);
		auto e = scratch(s);
		e->gen(sd, fam, ondeStyleOf(st));
		Sound out;
		out.opt[OPT_OVERSAMPLE] = s.opt[OPT_OVERSAMPLE];  // the quality chosen stays through GEN
		std::memcpy(out.duck, s.duck, sizeof(out.duck));  // (corrlis) the duck too
		std::memcpy(out.user, s.user, sizeof(out.user));  // (lot2012 atelier3) the player's files stay through GEN
		out.drawn = s.drawn;  // (lot2012 atelier3) and the table drawn
		std::memcpy(out.v, e->v, sizeof(out.v));
		const double before = loudness(out, fam);
		float* v = out.v;
		Dice d(sd ^ (static_cast<uint32_t>(st) << 20) ^ (static_cast<uint32_t>(fam) << 12));
		auto p = [&](float x) { return d.chance(std::min(0.95f, x * more)); };
		const bool wide = fam == onde::R_PAD || fam == onde::R_STRINGS || fam == onde::R_TEXTURE;
		if (wide && p(0.5f))
			v[onde::P_VOICES] = 16.f;
		if ((fam == onde::R_BASS || fam == onde::R_LEAD) && p(0.35f))
			v[onde::P_LEGATO] = 2.f;  // MONO
		for (int k = 0; k < onde::kOsc; k++) {
			if (v[onde::oscP(k, onde::OP_LEVEL)] < 0.01f)
				continue;
			if (v[onde::oscP(k, onde::OP_UNISON)] > 1.5f && p(0.35f)) {
				static const int kWide[] = {onde::UM_CHORD, onde::UM_FIFTH, onde::UM_RANDOM, onde::UM_CENTRE},
				                 kLow[] = {onde::UM_OCTAVE, onde::UM_CENTRE}, kAny[] = {onde::UM_RANDOM, onde::UM_FIFTH, onde::UM_CENTRE};
				v[onde::P_UNIMODE + k] = static_cast<float>(wide ? d.pick(kWide) : (fam == onde::R_BASS ? d.pick(kLow) : d.pick(kAny)));
			}
			if (p(k == 0 ? 0.35f : 0.15f))
				v[onde::oscP(k, onde::OP_TABLE)] = static_cast<float>(onde::kTableMoreAt + moreTableFor(fam, d));
			if (p(0.2f)) {
				v[onde::P_TABLEB + k] = static_cast<float>(d.chance(0.5f) ? d.below(onde::kTables) : onde::kTableMoreAt + moreTableFor(fam, d));
				v[onde::P_TMORPH + k] = 0.2f + 0.5f * d.uni();
			}
			if (p(0.08f)) {  // a table of its own (GEN 1)
				v[onde::oscP(k, onde::OP_TABLE)] = static_cast<float>(onde::kTableGenAt);
				v[onde::P_GENT] = static_cast<float>(d.below(onde::GK_SOUND));
				v[onde::P_GENT + 1] = static_cast<float>(d.below(10000));
				v[onde::P_GENT + 2] = d.uni();
				v[onde::P_GENT + 3] = d.uni();
			}
			if (k > 0 && p(0.08f))
				v[onde::oscP(k, onde::OP_WARP)] = onde::W_PWM;
		}
		if (v[onde::filtP(0, onde::FP_TYPE)] > 0.5f && p(0.3f))
			v[onde::filtP(0, onde::FP_TYPE)] = static_cast<float>(onde::F_MODEL + circuitOf(st, d, onde::kCircuits));
		else if (p(0.1f)) {
			v[onde::filtP(0, onde::FP_TYPE)] = onde::F_MORPH;
			v[onde::P_FMORPH] = d.uni();
		}
		if ((wide || fam == onde::R_FX) && p(0.3f)) {
			v[onde::P_NOISE] = 0.08f + 0.2f * d.uni();
			v[onde::P_NOISETYPE] = static_cast<float>(onde::kNoiseOld + d.below(onde::kNoiseAll - onde::kNoiseOld));
		}
		if (p(0.3f)) {  // LFO 5-8 on a free link: slow motion somewhere
			for (int i = 0; i < onde::kLinks; i++)
				if (static_cast<int>(v[onde::linkP(i, onde::LK_SRC)]) == onde::SRC_OFF) {
					const int l = onde::kLfos + d.below(onde::kLfosAll - onde::kLfos);
					static const int kDst[] = {onde::oscP(0, onde::OP_POS), onde::filtP(0, onde::FP_CUTOFF), onde::oscP(1, onde::OP_POS),
					                           onde::oscP(0, onde::OP_PAN), onde::oscP(0, onde::OP_WARPAMT)};
					v[onde::linkP(i, onde::LK_SRC)] = static_cast<float>(onde::lfoSource(l));
					v[onde::linkP(i, onde::LK_DST)] = static_cast<float>(onde::destOf(d.pick(kDst)));
					v[onde::linkP(i, onde::LK_AMT)] = (d.uni() - 0.5f) * 0.6f;
					v[onde::lfoP(l, onde::LF_RATE)] = 0.15f + 0.4f * d.uni();
					v[onde::lfoP(l, onde::LF_SHAPE)] = static_cast<float>(d.below(onde::SH_COUNT));
					v[onde::P_LFOSMTH + l] = 0.3f * d.uni();
					break;
				}
		}
		// (lot2012 atelier5) The style's colour and a recipe of it, from dice of their own.
		const int rc = recipeOf(st, sd);
		{
			Dice dc(sd ^ 0xC0105EEDu ^ (static_cast<uint32_t>(st) << 16) ^ (static_cast<uint32_t>(fam) << 4));
			colourSound(v, st, fam, rc, dc);
		}
		// The effects: one to three; the first the recipe's, the others the style's or the family's.
		for (auto& sl : out.fx.slot)
			sl.clear(), sl.pos = core::INS_POST;
		if (p(atelier::sty::kColour[st < 0 || st >= kStyles ? 0 : st].fxChance)) {
			const int n = 1 + d.below(3);
			for (int k = 0; k < n; k++)
				onde::fxDice(out.fx, k, k == 0 || d.chance(0.5f) ? fxOf(st, rc, k, d) : fxFamilyFor(fam, d), insRoleOf(fam), d.next(), false);
		}
		if (dose > 0.f) {
			core::Liberty liberty(dose, sd);
			for (int param : {onde::P_F1 + onde::FP_CUTOFF, onde::P_F1 + onde::FP_RESO,
			                  onde::oscP(0, onde::OP_POS), onde::oscP(0, onde::OP_DETUNE)}) {
				const auto& range = onde::params()[param];
				v[param] = liberty.pull(v[param], range.lo, range.hi);
			}
		}
		tameReso(v, nullptr);
		// The level: as loud as ONDE's GEN made it.
		const double after = loudness(out, fam);
		const float levelWas = v[onde::P_LEVEL];
		if (before > 1e-4 && after > 1e-4) {
			const float g = static_cast<float>(before / after);
			v[onde::P_LEVEL] = onde::clampf(v[onde::P_LEVEL] * std::min(3.f, std::max(0.33f, g)), 0.05f, 1.f);  // (lot2012 atelier5) the recipes move more
		}
		if (!set.neutral())
			shape(out, kept ? *kept : s, st, fam, rc, sd, set, after * static_cast<double>(v[onde::P_LEVEL] / std::max(levelWas, 1e-3f)));
		s = out;
		return rc;
	}
	/// (lot8) A sound of ATELIER's own families (Families.hpp): the recipe the seed draws, the
	/// style on it, its effects. LENGTH also changes how many bars a RISER takes.
	int drawOwn(Sound& s, int st, int fam, uint32_t sd, float more, float dose, const GenSet& set, const Sound* kept) const {
		Sound out;
		out.opt[OPT_OVERSAMPLE] = s.opt[OPT_OVERSAMPLE];
		std::memcpy(out.duck, s.duck, sizeof(out.duck));
		std::memcpy(out.user, s.user, sizeof(out.user));
		out.drawn = s.drawn;
		{
			auto e = scratch(s);
			e->defaults();
			for (int i = 0; i < onde::kLinks; i++)
				e->clearLink(i);
			std::memcpy(out.v, e->v, sizeof(out.v));
		}
		float* v = out.v;
		Dice d(sd ^ (static_cast<uint32_t>(st) << 20) ^ (static_cast<uint32_t>(fam) << 12));
		const int rc = fams::recipeOf(fam, sd);
		fams::body(v, fam, rc, sd, 0.01f * static_cast<float>(set.k[GK_LENGTH]), d);
		fams::colour(v, st, fam, more, d);
		if (dose > 0.f) {
			core::Liberty liberty(dose, sd);
			for (int param : {onde::P_F1 + onde::FP_CUTOFF, onde::P_F1 + onde::FP_RESO, onde::oscP(0, onde::OP_POS), onde::oscP(0, onde::OP_DETUNE)}) {
				const auto& range = onde::params()[param];
				v[param] = liberty.pull(v[param], range.lo, range.hi);
			}
		}
		tameReso(v, nullptr);
		genset::sane(v);
		fams::effects(out.fx, st, fam, more, d);
		// LEVEL: as loud as the others for one note; what is out of its reach is the trim's (levelAsk).
		auto level = [&]() {
			const double now = loudest(out, fam);
			v[onde::P_LEVEL] = onde::clampf(v[onde::P_LEVEL] * static_cast<float>(now > 1e-4 ? kGenVolts / now : 2.), 0.12f, 1.f);
			return now;
		};
		// Next to silent (a band that lets nothing of it through): it opens.
		for (int turn = 0; turn < 3 && level() < 0.06; turn++)
			for (int f = 0; f < 2; f++) {
				const int t = static_cast<int>(std::lround(v[onde::filtP(f, onde::FP_TYPE)]));
				if (t == onde::F_OFF)
					continue;
				if (turn == 2)
					v[onde::filtP(f, onde::FP_TYPE)] = onde::F_OFF;
				else if (genset::lowpass(v, f))
					v[onde::filtP(f, onde::FP_CUTOFF)] = onde::clampf(v[onde::filtP(f, onde::FP_CUTOFF)] + 0.15f, 0.f, 1.f);
				else
					v[onde::filtP(f, onde::FP_RESO)] *= 0.5f;
			}
		if (!set.neutral())
			shape(out, kept ? *kept : s, st, fam, rc, sd, set, loudest(out, fam));
		s = out;
		return rc;
	}
	/// (atgen) The settings of GEN on the sound drawn; `was` = the one KEEP takes its parts
	/// from. The level: as loud as GEN alone made it (`target`), both heard with GEN's envelopes (a
	/// longer attack or a shorter decay is not made louder for it).
	void shape(Sound& out, const Sound& was, int st, int fam, int rc, uint32_t sd, const GenSet& set, double target) const {
		const Sound drawn = out;
		float* v = out.v;
		auto keepOf = [&](bool env) {
			for (int p = 0; p < onde::P_COUNT; p++) {
				const int part = keepPartOf(p);
				if (part != KEEP_NONE && set.keeps(part) && (part == KEEP_ENV) == env)
					v[p] = was.v[p];
			}
		};
		keepOf(false);
		const bool osc = !set.keeps(KEEP_OSC), filter = !set.keeps(KEEP_FILTER), mods = !set.keeps(KEEP_MOD);
		if (!osc) {
			std::memcpy(out.user, was.user, sizeof(out.user));
			out.drawn = was.drawn;
		}
		if (!mods) {
			std::memcpy(out.ct, was.ct, sizeof(out.ct));
			out.opt[OPT_TIMEDA] = was.opt[OPT_TIMEDA];
			out.opt[OPT_TIMEDB] = was.opt[OPT_TIMEDB];
		}
		auto way = [&](int k) { return 0.01f * static_cast<float>(set.k[k]); };
		if (osc && set.k[GK_RICH])
			genset::rich(v, fam, way(GK_RICH), sd);
		if (osc != mods)  // one of the two kept, the other new
			genset::linksToOsc(v, mods ? drawn.v : was.v);
		if (set.k[GK_DIRT])
			genset::dirt(v, way(GK_DIRT), filter, osc);
		if (set.k[GK_BRIGHT])
			genset::bright(v, way(GK_BRIGHT), filter, osc);
		if (mods) {
			if (set.k[GK_MOD] != 100)
				genset::mod(v, fam, way(GK_MOD), sd);
			if (set.k[GK_SPEED])
				genset::speed(v, way(GK_SPEED));
			if (!fams::own(fam))  // (lot8) there an LFO on the pitch is the sound itself
				genset::boundVibrato(v);
		}
		if (set.keeps(KEEP_FX))
			out.fx = was.fx;
		else {
			if (set.k[GK_FX] != 100)
				genset::fx(out.fx, st, fam, rc, way(GK_FX), sd);
			for (auto& sl : out.fx.slot)
				if (set.k[GK_DIRT] && sl.fx != core::IFX_NONE && genset::dirtyFx(sl.fx))
					sl.mix = set.k[GK_DIRT] < 0 ? sl.mix * (1.f + 0.9f * way(GK_DIRT)) : sl.mix + (1.f - sl.mix) * 0.4f * way(GK_DIRT);
		}
		genset::sane(v);
		if (!osc && !filter && !mods)
			v[onde::P_LEVEL] = was.v[onde::P_LEVEL];  // all that makes its level is kept: the level too
		else
			for (int turn = 0, more = 1; more && turn < 2; turn++) {
				more = 0;  // LEVEL is linear: once is enough, unless its top was reached
				const double now = loudness(out, fam);
				if (target < 1e-4 || now < 1e-6)
					break;
				const float want = v[onde::P_LEVEL] * onde::clampf(static_cast<float>(target / now), 0.05f, 12.f);
				v[onde::P_LEVEL] = onde::clampf(want, 0.02f, 1.f);
				if (want > 1.f && osc) {  // LEVEL at its top: the rest on what makes the sound
					float top = std::max(0.05f, std::max(v[onde::P_SUBLVL], v[onde::P_NOISE]));
					for (int k = 0; k < onde::kOsc; k++)
						top = std::max(top, v[onde::oscP(k, onde::OP_LEVEL)]);
					const float up = std::min(want, 1.f / top);
					for (int k = 0; k < onde::kOsc; k++)
						v[onde::oscP(k, onde::OP_LEVEL)] *= up;
					v[onde::P_SUBLVL] *= up;
					v[onde::P_NOISE] *= up;
					more = 1;
				}
			}
		// LEVEL at its top and still far under: the settings shut the filter on what is left to
		// hear (no link opens it any more, one oscillator only). It opens by small steps, the way
		// that makes it louder, until the sound is there.
		auto heard = [&](double part) {
			if (!filter || target < 1e-4 || v[onde::P_LEVEL] < 0.99f)
				return;
			double now = loudness(out, fam);
			for (int f = 0; f < 2 && now < part * target; f++) {
				const int t = static_cast<int>(v[onde::filtP(f, onde::FP_TYPE)]);
				if (t == onde::F_OFF || t == onde::F_COMBP || t == onde::F_COMBN)
					continue;
				float& c = v[onde::filtP(f, onde::FP_CUTOFF)];
				float step = genset::lowpass(v, f) ? 0.12f : -0.12f;
				for (int i = 0, turned = 0; i < 6 && now < part * target; i++) {
					const float from = c;
					c = onde::clampf(c + step, 0.05f, 0.95f);
					const double then = c == from ? 0. : loudness(out, fam);
					if (then > now) {
						now = then;
						continue;
					}
					c = from;
					if (i || turned++)
						break;
					step = -step;
				}
			}
			if (now > target)
				v[onde::P_LEVEL] = onde::clampf(static_cast<float>(target / now), 0.02f, 1.f);
		};
		heard(0.5);
		if (set.keeps(KEEP_ENV))
			keepOf(true);
		else if (set.k[GK_LENGTH])
			genset::length(v, way(GK_LENGTH));
		genset::sane(v);
		if ((osc || filter || mods) && (set.keeps(KEEP_ENV) || set.k[GK_LENGTH] < 0)) {
			// A slow sound was raised to be heard in its attack: opened at once, it would jump out.
			const double now = loudness(out, fam);
			if (now > target && target > 1e-4)
				v[onde::P_LEVEL] = onde::clampf(v[onde::P_LEVEL] * static_cast<float>(target / now), 0.02f, 1.f);
			if (!set.keeps(KEEP_ENV))
				heard(0.3);
		}
	}
};

}  // namespace atelier
