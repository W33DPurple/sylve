#pragma once
// LISIERE — the machine that PLAYS the sounds of ATELIER: four tracks, each a
// WHOLE sound (ONDE with its links, curves and tables, its six effects), eight
// scenes. ATELIER makes, LISIERE plays. Pure C++17, no Rack header.
//
//   Slot      a track's sound (atelier::Sound, its style, family, seed, name)
//   Scene     four Slots, their volumes, pans, mutes, rates and transposes; the
//             notes of scene n are pattern n of each track's atelier::Seq
//   Deck      an atelier::Atelier that plays one Slot: its engine, its tables,
//             its effects. Nothing of ATELIER is copied here.
//   Track     two decks. A scene whose sound is ANOTHER goes to the deck at rest
//             (made ready while the scene waits for its bar) and the one that
//             played rings out (kTail); the SAME sound stays on its deck (a note
//             held, an echo go on); a sound that differs only by continuous
//             settings glides there (kGlide).
//
// Threads: the audio thread owns the scenes, the sequences and the Undo (plain
// data, nothing allocated) and plays a sound at once by itself. The worker (the
// module's thread) makes what costs: the tables (GEN, USER 1-8 from the disk,
// DRAWN), the big buffers of the effects, GEN and MUTATE, the sounds that come
// (SEND) and go back (RETURN). Nothing on the audio thread waits for it: a
// scene launched before its tables are there plays ANALOG until they are.
#include "../atelier/Atelier.hpp"
#include "../atelier/Lines.hpp"
#include "../atelier/SoundBus.hpp"
#include "../Machine.hpp"
#include "Play.hpp"
#include "../../core/DuckUnder.hpp"
#include "../../core/Meter.hpp"
#include "../../core/RackXfade.hpp"
#include "../../core/SpscQueue.hpp"
#include "../../core/Temp.hpp"

#include <type_traits>

namespace lisiere {

constexpr int kTracks = 4;
constexpr int kScenes = 32;  // (corrlis) A1-D8; an old patch: its eight are A1-A8
constexpr int kUndo = 16;
constexpr int kBlock = 32;          // samples between two looks at what moves
constexpr float kTail = 0.35f;      // s: a deck left rings out
constexpr float kTailEco = 0.12f;   // ... under ECO: its effects
constexpr float kVoices = 0.006f;   // ... and its voices (two decks' voices together are the peak of the change)
constexpr float kHush = 0.009f;     // s: before the bar a scene waits for, the voices that leave begin to go
constexpr float kGlide = 0.04f;     // s: a sound to its near one
constexpr float kSleep = 6.f;       // s of silence after the effects before a deck sleeps
constexpr float kVolMax = 1.5f;

/// The files the sounds name (USER 1-8, GEN SAMPLE): an index plus one, 0 = none. Workers and UI thread.
struct Paths {
	int16_t intern(const std::string& p) {
		if (p.empty())
			return 0;
		std::lock_guard<std::mutex> lock(m);
		for (size_t i = 0; i < v.size(); i++)
			if (v[i] == p)
				return static_cast<int16_t>(i + 1);
		if (v.size() >= 30000)
			return 0;
		v.push_back(p);
		return static_cast<int16_t>(v.size());
	}
	std::string at(int id) const {
		std::lock_guard<std::mutex> lock(m);
		return id > 0 && id <= static_cast<int>(v.size()) ? v[static_cast<size_t>(id - 1)] : std::string();
	}

private:
	mutable std::mutex m;
	std::vector<std::string> v;
};

struct Slot {
	atelier::Sound s;  // its `user`: Paths
	uint32_t seed = 1;
	int16_t sample = 0;  // GEN SAMPLE's file (Paths)
	uint8_t style = 0, family = onde::R_LEAD;
	uint8_t full = 0;  // 0: an empty track (it computes nothing)
	char name[17] = "";
	void setName(const char* n) { std::snprintf(name, sizeof(name), "%.16s", n && n[0] ? n : "SOUND"); }
	void nameOfKind() { std::snprintf(name, sizeof(name), "%.8s %.7s", atelier::kFamilyNames[family], atelier::kStyleNames[style]); }
};
struct Scene {
	Slot s[kTracks];
	float vol[kTracks] = {1.f, 1.f, 1.f, 1.f};
	float pan[kTracks] = {};
	int8_t transpose[kTracks] = {};
	uint8_t rate[kTracks] = {1, 1, 1, 1};
	float duck[kTracks] = {};  // (corrlis) DUCK under the kick: each track's dose, its release
	float duckRel[kTracks] = {core::kDuckUnderRelease, core::kDuckUnderRelease, core::kDuckUnderRelease, core::kDuckUnderRelease};
	uint8_t mutes = 0;
	uint8_t used = 0;
};
static_assert(std::is_trivially_copyable<Scene>::value, "a scene is plain data");

/// ECO: four voices a track at most, the first three effects of its chain, the circuits of a voice run once for both channels
/// (OndeModels::mono), the two dearest of them (MS-20, WASP) as the SEM, the other cell of
/// 12 dB (GEN never draws them here), no oversampling, a shorter tail for the deck left. The sound kept
/// in the scene does not move.
constexpr float kEcoVoices = 4.f;
constexpr int kEcoFx = 3;
inline float ecoValue(int p, float x) {
	if (p == onde::P_VOICES)
		return std::min(x, kEcoVoices);
	if (p == onde::filtP(0, onde::FP_TYPE) || p == onde::filtP(1, onde::FP_TYPE)) {
		const int c = static_cast<int>(std::lround(x)) - onde::F_MODEL;
		if (c == racine::FT_MS20 || c == racine::FT_CMOS)
			return static_cast<float>(onde::F_MODEL + racine::FT_SEM);
	}
	return x;
}
inline void ecoAll(float* v) {
	for (int p : {static_cast<int>(onde::P_VOICES), onde::filtP(0, onde::FP_TYPE), onde::filtP(1, onde::FP_TYPE)})
		v[p] = ecoValue(p, v[p]);
}
/// ECO: slot `k` is an effect after the first kEcoFx of the chain (it does not play).
inline bool ecoCuts(const onde::FxState& fx, int k) {
	int n = 0;
	for (int o : fx.order)
		if (o >= 0 && o < onde::kFxSlots && fx.slot[o].fx != core::IFX_NONE) {
			if (o == k)
				return n >= kEcoFx;
			n++;
		}
	return false;
}
inline int ecoCutN(const onde::FxState& fx) {
	int n = 0;
	for (int k = 0; k < onde::kFxSlots; k++)
		n += ecoCuts(fx, k);
	return n;
}
inline onde::FxState fxPlayed(const onde::FxState& fx, bool eco) {
	onde::FxState f = fx;
	for (int k = 0; eco && k < onde::kFxSlots; k++)
		if (ecoCuts(fx, k))
			f.slot[k].clear();
	return f;
}
/// The effects that take 1 to 2 ms to start from silence (their memory is emptied); the others 0.1 at most.
inline bool slowStart(int f) { return f == core::IFX_RAIN || f == core::IFX_GLITCH || f == core::IFX_RE201; }
constexpr int kSpread = 8;  // blocks (5 ms) between two effects started, all tracks together

/// How sound `b` follows sound `a` on a track.
enum Kin { K_SAME, K_NEAR, K_OTHER };
inline bool gliding(int p) { return !onde::params()[p].stepped && !(p >= onde::P_GENT && p < onde::P_GENT + 4 * onde::kGenTables); }
inline Kin kin(const Slot& a, const Slot& b) {
	if (a.full != b.full)
		return K_OTHER;
	if (!a.full)
		return K_SAME;
	if (a.sample != b.sample || std::memcmp(a.s.user, b.s.user, sizeof(a.s.user)) || std::memcmp(a.s.opt, b.s.opt, sizeof(a.s.opt)) ||
	    std::memcmp(a.s.ct, b.s.ct, sizeof(a.s.ct)) || a.s.drawn.key() != b.s.drawn.key())
		return K_OTHER;
	bool near = false;
	for (int k = 0; k < onde::kFxSlots; k++) {
		if (a.s.fx.slot[k].fx != b.s.fx.slot[k].fx || a.s.fx.order[k] != b.s.fx.order[k])
			return K_OTHER;
		near = near || a.s.fx.slot[k] != b.s.fx.slot[k];
	}
	for (int p = 0; p < onde::P_COUNT; p++)
		if (a.s.v[p] != b.s.v[p]) {
			if (!gliding(p))
				return K_OTHER;
			near = true;
		}
	return near ? K_NEAR : K_SAME;
}

struct Deck {
	atelier::Atelier a;
	// audio -> worker: the sound whose tables and buffers are wanted.
	Slot want, box;
	std::atomic<uint32_t> boxN{0}, madeN{0};  // posted (audio), made (worker)
	std::atomic<bool> boxFull{false};
	bool mailDue = false;
	uint32_t wantN = 0;
	int restartAt = onde::kFxSlots;  // the effects still to start from silence, one at a time
	uint8_t late = 0;                // slots of a deck that plays whose slow effect has not started yet
	onde::FxState fx;                // the chain as it plays
	bool playing = false;            // the track's live deck
	float fade = 0.f;                // a deck left: 1 -> 0
	float voices = 1.f;              // ... its voices go first, 1 -> 0, its effects ring
	bool parked = false;
	bool hush = false;               // it plays, and leaves on the bar in a moment: its voices go already
	int quiet = 0;                   // samples of silence
	bool asleep = true;
	uint32_t gen = 0;                // a sound put on it: a key held on the one before is no longer its
	float lastL = 0.f, lastR = 0.f;  // what it said last
	float resL = 0.f, resR = 0.f;    // cut while it rang (two scenes in a hurry): the step slides to 0

	float voiceStep = 1.f / (kVoices * 48000.f);
	void setSampleRate(float sr) {
		a.setSampleRate(sr);
		voiceStep = 1.f / (kVoices * sr);
	}
	bool ringing() const { return !playing && fade > 0.f; }
	bool free() const { return !playing && fade <= 0.f; }

	// --- the audio thread ---------------------------------------------------------------------
	/// The sound on this deck (free): its settings now, the worker told.
	void load(const Slot& s, bool eco) {
		want = s;
		gen++;
		if (ringing() && !asleep) {
			resL = lastL;
			resR = lastR;
		}
		fade = 0.f;
		a.eng->kill();
		std::memset(a.keyDown, 0, sizeof(a.keyDown));
		a.heldN = 0;
		settings(s, eco);
		restartAt = 0;
		wantN = boxN.load(std::memory_order_relaxed) + 1;
		mailDue = true;
		mail();
	}
	/// Its settings (no note touched).
	void settings(const Slot& s, bool eco) {
		std::memcpy(a.eng->v, s.s.v, sizeof(a.eng->v));
		a.trimNow = a.trimWant = s.s.trim;  // (corrfiltres, S2) a sound of ATELIER: its level with it
		if (eco)
			ecoAll(a.eng->v);
		a.models->mono = eco;
		late = 0;
		takeFx(fxPlayed(s.s.fx, eco));
		std::memcpy(a.ctNow, s.s.ct, sizeof(a.ctNow));
		std::memcpy(a.optNow, s.s.opt, sizeof(a.optNow));
		a.extrasToEngine();
		if (eco)
			a.eng->oversample = 1;
	}
	void takeFx(const onde::FxState& f) {
		fx = f;
		a.chain->take(fx);
		for (int k = 0; late && k < onde::kFxSlots; k++)
			if (late >> k & 1u)
				a.chain->ins[k]->s.fx = core::IFX_NONE;
	}
	void mail() {
		if (!mailDue || boxFull.load(std::memory_order_acquire))
			return;
		box = want;
		mailDue = false;
		boxN.store(wantN, std::memory_order_relaxed);
		boxFull.store(true, std::memory_order_release);
	}
	bool made() const { return !mailDue && madeN.load(std::memory_order_acquire) == wantN; }
	/// Its effects started from silence (what a sound before left in them goes): `all` at once.
	void restart(bool all) {
		while (restartAt < onde::kFxSlots) {
			const int k = restartAt++;
			a.chain->ins[k]->restart();
			if (!all && fx.slot[k].fx != core::IFX_NONE)
				return;
		}
	}
	/// One effect more started (every kSpread blocks, all tracks together). True: one was.
	bool startOne() {
		for (int k = 0; playing && late && k < onde::kFxSlots; k++)
			if (late >> k & 1u) {
				late &= static_cast<uint8_t>(~(1u << k));
				takeFx(fx);  // the insert brings it in by itself, faded
				if (asleep)
					a.chain->ins[k]->restart();
				return true;
			}
		if (playing || restartAt >= onde::kFxSlots || !made())
			return false;
		restart(false);
		return true;
	}
	void start() {  // it plays from here; not ready: the slow effects come in one after the other
		for (int k = restartAt; k < onde::kFxSlots; k++)
			if (slowStart(fx.slot[k].fx)) {
				late |= static_cast<uint8_t>(1u << k);
				a.chain->ins[k]->s.fx = core::IFX_NONE;
			}
		restart(true);
		playing = true;
		parked = hush = false;
		fade = voices = 1.f;
		quiet = 0;
		asleep = true;
	}
	void leave() {  // its effects ring out
		playing = hush = false;
		if (voices <= 0.f)
			a.eng->kill();
		late = 0;
		a.eng->allOff();
		std::memset(a.keyDown, 0, sizeof(a.keyDown));  // the keys held are no longer its
		a.heldN = 0;
		if (asleep)
			fade = 0.f;
	}
	void block(float bpm) {
		mail();
		a.takeUser();
		a.takeDrawn();
		for (int g = 0; g < onde::kGenTables; g++)
			a.eng->genTable[g] = a.tables->live(g);
		a.eng->bpm = bpm;
	}
	void noteOn(int key, int vel) {
		parked = false;
		a.noteOn(key, vel);
		asleep = false;
		quiet = 0;
	}
	/// One sample; false: nothing (asleep, or free).
	bool process(float& l, float& r, float fadeStep, int sleepAfter) {
		l = r = 0.f;
		const bool cut = resL != 0.f || resR != 0.f;
		if (cut) {
			resL = std::fabs(resL) < 1e-4f ? 0.f : resL * 0.995f;  // 4 ms at 48 kHz
			resR = std::fabs(resR) < 1e-4f ? 0.f : resR * 0.995f;
		}
		if (asleep || (!playing && fade <= 0.f)) {
			l = resL;
			r = resR;
			return cut;
		}
		if (!playing || hush || parked || voices < 1.f) {
			if (voices > 0.f || !(hush || parked))
				a.eng->process(nullptr, l, r);
			if (!playing || hush || parked) {
				if (voices > 0.f) {
					voices = std::max(0.f, voices - voiceStep);
					if (voices <= 0.f && (!playing || parked))
						a.eng->kill();
				}
			}
			else
				voices = std::min(1.f, voices + voiceStep);  // the change was called off
			const float g = voices * voices * (3.f - 2.f * voices);
			l *= g;
			r *= g;
			const float dl = l, dr = r, m = onde::clamp01(a.eng->v[onde::P_FXMIX]);
			a.chain->process(l, r);
			l = dl + (l - dl) * m;
			r = dr + (r - dr) * m;
			a.levelStep(l, r);
		}
		else
			a.process(l, r);
		if (std::fabs(l) + std::fabs(r) > 1e-4f || a.eng->sounding())
			quiet = 0;
		else if (++quiet >= sleepAfter) {
			asleep = true;
			fade = playing ? 1.f : 0.f;
		}
		if (!playing) {
			fade -= fadeStep;
			if (fade <= 0.f) {
				fade = 0.f;
				l = r = 0.f;
				a.eng->kill();
				asleep = true;
				return false;
			}
			const float g = fade * fade * (3.f - 2.f * fade);
			l *= g;
			r *= g;
		}
		lastL = l;
		lastR = r;
		l += resL;
		r += resR;
		return true;
	}

	// --- the worker ------------------------------------------------------------------------------
	void work(const Paths& paths) {
		uint32_t n = 0;
		if (boxFull.load(std::memory_order_acquire)) {
			std::lock_guard<std::mutex> lock(a.bench);
			n = boxN.load(std::memory_order_relaxed);
			a.cur = box.s;
			for (int k = 0; k < onde::kUserSlots; k++)
				a.cur.user[k] = a.internPath(paths.at(box.s.user[k]));
			a.style = box.style;
			a.family = box.family;
			a.seed = box.seed;
			const std::string smp = paths.at(box.sample);
			if (!smp.empty() && smp != a.smp.path) {
				std::string err;
				if (!a.loadSampleHeld(smp, err, false))
					a.smp = atelier::Atelier::Sample();
			}
			std::memset(a.builtGen, 0xFF, sizeof(a.builtGen));  // SOUND is this sound's
			boxFull.store(false, std::memory_order_release);
			a.changed();
		}
		a.service();
		if (n)
			madeN.store(n, std::memory_order_release);
	}
};

struct Track {
	Deck deck[2];
	int live = 0;
	int prepared = -1;  // the scene the deck at rest is ready for
	float from[onde::P_COUNT] = {};
	int glideLeft = 0;  // blocks
	int lockId[8] = {-1, -1, -1, -1, -1, -1, -1, -1};
	float lockV[8] = {};
	float gl = 0.f, gr = 0.f;  // the mixer, smoothed
	float peak = 0.f;
	core::DuckUnder duck;  // (corrlis)
	float duckDose = 0.f;
	Deck& on() { return deck[live]; }
	const Deck& on() const { return deck[live]; }
	Deck& rest() { return deck[1 - live]; }
	bool computes() const {
		return (!deck[0].asleep && !deck[0].free()) || (!deck[1].asleep && !deck[1].free());
	}
};

struct Snap {
	Scene sc;
	atelier::Pattern p[kTracks];
	PlaySet play;  // the PLAY page, the arpeggiators, the chain
	int scene = 0;
	char what[20] = "";  // "cutoff", "GEN notes": what the entry takes back
	uint32_t solo = 0;   // (29/12) "solo": the tracks that were alone
};

/// audio -> worker, worker -> audio.
enum CmdKind : uint8_t { C_GEN, C_MUTATE, C_RETURN };
struct Cmd {
	uint8_t kind = C_GEN, track = 0, scene = 0;
	uint8_t style = 0, family = 0;
	uint32_t seed = 1, epoch = 0, stamp = 0;
	uint16_t rev = 0;
	float amount = 0.f;
	uint8_t law = atelier::kDrawLaw1;  // (1.6) C_GEN: the law of the draw
	Slot base;
};
enum ResKind : uint8_t { R_GEN, R_MUTATE, R_SENT };
struct Result {
	uint8_t kind = R_GEN, track = 0, scene = 0;
	uint32_t epoch = 0, stamp = 0;
	uint16_t rev = 0;
	int16_t place = core::kSendOpen;  // (1.7) R_SENT: the track asked for, or the first empty one
	uint32_t ticket = 0;
	Slot slot;
};

struct Lisiere {
	float sr = 48000.f, bpm = 120.f;
	std::unique_ptr<Track[]> tr{new Track[kTracks]};
	std::unique_ptr<atelier::Seq[]> seq{new atelier::Seq[kTracks]};
	std::unique_ptr<Scene[]> scenes{new Scene[kScenes]};
	Paths paths;
	int cur = 0;
	int queued = -1;
	uint8_t muteWait = 0;  // tracks whose mute turns over on the bar
	bool eco = false;
	std::atomic<uint32_t> edition{0};  // odd: several things being changed (the patch reads again)
	std::unique_ptr<Snap[]> undo{new Snap[kUndo]}, redo{new Snap[kUndo]};
	int undoHead = 0, undoN = 0, redoN = 0;
	uint32_t epoch = 0;     // an Undo: what the worker still makes is dropped
	uint32_t stamp = 0;     // entries of Undo so far
	uint32_t undoMoves = 0;  // (corrjeu, 24/12) one more an Undo or a redo that did something, as core::UndoStack's serial
	uint16_t rev[kScenes][kTracks] = {};  // another sound was put there by hand: a GEN still being made is dropped
	int64_t lastTick = -1;  // Core's, the last one heard while it runs
	bool joinDue = false;   // the sequences to put where the bar is (a Set read while it plays)
	bool barAgain = false;  // ... just before a bar: they start again on it
	int soon = -1;          // a scene of the rack or of the chain, for the bar to come (the module's, every block)
	int hushIn = -1;        // samples before the voices that leave on the bar begin to go
	int coming() const { return queued >= 0 ? queued : soon; }
	/// The change is on the bar, not after it: the voices of the tracks that change of deck go just before
	/// it, the new ones do not compute on top of them.
	void hush(bool on) {
		for (int t = 0; t < kTracks; t++)
			tr[t].on().hush = on && tr[t].prepared >= 0 && tr[t].prepared == coming() && tr[t].prepared != cur;
	}
	core::XfadeBlend<1> xf;
	Play play;              // what the hands do over the sounds (Play.hpp)
	uint8_t hand[kTracks][128] = {};  // keys held by the hands: the sequence does not let them go
	int count = 0, spread = 0;
	float roomL = 0.f, roomR = 0.f;
	std::atomic<bool> reload{false};
	SpscQueue<Cmd, 16> cmds;
	SpscQueue<Result, 16> results;
	uint32_t sentSeen = atelier::SoundBus::get().now(atelier::SoundBus::TO_LISIERE);
	std::atomic<int64_t> sendId{-1};  // (1.7) its module's: what ATELIER sends to another LISIERE is not for it
	std::unique_ptr<atelier::Atelier> maker;  // the worker's: GEN and MUTATE
	std::atomic<uint32_t> cmdN{0}, cmdDone{0};

	Lisiere() {
		for (int t = 0; t < kTracks; t++)
			tr[t].deck[0].playing = true;
		scenes[0].used = 1;
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		play.setSampleRate(sr);
		for (int t = 0; t < kTracks; t++)
			for (Deck& d : tr[t].deck)
				d.setSampleRate(sr);
	}
	Scene& now() { return scenes[cur]; }
	const Scene& now() const { return scenes[cur]; }
	Slot& slot(int t) { return scenes[cur].s[t]; }
	const Slot& slot(int t) const { return scenes[cur].s[t]; }
	bool muted(int t) const { return (now().mutes >> t) & 1u; }
	bool sceneUsed(int i) const { return scenes[i].used != 0; }
	uint32_t usedMask() const {
		uint32_t m = 0;
		for (int i = 0; i < kScenes; i++)
			m |= sceneUsed(i) ? 1u << i : 0u;
		return m;
	}
	struct Edition {  // several things at once: the patch reads all of it or none
		std::atomic<uint32_t>& n;
		explicit Edition(std::atomic<uint32_t>& x) : n(x) { n.fetch_add(1, std::memory_order_acq_rel); }
		~Edition() { n.fetch_add(1, std::memory_order_acq_rel); }
	};

	// --- Undo: the scene as it was, its four sounds and its notes ---------------------------------
	void snap(Snap& s, int scene) const {
		s.scene = scene;
		s.solo = play.solo;
		s.sc = scenes[scene];
		play.save(s.play);
		for (int t = 0; t < kTracks; t++)
			s.p[t] = seq[t].pat[scene];
	}
	void remember(int scene, const char* what = "") {
		core::tempLeave();  // (corrjeu) TEMP
		snap(undo[undoHead], scene);
		std::snprintf(undo[undoHead].what, sizeof(undo[undoHead].what), "%s", what);
		undoHead = (undoHead + 1) % kUndo;
		undoN = undoN < kUndo ? undoN + 1 : kUndo;
		redoN = 0;
		stamp++;
	}
	/// (corr3) A turn kept an entry and moved nothing (a setting at its end): no entry, and Redo as it was.
	Snap idle;
	bool dropIdle(uint32_t stampWas, int redoWas) {
		if (stamp != stampWas + 1 || undoN <= 0)
			return false;
		const Snap& top = undo[(undoHead + kUndo - 1) % kUndo];
		std::memcpy(static_cast<void*>(&idle), &top, sizeof(Snap));  // the holes between the fields the same
		snap(idle, top.scene);
		if (std::memcmp(&idle, &top, sizeof(Snap)) != 0)
			return false;
		undoHead = (undoHead + kUndo - 1) % kUndo;
		undoN--;
		stamp--;
		redoN = redoWas;
		return true;
	}
	void put(const Snap& s) {
		Edition e(edition);
		Scene& sc = scenes[s.scene];
		// The mutes are the hand's, with no entry of their own: only an entry of the whole scene brings them back.
		const uint8_t mutes = sc.used && s.sc.used && !wholeScene(s.what) && !mixOf(s.what) ? sc.mutes : s.sc.mutes;
		if (mixOf(s.what)) {  // (29/12) Sylve: a mute, a solo is an entry of its own
			muteWait = 0;
			play.solo = static_cast<uint8_t>(s.solo);
			play.soloWait = 0;
		}
		for (int t = 0; t < kTracks; t++) {
			tr[t].prepared = tr[t].prepared == s.scene ? -1 : tr[t].prepared;
			if (s.scene == cur) {
				change(t, scenes[cur].s[t], s.sc.s[t], -1);
				quietIfOther(t, s.p[t]);
			}
			seq[t].pat[s.scene] = s.p[t];
		}
		sc = s.sc;
		sc.mutes = mutes;
		putPlay(s.play, partOf(s.what));
		if (s.scene == cur) {
			rates();
			silence();
		}
		for (int t = 0; t < kTracks; t++)
			refresh(t);
	}
	static bool mixOf(const char* what) { return !std::strcmp(what, "mute") || !std::strcmp(what, "solo"); }
	static bool wholeScene(const char* what) { return !std::strcmp(what, "scene emptied") || !std::strcmp(what, "scene copied over"); }
	/// What an entry of Undo gives back besides its scene: only what its gesture turned (a fader of
	/// the rack may have moved PLAY since, with no entry).
	enum Part { PART_PLAY = 1, PART_ARP = 2, PART_CHAIN = 4, PART_RECV = 8 };
	static constexpr const char* kRecvWhat = "notes received";
	static int partOf(const char* what) {
		if (!std::strcmp(what, kRecvWhat))
			return PART_RECV;
		if (!std::strcmp(what, "ARP") || !std::strcmp(what, "the chord"))
			return PART_ARP;
		if (!std::strcmp(what, "the chain") || !std::strcmp(what, "scene emptied"))
			return PART_CHAIN;
		for (const char* n : kPlayNames)
			if (!std::strcmp(what, n))
				return PART_PLAY;
		return 0;
	}
	void putPlay(const PlaySet& s, int parts) {
		for (int t = 0; (parts & PART_ARP) && t < kTracks; t++) {
			arpSwitch(t, s.arp[t].on);
			arp::Arp& a = play.arp[t];
			a.mode = s.arp[t].mode;
			a.rate = s.arp[t].rate;
			a.gate = s.arp[t].gate;
			a.octaves = s.arp[t].octaves;
			a.pat = s.arp[t].pat;
			a.setLatch(s.arp[t].latch);
			play.chord[t] = s.chord[t];
		}
		for (int i = 0; (parts & PART_CHAIN) && i < kScenes; i++)
			play.chain.link[i] = s.chain[i];
		if (parts & PART_RECV)
			play.recv = s.recv;
		if (parts & PART_PLAY)
			std::memcpy(play.v, s.v, sizeof(play.v));
	}
	/// A sound the worker made for the gesture of entry `since`: the entries kept meanwhile (another
	/// knob turned) hold it too, or their Undo would take it away with them.
	void intoEntries(uint32_t since, int scene, int t, const Slot& s) {
		for (int k = 1; k <= undoN && static_cast<uint32_t>(k) <= stamp - since; k++) {
			Snap& u = undo[(undoHead + kUndo - k) % kUndo];
			if (u.scene == scene)
				u.sc.s[t] = s;
		}
	}
	bool undoOnce() {
		if (undoN <= 0)
			return false;
		epoch++;
		undoMoves++;
		undoHead = (undoHead + kUndo - 1) % kUndo;
		undoN--;
		if (redoN < kUndo) {
			std::memcpy(redo[redoN].what, undo[undoHead].what, sizeof(redo[redoN].what));
			snap(redo[redoN++], undo[undoHead].scene);
		}
		put(undo[undoHead]);
		return true;
	}
	bool redoOnce() {
		if (redoN <= 0)
			return false;
		epoch++;
		undoMoves++;
		const Snap& r = redo[--redoN];
		snap(undo[undoHead], r.scene);
		std::memcpy(undo[undoHead].what, r.what, sizeof(r.what));
		undoHead = (undoHead + 1) % kUndo;
		undoN = undoN < kUndo ? undoN + 1 : kUndo;
		put(r);
		return true;
	}
	const Snap* last() const { return undoN > 0 ? &undo[(undoHead + kUndo - 1) % kUndo] : nullptr; }
	const Snap* next() const { return redoN > 0 ? &redo[redoN - 1] : nullptr; }
	void forget() { undoN = redoN = undoHead = 0; }

	// --- a track's sound ----------------------------------------------------------------------------
	/// The notes of the sequence that play are let go when other notes take their place.
	void quietIfOther(int t, const atelier::Pattern& p) {
		if (std::memcmp(&seq[t].pat[cur], &p, sizeof(p))) {
			seq[t].allOff([&](int k) { seqOff(t, k); });
			play.seqLast[t] = -1;  // DENSITY: no echo of a note that is gone
		}
	}
	/// Track `t` goes from sound `a` to sound `b` (scene `scene`, -1: none prepared).
	/// The caller writes the scene, then refresh().
	void change(int t, const Slot& a, const Slot& b, int scene) {
		Track& k = tr[t];
		const Kin how = kin(a, b);
		if (how == K_SAME)
			return;
		if (how == K_NEAR) {
			fromNow(t);
			k.glideLeft = std::max(1, static_cast<int>(kGlide * sr / kBlock));
			k.on().takeFx(fxPlayed(b.s.fx, eco));
			return;
		}
		for (int& q : k.lockId)
			q = -1;
		k.glideLeft = 0;
		seq[t].allOff([&](int key) { seqOff(t, key); });
		arpQuiet(t);
		std::memset(hand[t], 0, sizeof(hand[t]));  // the keys held stay with the deck left (Deck::gen)
		Deck& d = k.rest();
		if (k.prepared < 0 || k.prepared != scene || d.ringing())
			d.load(b, eco);
		k.prepared = -1;
		k.on().leave();
		k.live = 1 - k.live;
		k.on().start();
	}
	/// The glide of track `t` starts from what plays (Bright, Tail and the jacks come over it).
	void fromNow(int t) {
		Track& k = tr[t];
		if (play.extras(t)) {
			bare = true;
			refresh(t);
			bare = false;
		}
		std::memcpy(k.from, k.on().a.eng->v, sizeof(k.from));
	}
	bool bare = false;
	/// Setting `p` of track `t` with no jack nor route on it (refresh()'s rule, for one).
	float played(int t, int p) const {
		const Track& k = tr[t];
		float x = slot(t).s.v[p];
		if (k.glideLeft > 0 && gliding(p))
			x = k.from[p] + (x - k.from[p]) * (1.f - static_cast<float>(k.glideLeft) / std::max(1.f, kGlide * sr / kBlock));
		if (xf.active() && xf.pattern != cur && scenes[xf.pattern].used && scenes[xf.pattern].s[t].full && !onde::keptParam(p) &&
		    !(p >= onde::P_GENT && p < onde::P_GENT + 4 * onde::kGenTables))
			x = core::XfadeBlend<1>::mix(x, scenes[xf.pattern].s[t].s.v[p], xf.x, onde::params()[p].stepped);
		for (int l = 0; l < 8; l++)
			if (k.lockId[l] == p)
				x = lockReal(p, core::stepPlay(onde::lockNorm(p, x), k.lockV[l]));
		return play.leaned(k.on().a.eng->v, p, eco ? ecoValue(p, x) : x);
	}
	/// The settings of track `t` as they play: the sound's, the glide, the crossfader, the locks of the step.
	void refresh(int t) {
		Track& k = tr[t];
		const float* v = slot(t).s.v;
		float* e = k.on().a.eng->v;
		const float g = k.glideLeft > 0 ? 1.f - static_cast<float>(k.glideLeft) / std::max(1.f, kGlide * sr / kBlock) : 1.f;
		const Slot* to = xf.active() && xf.pattern != cur && scenes[xf.pattern].used && scenes[xf.pattern].s[t].full ? &scenes[xf.pattern].s[t] : nullptr;
		for (int p = 0; p < onde::P_COUNT; p++) {
			float x = v[p];
			if (g < 1.f && gliding(p))
				x = k.from[p] + (x - k.from[p]) * g;
			if (to && !onde::keptParam(p) && !(p >= onde::P_GENT && p < onde::P_GENT + 4 * onde::kGenTables))
				x = core::XfadeBlend<1>::mix(x, to->s.v[p], xf.x, onde::params()[p].stepped);
			e[p] = x;
		}
		for (int l = 0; l < 8; l++)
			if (k.lockId[l] >= 0)
				{
				const int p = k.lockId[l];
				e[p] = lockReal(p, core::stepPlay(onde::lockNorm(p, e[p]), k.lockV[l]));
			}
		if (eco)
			ecoAll(e);
		if (!bare)
			play.onto(t, e);
		// (1.6) The gain a sound of ATELIER brings: a sound of the same kind in the next scene (or the
		// crossfader between two) kept the one before, up to 15 dB off. It glides, as the settings do.
		const float gain = slot(t).s.trim;
		k.on().a.trimWant = to ? gain * std::pow(to->s.trim / gain, xf.x) : gain;
	}
	/// Every track slides to what refresh() says (the crossfader let go).
	void glideAll() {
		for (int t = 0; t < kTracks; t++) {
			fromNow(t);
			tr[t].glideLeft = std::max(1, static_cast<int>(kGlide * sr / kBlock));
		}
	}
	void xfade(int scene, float x) {
		if (scene < 0 || scene >= kScenes || scene == cur || !scenes[scene].used) {
			xfadeEnd(core::XF_BACK);
			return;
		}
		xf.pattern = scene;
		xf.taken = false;
		xf.x = onde::clamp01(x);
		for (int t = 0; t < kTracks; t++)
			refresh(t);
	}
	void xfadeEnd(int how) {
		if (!xf.active())
			return;
		if (how == core::XF_TAKE) {  // held at the end until the scene is launched
			xf.x = 1.f;
			xf.taken = true;
			for (int t = 0; t < kTracks; t++)
				refresh(t);
			return;
		}
		glideAll();
		xf.end();
	}
	void setEco(bool on) {
		if (on == eco)
			return;
		eco = on;
		for (int t = 0; t < kTracks; t++) {
			refresh(t);
			tr[t].on().a.models->mono = eco;
			tr[t].on().a.extrasToEngine();
			fxChanged(t);
			if (eco)
				tr[t].on().a.eng->oversample = 1;
			tr[t].prepared = -1;
		}
	}
	/// A sound put on track `t` of scene `scene` (Undo kept by the caller).
	void startTracks(int only = -1) {
		if (only < 0) {
			play.halted = false;
			play.solo = play.soloWait = muteWait = 0;
			queued = -1;
		}
		Slot s;
		for (int p = 0; p < onde::P_COUNT; p++) s.s.v[p] = onde::params()[p].def;
		atelier::Atelier::initSound(s.s);
		s.full = 1;
		s.setName("Saw");
		if (only >= 0 && only < kTracks) return putSound(only, cur, s);
		for (int t = 0; t < kTracks; t++) {
			auto& a = scenes[cur];
			a.vol[t] = 1.f;
			a.pan[t] = a.duck[t] = 0.f;
			a.transpose[t] = a.mutes = 0;
			a.rate[t] = 1;
			putSound(t, cur, s);
		}
		rates();
	}
	void putSound(int t, int scene, const Slot& s) {
		Edition e(edition);
		if (scene == cur)
			change(t, scenes[cur].s[t], s, -1);
		scenes[scene].s[t] = s;
		scenes[scene].used = 1;
		tr[t].prepared = -1;
		if (scene == cur)
			refresh(t);
		if (queued == scene)
			prepare(scene);
	}
	/// A setting of ONDE turned on track `t`: heard at once.
	void edit(int t, int p, float x) {
		Slot& s = slot(t);
		s.s.v[p] = x;
		Track& k = tr[t];
		for (int l = 0; l < 8; l++)
			if (k.lockId[l] == p)
				return;
		k.from[p] = x;
		k.on().a.eng->v[p] = play.extras(t) ? Play::held(p, played(t, p) + play.movedBy(t, p)) : eco ? ecoValue(p, x) : x;
		if (play.now[PK_BRIGHT] != 0.f && (p == onde::filtP(0, onde::FP_TYPE) || p == onde::filtP(1, onde::FP_TYPE) || p == onde::P_FMORPH || p == onde::P_FMORPH + 1 ||
		    p == onde::filtP(0, onde::FP_RESO) || p == onde::filtP(1, onde::FP_RESO)))
			refresh(t);  // (corrlis) a low-pass or not: BRIGHT's hold on its cutoff
	}
	void fxChanged(int t) { tr[t].on().takeFx(fxPlayed(slot(t).s.fx, eco)); }

	// --- the scenes ------------------------------------------------------------------------------------
	void rates() {
		for (int t = 0; t < kTracks; t++) {
			seq[t].rate = now().rate[t];
			seq[t].transpose = now().transpose[t] + 12 * static_cast<int>(play.now[PK_OCTAVE]);
		}
	}
	/// Scene `i` made ready on the decks at rest (a scene that waits for its bar).
	void prepare(int i) {
		if (!scenes[i].used)
			return;
		for (int t = 0; t < kTracks; t++) {
			Track& k = tr[t];
			if (k.prepared == i || !k.rest().free() || kin(slot(t), scenes[i].s[t]) != K_OTHER)
				continue;
			k.rest().load(scenes[i].s[t], eco);
			k.prepared = i;
		}
	}
	/// Scene `i` plays now, from step 1. An empty one: the sounds, volumes and mutes of
	/// the scene that plays, no notes. True: it was empty.
	bool launch(int i, bool stepped) {
		core::tempLeave();  // (corrjeu) TEMP
		if (i < 0 || i >= kScenes)
			return false;
		queued = -1;
		play.halted = false;
		if (i == cur) {
			for (int t = 0; stepped && t < kTracks; t++) {
				seq[t].pos = -1;
				seq[t].loop = 0;
			}
			return false;
		}
		Edition e(edition);
		const bool fresh = !scenes[i].used;
		if (fresh) {
			scenes[i] = scenes[cur];
			scenes[i].used = 1;
			for (int t = 0; t < kTracks; t++) {
				const int len = seq[t].pat[i].len;
				seq[t].pat[i] = atelier::Pattern();
				seq[t].pat[i].len = len;
			}
		}
		for (int t = 0; t < kTracks; t++) {
			change(t, scenes[cur].s[t], scenes[i].s[t], i);
			for (int& q : tr[t].lockId)
				q = -1;
			seq[t].cur = i;
			seq[t].queued = -1;
			seq[t].early[0] = seq[t].early[1] = 0;  // RECORD: a note written ahead was in the scene left
			play.seqLast[t] = -1;
			if (stepped)
				seq[t].pos = -1;
			seq[t].loop = 0;
			for (auto& pl : seq[t].playing)  // a note tied for ever in the scene left: its gate ends
				if (pl.key >= 0 && pl.hold) {
					pl.hold = false;
					pl.left = std::min(pl.left, atelier::kRateTicks[seq[t].rate]);
				}
		}
		muteWait &= static_cast<uint8_t>(~(scenes[cur].mutes ^ scenes[i].mutes));  // a mute asked for the bar lands as it was said, whatever the scene
		cur = i;
		silence();
		if (xf.active() && (xf.pattern == i || xf.taken))
			xf.end();
		rates();
		for (int t = 0; t < kTracks; t++)
			refresh(t);
		return fresh;
	}
	/// The tracks of scene `i` that hold a sound (bit = track).
	uint8_t filled(int i) const {
		uint8_t m = 0;
		for (int t = 0; t < kTracks; t++)
			m |= scenes[i].s[t].full ? static_cast<uint8_t>(1u << t) : static_cast<uint8_t>(0);
		return m;
	}
	void copyScene(int from, int to) {
		if (from == to)
			return;
		Edition e(edition);
		for (int t = 0; t < kTracks; t++) {
			if (to == cur) {
				change(t, scenes[cur].s[t], scenes[from].s[t], -1);
				quietIfOther(t, seq[t].pat[from]);
			}
			seq[t].pat[to] = seq[t].pat[from];
			tr[t].prepared = -1;
			rev[to][t]++;
		}
		scenes[to] = scenes[from];
		if (to == cur) {
			rates();
			silence();
			for (int t = 0; t < kTracks; t++)
				refresh(t);
		}
		if (queued == to)
			prepare(to);
	}
	/// Scene `i` emptied: notes, sounds, mutes; the one that plays keeps its sounds and its mix.
	void clearScene(int i, int len) {
		Edition e(edition);
		for (int t = 0; t < kTracks; t++) {
			if (i == cur) {
				seq[t].allOff([&](int k) { seqOff(t, k); });
				locks(t, nullptr);
				play.seqLast[t] = -1;
			}
			seq[t].pat[i] = atelier::Pattern();
			seq[t].pat[i].len = len;
			tr[t].prepared = -1;
			rev[i][t] += i != cur;
		}
		play.chain.unlink(i);
		if (i != cur) {
			scenes[i] = Scene();
			if (queued == i)
				queued = -1;
		}
	}
	void clearTrack(int t, int len) {
		Edition e(edition);
		seq[t].allOff([&](int k) { seqOff(t, k); });
		change(t, slot(t), Slot(), -1);
		slot(t) = Slot();
		rev[cur][t]++;
		play.seqLast[t] = -1;
		seq[t].pat[cur] = atelier::Pattern();
		seq[t].pat[cur].len = len;
		refresh(t);
	}

	// --- the notes ---------------------------------------------------------------------------------------
	bool plays(int t) const { return slot(t).full && !muted(t) && !play.shut(t) && !play.deaf; }
	/// The deck that took it (nullptr: an empty or muted track).
	Deck* noteOn(int t, int key, int vel) {
		if (!plays(t)) {
			if (play.deaf && key >= 0 && key < 128) {
				behindVel[t][key] = static_cast<uint8_t>(std::max(1, std::min(127, vel)));
				behindAny = true;
			}
			return nullptr;
		}
		if (key >= 0 && key < 128)
			behindVel[t][key] = 0;  // heard now: behindIn() does not strike it again
		tr[t].on().noteOn(key, vel);
		play.lastKey[t] = key;
		play.lastVel[t] = vel;
		play.lastTrack = t;
		play.noteN++;
		return &tr[t].on();
	}
	/// The sequence goes through the arpeggiator of its track when it is on (as ATELIER's).
	void seqOn(int t, int key, int vel) {
		if (play.dropped[t])
			return;
		play.seqLast[t] = key;
		play.seqVel[t] = vel;
		arp::Arp& a = play.arp[t];
		if (!a.on) {
			noteOn(t, key, vel);
			return;
		}
		if (key < 0 || key > 127 || a.find(key) >= 0)
			return;  // the hand gave it already
		const bool latch = a.latch;
		a.latch = false;  // a step does not replace what the hand latched
		a.press(key, vel);
		a.latch = latch;
		play.seqKey[t][key] = true;
	}
	void seqOff(int t, int key) {
		if (key >= 0 && key < 128 && play.seqKey[t][key]) {
			play.seqKey[t][key] = false;
			const int i = play.arp[t].find(key);
			if (i >= 0)
				play.arp[t].remove(i);
			return;
		}
		voiceOff(t, key);
	}
	void voiceOff(int t, int key) {
		if (key >= 0 && key < 128 && !hand[t][key])
			tr[t].on().a.noteOff(key);
	}
	struct ArpOut : arp::NoteSink {
		Lisiere* m;
		int t;
		ArpOut(Lisiere* x, int track) : m(x), t(track) {}
		void sinkOn(int note, int velocity) override { m->noteOn(t, note, velocity); }
		void sinkOff(int note) override { m->voiceOff(t, note); }
	};
	void arpQuiet(int t) {
		ArpOut o(this, t);
		play.arp[t].stop(o);
	}
	void arpTick(int t, int64_t tick) {
		if (!play.arp[t].on)
			return;
		ArpOut o(this, t);
		play.arp[t].swing = play.swing;
		play.arp[t].gateMod = 0.5f * play.now[PK_LENGTH];
		play.arp[t].onTick(tick, o);
	}
	/// On or off: nothing left sounding, no key left in it (the surface gives those under the hand again).
	void arpSwitch(int t, bool on) {
		if (on == play.arp[t].on)
			return;
		seq[t].allOff([&](int k) { seqOff(t, k); });
		arpQuiet(t);
		play.arp[t].clear();
		std::memset(play.seqKey[t], 0, sizeof(play.seqKey[t]));
		play.arp[t].on = on;
	}
	/// The mutes turned over (bit = track): a track that shuts lets its sequence's notes go.
	void turnMutes(uint8_t bits) {
		now().mutes ^= bits;
		silence();
	}
	/// (corrlis) BOUNCE let go: the notes the sequences hold now start on the engine (they were
	/// played on the tape), or a long chord would be missing until its next step.
	void soundHeld() {
		std::memset(behindVel, 0, sizeof(behindVel));
		behindAny = false;
		for (int t = 0; t < kTracks; t++)
			for (const auto& p : seq[t].playing)
				if (p.key >= 0 && !play.arp[t].on && !play.dropped[t])
					noteOn(t, p.key, std::max(1, play.seqVel[t]));
	}
	/// (lot6) The same after a mute of Core's: the notes the sequences started meanwhile (their
	/// velocity in behindVel) and hold for a sixteenth more at least, at the first sixteenth heard.
	uint8_t behindVel[kTracks][128] = {};
	bool behindAny = false;
	void behindIn() {
		for (int t = 0; t < kTracks; t++)
			for (const auto& p : seq[t].playing)
				if (p.key >= 0 && p.key < 128 && behindVel[t][p.key] && !play.arp[t].on && !play.dropped[t] && (p.hold || p.left >= machine::kTicksPerStep))
					noteOn(t, p.key, behindVel[t][p.key]);
		std::memset(behindVel, 0, sizeof(behindVel));
		behindAny = false;
	}
	/// ... and when the tape starts: every voice at silence, no old note rings at the thaw.
	void voicesOut() {
		for (int t = 0; t < kTracks; t++)
			tr[t].on().a.eng->kill();
	}
	void silence() {
		for (int t = 0; t < kTracks; t++)
			if (muted(t) || play.shut(t)) {
				seq[t].allOff([&](int k) { seqOff(t, k); });
				arpQuiet(t);
			}
	}
	static float lockReal(int p, float v) {
		return onde::lockReal(p, v);
	}
	/// The locks of the step before released, those of `st` played.
	void locks(int t, const atelier::SeqStep* st) {
		Track& k = tr[t];
		bool any = false;
		for (int& q : k.lockId) {
			any = any || q >= 0;
			q = -1;
		}
		if (st)
			for (int l = 0, n = 0; l < st->locks.kMax && n < 8; l++) {
				const int p = st->locks.id[l];
				if (p < 0 || p >= onde::P_COUNT)
					continue;
				if (st->locks.cond[l] && !core::trigCondPasses(st->locks.cond[l], seq[t].loop, seq[t].fill, seq[t].pre, false))
					continue;
				k.lockId[n] = p;
				k.lockV[n++] = st->locks.value[l];
				any = true;
			}
		if (any)
			refresh(t);
	}
	/// Core's tick; `bar`: a bar starts on it. The scene that waited, the mutes, then the steps.
	/// Returns 1 + the scene launched (+ 100: it was empty), 0 = none.
	int tick(int64_t t, float swing, bool bar) {
		int launched = 0;
		if (lastTick >= 0 && t != lastTick + 1)
			jumped(t);
		lastTick = t;
		hush(false);
		hushIn = coming() >= 0 && core::meter::isBarLine(t + 1) ? std::max(0, static_cast<int>(sr * (60.f / (24.f * std::max(20.f, bpm)) - kHush))) : -1;
		if (bar && barAgain)
			for (int i = 0; i < kTracks; i++)
				seq[i].pos = -1;
		barAgain = barAgain && !bar;
		if (bar) {
			if (queued >= 0) {
				const int q = queued;
				launched = 1 + q + (launch(q, true) ? 100 : 0);
			}
			if (muteWait) {
				turnMutes(muteWait);
				muteWait = 0;
			}
			if (play.soloWait) {
				play.solo ^= play.soloWait;
				play.soloWait = 0;
				silence();
			}
		}
		play.swing = swing;
		for (int i = 0; i < kTracks; i++) {
			if (!play.halted)
				step(i, t, swing);
			arpTick(i, t);
		}
		if (behindAny && !play.deaf && t % machine::kTicksPerStep == 0)
			behindIn();
		return launched;
	}
	/// The clock did not come here tick after tick: a bypass (the sequences go on where they would
	/// be), or it went back (from the bar).
	void jumped(int64_t t) {
		if (t <= lastTick) {
			join(t - 1);
			return;
		}
		for (int i = 0; i < kTracks; i++) {
			atelier::Seq& q = seq[i];
			q.allOff([&](int k) { seqOff(i, k); });
			q.skipped = true;
		}
	}
	/// The sequences where tick `t` (played already) is in its bar: a Set read while the clock runs lands
	/// a little before the bar or after it, its patterns stay on the beat. The first step, just missed, plays late.
	void join(int64_t t) {
		const int64_t bar = core::meter::barStart(std::max<int64_t>(0, t)), next = core::meter::nextBar(std::max<int64_t>(0, t));
		barAgain = next - t <= 24;
		for (int i = 0; i < kTracks; i++) {
			atelier::Seq& q = seq[i];
			const int rt = atelier::kRateTicks[q.rate], len = std::max(1, q.now().len);
			const int64_t first = (bar + rt - 1) / rt, at = t < 0 ? -1 : t / rt;
			q.allOff([&](int k) { seqOff(i, k); });
			q.loop = 0;
			q.rtWas = 0;
			// (corr3) a step the swing still holds back has not begun: it plays in its time (as ATELIER's joinBar)
			const int late = rt == machine::kTicksPerStep && t >= 0 ? core::swingTicks(at, play.swing) : 0;
			const int64_t begun = t >= 0 && t % rt < late ? at - 1 : at;
			q.pos = begun < first || (begun + 1) * rt >= next ? -1 : static_cast<int>((begun - first) % len);
			if (at == first && t - at * rt <= rt / 2 && q.pos == 0 && !play.halted) {
				q.pos = -1;
				step(i, at * rt, play.swing);
			}
		}
	}
	/// A tick of the sequence of track `i`, DENSITY and LENGTH on it.
	void step(int i, int64_t t, float swing) {
		atelier::Seq& q = seq[i];
		q.fill = play.fill || play.rackFill;
		play.dropped[i] = play.empty[i] = false;
		bool started = false;
		q.onTick(
		    t, swing,
		    [&](int k, int v) {
			    if (play.now[PK_LENGTH] != 0.f)
				    for (auto& p : q.playing)
					    if (p.key == k && !p.hold)
						    p.left = play.length(p.left);
			    seqOn(i, k, v);
		    },
		    [&](int k) { seqOff(i, k); },
		    [&](const atelier::SeqStep* st) {
			    started = st != nullptr;
			    play.dropped[i] = st && play.drops(q.pos, q.now());
			    play.empty[i] = !st;
			    locks(i, play.dropped[i] ? nullptr : st);
		    },
		    [&](int from, int to, int v) { return plays(i) && !play.dropped[i] && !play.arp[i].on && tr[i].on().a.slideTo(from, to, v); });
		if (started)
			q.tieGate = play.length(q.tieGate);
		if (play.empty[i] && play.seqLast[i] >= 0 && play.echoes(q.pos) && q.now().any()) {  // DENSITY: the last note again, softer
			bool busy = false;
			for (const auto& p : q.playing)
				busy = busy || p.key >= 0;
			if (!busy) {
				q.playing[0].key = play.seqLast[i];
				q.playing[0].hold = false;
				q.playing[0].left = play.length(std::max(1, atelier::kRateTicks[q.rate] / 2));
				const int vel = play.seqVel[i];
				seqOn(i, play.seqLast[i], std::max(1, vel * 7 / 10));
				play.seqVel[i] = vel;
			}
		}
	}
	/// The sequences stopped, the clock goes on (Session); a scene launched starts them again.
	void halt() {
		stopped();
		play.halted = true;
	}
	void stopped() {
		for (int t = 0; t < kTracks; t++) {
			seq[t].stop([&](int k) { seqOff(t, k); });
			locks(t, nullptr);
			play.seqLast[t] = -1;
			tr[t].on().parked = true;
		}
		play.halted = false;
		lastTick = -1;
		barAgain = joinDue = false;
		hush(false);
		hushIn = -1;
	}
	/// A track cut dry is at silence: its voices, its effects, its keys, all from nothing.
	void emptied(int t) {
		seq[t].allOff([&](int k) { seqOff(t, k); });
		arpQuiet(t);
		play.arp[t].clear();
		std::memset(play.seqKey[t], 0, sizeof(play.seqKey[t]));
		std::memset(hand[t], 0, sizeof(hand[t]));
		for (Deck& d : tr[t].deck) {
			if (!d.playing && d.fade <= 0.f)
				continue;  // free, or made ready for the scene that waits
			d.gen++;
			d.a.eng->kill();
			std::memset(d.a.keyDown, 0, sizeof(d.a.keyDown));
			d.a.heldN = 0;
			for (auto& i : d.a.chain->ins)
				i->restart();
			d.resL = d.resR = d.lastL = d.lastR = 0.f;
			d.asleep = true;
			if (!d.playing)
				d.fade = 0.f;
		}
	}

	// --- the sound -------------------------------------------------------------------------------------------
	/// Every kBlock samples.
	void block() {
		if (reload.exchange(false, std::memory_order_acq_rel)) {  // a patch read, a reset: everything as it says
			for (int t = 0; t < kTracks; t++) {
				Track& k = tr[t];
				k.prepared = -1;
				k.glideLeft = 0;
				for (int& q : k.lockId)
					q = -1;
				k.rest().load(slot(t), eco);
				k.on().leave();
				k.live = 1 - k.live;
				k.on().start();
				refresh(t);
			}
			rates();
		}
		if (joinDue && lastTick >= 0)
			join(lastTick);
		joinDue = false;
		const float was[3] = {play.now[PK_BRIGHT], play.now[PK_TAIL], play.now[PK_OCTAVE]};
		play.block();
		if (was[2] != play.now[PK_OCTAVE])
			rates();
		if (was[0] != play.now[PK_BRIGHT] || was[1] != play.now[PK_TAIL])
			for (int t = 0; t < kTracks; t++)
				refresh(t);
		if (const uint8_t cut = play.cutAsk.exchange(0, std::memory_order_acq_rel))
			for (int t = 0; t < kTracks; t++)
				play.cutting[t] = play.cutting[t] || ((cut >> t) & 1u);
		for (int t = 0; t < kTracks; t++)
			if (play.cutting[t] && (play.gate[t] <= 0.f || !tr[t].computes())) {
				emptied(t);
				play.cutting[t] = false;
			}
		for (int t = 0; t < kTracks; t++) {
			Track& k = tr[t];
			for (Deck& d : k.deck)
				d.block(bpm);
			if (k.glideLeft > 0) {
				k.glideLeft--;
				refresh(t);
			}
		}
		if (coming() >= 0)
			prepare(coming());  // a deck that was still ringing is free now
		if (hushIn >= 0 && (hushIn -= kBlock) < 0)
			hush(true);
		if (spread > 0)
			spread--;
		for (int i = 0; spread == 0 && i < 2 * kTracks; i++)
			if (tr[i / 2].deck[i % 2].startOne())
				spread = kSpread;
	}
	/// One sample: `out` = the four tracks (left, right), after their volume, their pan and the PLAY
	/// page; `roomL`, `roomR` = what its Space adds to the mix.
	float duckIn = 0.f;  // (corrlis) the side-chain bus, the module's at each sample
	bool ducks() const {
		for (int t = 0; t < kTracks; t++)
			if (now().duck[t] > 0.f || tr[t].duckDose > 0.f)
				return true;
		return xf.active();
	}
	void process(float out[kTracks][2]) {
		if (--count <= 0) {
			count = kBlock;
			block();
		}
		const float step = 1.f / ((eco ? kTailEco : kTail) * sr), smooth = 1.f / (0.005f * sr);
		const int sleepAfter = static_cast<int>(kSleep * sr);
		const Scene& sc = now();
		const Scene* to = xf.active() && xf.pattern != cur && scenes[xf.pattern].used ? &scenes[xf.pattern] : nullptr;
		for (int t = 0; t < kTracks; t++) {
			Track& k = tr[t];
			float vol = std::max(0.f, sc.vol[t] + play.volAdd[t]), pan = std::max(-1.f, std::min(1.f, sc.pan[t] + play.panAdd[t]));
			if (to) {
				vol += (to->vol[t] - vol) * xf.x;
				pan += (to->pan[t] - pan) * xf.x;
			}
			const float gl = vol * (pan > 0.f ? 1.f - pan : 1.f), gr = vol * (pan < 0.f ? 1.f + pan : 1.f);
			out[t][0] = out[t][1] = 0.f;
			float l, r;
			bool any = false;
			for (Deck& d : k.deck)
				if (d.process(l, r, step, sleepAfter)) {
					out[t][0] += l;
					out[t][1] += r;
					any = true;
				}
			// (corrlis) DUCK: the track's dose, glided as its volume; at 0 nothing computed.
			float dose = sc.duck[t], rel = sc.duckRel[t];
			if (to) {
				dose += (to->duck[t] - dose) * xf.x;
				rel += (to->duckRel[t] - rel) * xf.x;
			}
			k.duckDose += (dose - k.duckDose) * smooth;
			if (std::fabs(dose - k.duckDose) < 1e-5f)
				k.duckDose = dose;
			float dg = 1.f;
			if (k.duckDose > 0.f) {
				k.duck.follow(duckIn, rel, sr);
				dg = k.duck.gain(k.duckDose);
			}
			if (!any) {
				k.gl = gl;
				k.gr = gr;
				k.peak = 0.f;
				continue;
			}
			k.gl += (gl - k.gl) * smooth;
			k.gr += (gr - k.gr) * smooth;
			if (std::fabs(gl - k.gl) < 1e-5f)
				k.gl = gl;
			if (std::fabs(gr - k.gr) < 1e-5f)
				k.gr = gr;
			out[t][0] *= k.gl * dg;
			out[t][1] *= k.gr * dg;
			k.peak = std::max(k.peak * 0.9999f, std::fabs(out[t][0]) + std::fabs(out[t][1]));
		}
		play.process(out, roomL, roomR);
	}

	// --- the worker -------------------------------------------------------------------------------------------
	bool post(const Cmd& c) {
		if (!cmds.push(c))
			return false;
		cmdN.fetch_add(1, std::memory_order_acq_rel);
		return true;
	}
	Slot slotOf(const atelier::Parcel& p) {
		Slot s;
		s.s = p.s;
		for (int k = 0; k < onde::kUserSlots; k++)
			s.s.user[k] = paths.intern(p.path[k]);
		s.sample = paths.intern(p.sample);
		s.style = static_cast<uint8_t>(p.style);
		s.family = static_cast<uint8_t>(p.family);
		s.seed = p.seed;
		s.full = 1;
		s.setName(p.name);
		return s;
	}
	atelier::Parcel parcelOf(const Slot& s) const {
		atelier::Parcel p;
		p.s = s.s;
		for (int k = 0; k < onde::kUserSlots; k++)
			p.path[k] = paths.at(s.s.user[k]);
		p.sample = paths.at(s.sample);
		p.style = s.style;
		p.family = s.family;
		p.seed = s.seed;
		std::snprintf(p.name, sizeof(p.name), "%s", s.name);
		return p;
	}
	/// (1.6) The gain of a drawn sound, heard on what its track plays, its effects with it: a bar of its
	/// style, or two chords held. One note alone said nothing of a PAD's chords, 10 to 15 dB over the
	/// three others in PSY and CHILL. Four at kTrackLufs make the level one machine lands on.
	static constexpr float kTrackLufs = -24.f, kChordLufs = -25.f, kTrackCrest = 6.5f;
	float playedGain(const Slot& s, uint32_t seed) {
		maker->cur = s.s;
		maker->cur.trim = 1.f;
		auto r = maker->renderStart(60, 0.f, 0.f, 48000.f);
		onde::Engine& e = *r->e;
		e.kill();
		const bool chords = s.family == onde::R_PAD || s.family == onde::R_STRINGS || s.family == onde::R_TEXTURE;
		atelier::Pattern p;
		p.len = 16;
		if (!chords) {
			atelier::Dice d(seed);
			core::Liberty none(0.f, seed);
			atelier::lines::write(p, s.style, s.family == onde::R_BASS ? 36 : 60, d, none, theory::mood(0), 0);
		}
		levelmatch::Matcher m;
		m.setRate(48000.f);
		m.start(chords ? kChordLufs : kTrackLufs, 1.f);
		m.ceiling = kTrackCrest;
		m.doneBlocks = levelmatch::Matcher::kBlocksMax;
		constexpr int kStep = 6000;  // a sixteenth at 120
		static constexpr int kShape[2][3] = {{48, 51, 55}, {53, 56, 60}};
		int off = -1, note = 60;
		for (int i = 0; i < 20 * kStep; i++) {
			if (chords && i % (16 * kStep) == 0)
				for (int k = 0; k < 3; k++) {
					if (i)
						e.noteOff(kShape[0][k]);
					e.noteOn(kShape[i ? 1 : 0][k], 90);
				}
			else if (!chords && i % kStep == 0 && i < 16 * kStep && p.s[i / kStep].on()) {
				const atelier::SeqStep& a = p.s[i / kStep];
				if (off >= 0)
					e.noteOff(note);
				note = a.note[0];
				e.noteOn(note, a.vel);
				off = i + std::max(1, static_cast<int>(a.gate)) * kStep / 4;
			}
			if (off >= 0 && i >= off) {
				e.noteOff(note);
				off = -1;
			}
			if ((i & 4095) == 0)
				r->fx->serviceUi();
			float l, x;
			e.process(nullptr, l, x);
			const float dl = l, dr = x, w = onde::clamp01(e.v[onde::P_FXMIX]);
			r->fx->process(l, x);
			m.feed(dl + (l - dl) * w, dr + (x - dr) * w);
		}
		return m.blocks > 0 && std::isfinite(m.want) ? onde::clampf(m.want, 0.05f, 6.f) : s.s.trim;
	}
	Slot genSlot(const Slot& base, int style, int family, uint32_t seed, float dose, int law = atelier::kDrawLaw1) {
		Slot s = base;
		s.style = static_cast<uint8_t>(style < 0 || style >= atelier::kStyles ? 0 : style);
		s.family = static_cast<uint8_t>(family < 0 || family >= atelier::kFamilies ? 0 : family);
		s.seed = seed;
		maker->draw(s.s, s.style, s.family, seed, 1.f + 1.2f * dose, dose);
		if (law >= atelier::kDrawLaw2)
			atelier::Atelier::force(s.s, s.family, atelier::GenSet());
		// Four of them play at once: GEN keeps to what is light here (SEND and Browse bring any sound).
		s.s.v[onde::P_VOICES] = std::min(s.s.v[onde::P_VOICES], 8.f);
		for (int f = 0; f < 2; f++)
			s.s.v[onde::filtP(f, onde::FP_TYPE)] = ecoValue(onde::filtP(f, onde::FP_TYPE), s.s.v[onde::filtP(f, onde::FP_TYPE)]);
		for (int k = 0; k < onde::kFxSlots; k++) {
			const int f = s.s.fx.slot[k].fx;
			if (core::insdice::costly(f))
				onde::fxDice(s.s.fx, k, core::kInsertSpecs[f].family, atelier::insRoleOf(s.family), seed + 101u * static_cast<uint32_t>(k), true);
		}
		// (mot5 son) Its own gain, from a render as ATELIER's GEN: it kept the one of the sound it
		// replaces, whatever that was. A deck has no ear: no match to go on with.
		maker->levelAsk(s.s, s.family, base.s, atelier::GenSet());
		if (law >= atelier::kDrawLaw2 && !atelier::fams::own(s.family))
			s.s.trim = playedGain(s, seed);
		s.s.match = 0;
		s.full = 1;
		s.nameOfKind();
		return s;
	}
	void workDecks() {
		for (int t = 0; t < kTracks; t++)
			for (Deck& d : tr[t].deck)
				d.work(paths);
	}
	void work() {
		if (!maker) {
			maker = std::make_unique<atelier::Atelier>();
			maker->setSampleRate(48000.f);
		}
		atelier::Parcel in;
		if (atelier::SoundBus::get().take(atelier::SoundBus::TO_LISIERE, sentSeen, sendId.load(), in)) {
			Result r;
			r.kind = R_SENT;
			r.place = in.to.place;
			r.ticket = in.ticket;
			r.slot = slotOf(in);
			results.push(r);
		}
		Cmd c;
		while (cmds.pop(c)) {
			Result r;
			r.track = c.track;
			r.scene = c.scene;
			r.epoch = c.epoch;
			r.stamp = c.stamp;
			r.rev = c.rev;
			if (c.kind == C_RETURN)
				atelier::SoundBus::get().post(atelier::SoundBus::TO_ATELIER, parcelOf(c.base));
			else if (c.kind == C_GEN) {
				r.kind = R_GEN;
				r.slot = genSlot(c.base, c.style, c.family, c.seed, c.amount, c.law);
				results.push(r);
			}
			else {
				r.kind = R_MUTATE;
				r.slot = c.base;
				maker->cur = c.base.s;
				maker->family = c.base.family;
				maker->style = c.base.style;
				maker->undo.clear();
				maker->mutate(c.amount, c.seed);
				std::memcpy(r.slot.s.v, maker->cur.v, sizeof(r.slot.s.v));
				r.slot.s.fx = maker->cur.fx;
				r.slot.s.trim = maker->cur.trim;  // (1.6) as loud as it was; a deck has no ear to go on with
				r.slot.s.match = 0;
				r.slot.seed = c.seed;
				results.push(r);
			}
			cmdDone.fetch_add(1, std::memory_order_acq_rel);
			workDecks();  // a scene launched meanwhile does not wait for the four sounds of a GEN
		}
		workDecks();
	}
};

}  // namespace lisiere
