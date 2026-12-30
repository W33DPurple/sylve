// Chords — a chord driver for the synths: 8 chords of the current mood x 8
// flavors on the pads, voice leading between chords, latch / arpeggiator on
// the scene buttons, 8 saved progressions on the lower row, a generative
// player that wanders through them (ChordsGen.hpp), a quantizer input that
// makes any melody follow the chords. It plays the PushRack synths that sit
// directly next to it with no cable (core/NoteLink.hpp), and anything else
// through its jacks. Its own 6-voice synth is off unless asked for.
//
// Everything that decides what comes out is in ChordsCore.hpp (Rack-free,
// tested); this file is the module around it: params, jacks, the built-in
// voice, the display, the patch.
//
// Pads: column = scale degree (I..VII, then I an octave up), row = flavor
// (bottom: Basic, Wide, Low, High, 7th, 9th, Sus, Sparse).
#include "../plugin.hpp"
#include "../core/Instrument.hpp"
#include "../core/InstrumentPanel.hpp"
#include "../facades/ParamSheet.hpp"  // (app) its page
#include "../core/cernes/GuestGeom.hpp"  // (CERNES) its width, its identity
#include "ChordsCore.hpp"
#include "../core/HarmonyLink.hpp"
#include "SampledVoice.hpp"
#include "Voice.hpp"

#include <cstdio>

using namespace push;
using namespace voice;
using chordsgen::Arp;
using theory::Chord;
using theory::ChordFlavor;

namespace {

using chordscore::kVoices;
using chordsbank::kProgressionMax;
using chordsbank::kProgressions;
using chordsbank::Step;
constexpr const char* kArpRateNames[3] = {"1/8", "1/16", "1/32"};
/// The name of a degree in the scale ("IV", "I+": theory::degreeName).
struct DegreeName {
	char text[8];
	DegreeName(const theory::Scale& s, int degree) { theory::degreeName(s, degree, text, sizeof(text)); }
};

/// The built-in voice of one line.
struct SynthVoice {
	SubtractiveVoice synth;
	Adsr env;
	float pan = 0.f;
};

}  // namespace

struct Chords : Instrument
#ifdef PUSHRACK_APP
	, appcore::Small
#endif
{
	enum ParamId {
		TENSION_PARAM, SPREAD_PARAM, OCTAVE_PARAM, STRUM_PARAM,
		GLIDE_PARAM, BRIGHT_PARAM, LENGTH_PARAM, SPACE_PARAM,
		// Appended (the ids above are in saved patches): the generative player,
		// on the second page of the Device button.
		DRIFT_PARAM, DENSITY_PARAM, RANGE_PARAM,
		// Appended: what the synths get (encoders 7 and 6 while the built-in
		// voice is off), and what the quantizer follows.
		GATE_PARAM, VEL_PARAM, QMODE_PARAM,
		NUM_PARAMS
	};
	enum InputId { QNT_VOCT_INPUT, QNT_TRIG_INPUT, NUM_INPUTS };
	enum OutputId {
		POLY_VOCT_OUTPUT, POLY_GATE_OUTPUT, BASS_VOCT_OUTPUT, BASS_GATE_OUTPUT,
		LEAD_VOCT_OUTPUT, LEFT_OUTPUT, RIGHT_OUTPUT,
		// Appended: the ids above are in saved patches.
		POLY_VEL_OUTPUT, QNT_OUTPUT,
		NUM_OUTPUTS
	};
	enum LightId { NUM_LIGHTS };

	chordscore::Core core_;      // the instrument itself (ChordsCore.hpp)
	chordscore::Quantizer quant_;
	SynthVoice voices_[kVoices];
	Rng rng_;
	sampled::SampledVoice<kVoices> sampled_;  // an SFZ / WAV instrument instead of the synth
	bool sampGate_[kVoices] = {};

	// The synths next door ([0] = left, [1] = right): found again through Rack's
	// expander pointers at every sample, never kept from one sample to the next.
	struct Side {
		int64_t seen = -2;           // who was there at the last look
		Instrument* inst = nullptr;  // good for this sample only while the expander still names `seen`
		int voices = 0;
		const char* name = nullptr;  // literals of the neighbour's module
		const char* tag = nullptr;
		bool refused = false;
		int state = core::NoteLink::Off;
	};
	Side side_[2];
	// What the UI thread reads (the context menu, pushName()).
	std::atomic<int> sideVoices_[2];
	std::atomic<int> sideMode_[2];     // 0 = bass, 1 = lead, 2 = off
	std::atomic<int> sideAsk_[2];      // the menu asks for a mode, -1 = nothing
#ifdef PUSHRACK_APP
	int guestMode(int s, int set) override {
		if (set >= 0) sideAsk_[s].store(set, std::memory_order_relaxed);
		const int asked = sideAsk_[s].load(std::memory_order_relaxed);
		return asked >= 0 ? asked : sideMode_[s].load(std::memory_order_relaxed);
	}
#endif
	char nameBuf_[2][12] = {"CHORDS", "CHORDS"};
	std::atomic<int> nameFront_{0};
	Host host_{this};

	Chords() {
		for (int s = 0; s < 2; s++) {
			sideVoices_[s].store(0);
			sideMode_[s].store(0);
			sideAsk_[s].store(-1);
		}
		// Chords is a chord source for real synths first: its own voice is off
		// unless asked for (context menu, "Built-in voice").
		voiceEnabled.store(false, std::memory_order_relaxed);
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		configParam(TENSION_PARAM, 0.f, 3.f, 0.f, "Tension");
		configParam(SPREAD_PARAM, 0.f, 2.f, 0.f, "Spread");
		configParam(OCTAVE_PARAM, -2.f, 2.f, 0.f, "Octave");
		configParam(STRUM_PARAM, 0.f, 0.25f, 0.f, "Strum", " s");
		configParam(GLIDE_PARAM, 0.f, 0.5f, 0.f, "Glide", " s");
		configParam(BRIGHT_PARAM, 0.f, 1.f, 0.5f, "Bright (built-in voice)");
		configParam(LENGTH_PARAM, 0.05f, 4.f, 0.6f, "Length (release of the built-in voice)", " s");
		configParam(SPACE_PARAM, 0.f, 1.f, 0.2f, "Space (send A)");
		configParam(DRIFT_PARAM, 0.f, 1.f, chordsgen::kDefaultDrift, "Drift (generative player: 0 = as recorded, 100 = wanders)", " %", 0.f, 100.f);
		configParam(DENSITY_PARAM, 0.f, 1.f, 1.f, "Density (generative player: below 100, fewer and shorter chords)", " %", 0.f, 100.f);
		configParam(RANGE_PARAM, 0.f, 1.f, 0.5f, "Range (generative player: how far the voicing travels)", " %", 0.f, 100.f);
		configParam(GATE_PARAM, 0.f, 1.f, 1.f, "Gate (100 = legato, 90 to 99 = every chord struck again and held, below = a gate of 0.05 to 8 s)", " %", 0.f, 100.f);
		configParam(VEL_PARAM, 0.f, 1.f, 0.5f, "Velocity sent (100 = as played)", " %", 0.f, 200.f);
		configSwitch(QMODE_PARAM, 0.f, 1.f, 0.f, "Quantizer follows", {"the chord that sounds (the mood when none does)", "the mood"});
		configOutput(POLY_VOCT_OUTPUT, "V/oct (6 ch)");
		configOutput(POLY_GATE_OUTPUT, "Gate (6 ch)");
		configOutput(BASS_VOCT_OUTPUT, "Bass V/oct");
		configOutput(BASS_GATE_OUTPUT, "Bass gate");
		configOutput(LEAD_VOCT_OUTPUT, "Lead V/oct");
		configOutput(LEFT_OUTPUT, "Left");
		configOutput(RIGHT_OUTPUT, "Right");
		configOutput(POLY_VEL_OUTPUT, "Velocity (6 channels)");
		outputInfos[POLY_VEL_OUTPUT]->description = "The strength of each voice of the chord, 0 to 10 V: how hard the pad was hit, times the Velocity encoder. "
		"For a synth with a velocity input.";
		configInput(QNT_VOCT_INPUT, "Quantizer: V/oct to tune");
		inputInfos[QNT_VOCT_INPUT]->description = "Any melody (Turing Machine, Metropolis, LFO, sequencer): its voltage is brought to the nearest note of the "
		"chord that sounds, and comes out of QNT OUT. Without a chord, the scale of the mood is used. The melody "
		"follows the chords played.";
		configInput(QNT_TRIG_INPUT, "Quantizer: sampling trigger or gate");
		inputInfos[QNT_TRIG_INPUT]->description = "Connected: the input voltage is read only at each rising edge (1 V threshold), then held. The held note "
		"still follows chord changes. Not connected: the input is followed all the time.";
		configOutput(QNT_OUTPUT, "Quantizer: V/oct in tune");
		outputInfos[QNT_OUTPUT]->description = "The voltage of QNT IN brought onto the notes of the chord that sounds (or always onto the mood: context "
		"menu, or Device page). Connect it to a synth's V/OCT, with the same trigger on its GATE.";
		rng_.seed(777);
		for (int v = 0; v < kVoices; v++)
			voices_[v].pan = -0.5f + v * (1.f / (kVoices - 1));
		core_.tensionFill = 1;  // (corr2 melodie, M17) a new Push Chords: every step of Tension changes the chord
#ifdef PUSHRACK_APP
		openSeq();
#endif
	}

	// --- what the encoders turn ---------------------------------------------------
	/// The Rack param of encoder 0..7: with the built-in voice off, 6 and 7 are
	/// Velocity and Gate (Bright and Length would do nothing).
	int encoderParam(int encoder) const { return chordscore::encoderParam(encoder, voiceOn()); }
	chordscore::Settings settings() {
		chordscore::Settings s;
		s.octave = params[OCTAVE_PARAM].getValue();
		s.tension = params[TENSION_PARAM].getValue();
		s.spread = params[SPREAD_PARAM].getValue();
		s.strum = params[STRUM_PARAM].getValue();
		s.glide = params[GLIDE_PARAM].getValue();
		s.gate = params[GATE_PARAM].getValue();
		s.velocity = params[VEL_PARAM].getValue();
		s.colours = core_.colours;  // (corr melodie, M3)
		s.jazzVoicing = core_.jazzVoicing;  // (lot1512 son, 6)
		s.tensionFill = core_.tensionFill;  // (corr2 melodie, M17)
		return s;
	}
	/// What the core needs to know right now. `tick`: when what it is given happens.
	chordscore::World world(int64_t tick) {
		chordscore::World w;
		w.scale = &scale();
		w.root = root();
		w.running = running();
		w.tick = tick;
		w.shift = shiftHeld();
		w.set = settings();
		w.gen.drift = params[DRIFT_PARAM].getValue();
		w.gen.density = params[DENSITY_PARAM].getValue();
		w.gen.range = params[RANGE_PARAM].getValue();
		w.play = &play_;
		w.host = &host_;
		w.sideVoices[0] = side_[0].voices;
		w.sideVoices[1] = side_[1].voices;
		return w;
	}

	// Automation (core/PlayWrite.hpp): an encoder writes the lane of the Rack
	// param it turns; Undo is shared with the surface's own.
	int autoTarget(int encoder) const override { return encoderParam(encoder); }
#ifdef PUSHRACK_APP
	uint32_t undoStamp() const override { return core_.player.bank.undo.serial + allCount_; }
#else
	uint32_t undoStamp() const override { return core_.player.bank.undo.serial; }
#endif
	// The Device button (core/Device.hpp): Drift, Density and Range of the
	// generative player are its second page, with Gate, Velocity and the switch
	// of the quantizer.
	const core::DeviceMap* deviceMap() const override { return &chordsgen::device::kMap; }
	// Record: the instrument has no note memory, so the shared note loop
	// (core/PlayWrite.hpp) records the pads and plays them back as pads.
	core::RecordMode recordMode() const override { return core::RecordMode::Loop; }
	// The loop of a chord instrument starts on its first chord (PlayWrite.hpp).
	bool loopFromFirstNote() const override { return true; }
	void onLoopEvent(const PushEvent& e) override {
#ifdef PUSHRACK_APP
		if (!seqOn && e.type == PushEvent::Type::PadDown)
			return;
#endif
		core_.onLoopEvent(e, world(play_.lastTick));
	}
	void onLoopAux(int pad, int value) override { core_.onLoopAux(pad, value, world(play_.lastTick)); }
	// The scene buttons are latch and arpeggio: the loops are Record held + a
	// scene button. A loop holds the chord pads with their real timing and
	// lengths; the progressions of the lower row stay what they were.
	// Pedal 1: the latch, while the foot is down.
	int latchState() const override { return core_.latch ? 1 : 0; }
	void latchToggle() override { onPushEvent(PushEvent::sceneButton(0, true)); }
	// The Session page: the eight progressions are the patterns (a press on the
	// one that plays stops it), the note loops are a second column. With GEN on
	// the pattern that plays is the material of the generative player.
	int patternCount() const override { return kProgressions; }
	int currentPattern() const override { return core_.player.playing; }
	uint32_t usedPatterns() const override {
		uint32_t mask = 0;
		for (int p = 0; p < kProgressions; p++)
			mask |= core_.player.bank.prog[p].len > 0 ? 1u << p : 0u;
		return mask;
	}
	void selectPattern(int p) override { core_.select(p, world(currentTick())); }
	bool patternStops() const override { return true; }
	void stopPattern() override { core_.stop(world(currentTick())); }
	/// "CHORDS", or what it is clipped to: "CH>JUNO", "JUN+MINI".
	const char* pushName() const override { return nameBuf_[nameFront_.load(std::memory_order_acquire)]; }
	const char* buttonMapName() const override { return "CHORDS"; }  // (corr surface, B16) its map, whatever it shows
	PushColor pushColor() const override { return PushColor::Blue; }
	ButtonColor slotColor() const override { return ButtonColor::Yellow; }
	void onFocusChanged(bool focused) override {
		if (!focused)
			core_.onFocusLost();
	}

	/// What the player had to say (GEN on, CAPTURE...): two seconds on the display.
	void showNews() {
		chordsgen::Player& pl = core_.player;
		if (!pl.news)
			return;
		pl.news = false;
		flash("%s", pl.said);
	}

#ifdef PUSHRACK_APP
	// (app) What its page sets and shows (core/AppSmall.hpp): the settings, the pads, the eight rows of chords. A button of
	// the page does what the Push's does (the player, its Undo); a row edited there is one entry of the same Undo.
	enum Own { OW_LATCH, OW_ROWS, OW_ARP, OW_ARPRATE, OW_WANDER, OW_VOICE, OW_SEEN };
	enum PageAsk { PG_PAD, PG_PLAY, PG_RECORD, PG_PUT, PG_CUT, PG_COPY, PG_PASTE, PG_CLEAR, PG_CLEAR_ALL, PG_GEN, PG_MUTATE, PG_DICE, PG_KEEP, PG_ONTO };
	static constexpr const char* kArpWords[5] = {"OFF", "UP", "DOWN", "UP + DOWN", "RANDOM"};
	static constexpr const char* kRowWords[4] = {"PLAIN", "JAZZ", "JAZZ ROOTLESS", "JAZZ DROP 2"};
	int clicked_ = -1;  // the pad clicked, let go by itself
	float clickLeft_ = 0.f;
	bool seqWas_ = true;
	chordsbank::Progression clip_;
	std::atomic<bool> clipOn_{false};
	chordsbank::Progression all_[kProgressions];  // before "Clear all eight": what Undo brings back, while nothing else was kept
	unsigned allCount_ = 0, allSerial_ = 0;
	bool allArmed_ = false, allUndone_ = false;
	std::atomic<uint32_t> rowSaid[kProgressions][kProgressionMax] = {};  // degree + 1, flavour, ticks: 4, 4, 16 bits
	std::atomic<int> rowLen[kProgressions] = {};
	std::atomic<uint32_t> nowSaid{0};  // the row that plays, its chord, the row that records, the pad lit: + 1 each; a chord sounds
	std::atomic<uint64_t> notesSaid{0};  // a byte a note of the chord, over the root, + 64; 0: no more
	const appcore::SmallParam* smallParams(int& n) const override {
		static const appcore::SmallParam k[] = {
			{"TENSION", TENSION_PARAM, 1, "%.0f"},
			{"SPREAD", SPREAD_PARAM, 1, "%.0f"},
			{"OCTAVE", OCTAVE_PARAM, 1, "%+.0f"},
			{"STRUM", STRUM_PARAM, 1, "%.0f ms", 1000.f},
			{"GLIDE", GLIDE_PARAM, 1, "%.0f ms", 1000.f},
			{"BRIGHT", BRIGHT_PARAM, 1, "%.0f%%", 100.f},
			{"LENGTH", LENGTH_PARAM, 1, "%.2f s"},
			{"SPACE", SPACE_PARAM, 1, "%.0f%%", 100.f},
			{"DRIFT", DRIFT_PARAM, 1, "%.0f%%", 100.f},
			{"DENSITY", DENSITY_PARAM, 1, "%.0f%%", 100.f},
			{"RANGE", RANGE_PARAM, 1, "%.0f%%", 100.f},
			{"GATE", GATE_PARAM, 1, nullptr, 1.f, nullptr, chordscore::gateText},
			{"VEL", VEL_PARAM, 1, "%.0f%%", 200.f},
			{"QMODE", QMODE_PARAM},
		};
		return appcore::allOf(k, n);
	}
	const appcore::SmallOwn* smallOwns(int& n) const override {  // in the order of Own
		static const appcore::SmallOwn k[] = {
			{"LATCH", "The chord goes on", 0.f, 1.f, 1.f, appcore::kOffOn},
			{"ROWS", "The eight rows", 0.f, 3.f, 0.f, kRowWords},
			{"ARP", "Arpeggio", 0.f, 4.f, 0.f, kArpWords},
			{"ARPRATE", "Arpeggio speed", 0.f, 2.f, 1.f, kArpRateNames},
			{"WANDER", "Wanders", 0.f, 1.f, 0.f, appcore::kOffOn},
			{"VOICE", "Its own sound", 0.f, 1.f, 0.f, appcore::kOffOn},
			{"SEEN", "Seen", 0.f, 1048575.f, 0.f, nullptr, "%.0f", 1.f, 1, true},
		};
		return appcore::allOf(k, n);
	}
	float ownGet(int n, int) const override {
		switch (n) {
			case OW_LATCH: return core_.latch ? 1.f : 0.f;
			case OW_ROWS: return core_.colours ? 1.f + static_cast<float>(core_.jazzVoicing) : 0.f;
			case OW_ARP: return static_cast<float>(core_.perf.arp.mode);
			case OW_ARPRATE: return static_cast<float>(core_.perf.arp.rate);
			case OW_WANDER: return core_.player.genOn ? 1.f : 0.f;
			case OW_VOICE: return voiceOn() ? 1.f : 0.f;
			case OW_SEEN: {  // changes with the rows and what sounds: the page reads them again
				uint32_t h = nowSaid.load(std::memory_order_relaxed);
				const uint64_t notes = notesSaid.load(std::memory_order_relaxed);
				h = ((h * 16777619u) ^ static_cast<uint32_t>(notes)) * 16777619u ^ static_cast<uint32_t>(notes >> 32);
				for (int r = 0; r < kProgressions; r++) {
					const int len = rowLen[r].load(std::memory_order_relaxed);
					h = h * 16777619u ^ static_cast<uint32_t>(len);
					for (int i = 0; i < len; i++)
						h = h * 16777619u ^ rowSaid[r][i].load(std::memory_order_relaxed);
				}
				return static_cast<float>((h ^ (h >> 20)) & 0xFFFFF);
			}
			default: return 0.f;
		}
	}
	/// `f` with the player of the machine, as a button of the Push at this moment.
	template <typename F>
	void onPlayer(F&& f) {
		const chordscore::World w = world(currentTick());
		core_.player.params = w.gen;
		core_.now = w.tick;
		chordscore::Core::Out out(&core_, w);
		f(core_.player, w, core_.context(w), out);
		showNews();
	}
	void ownSet(int n, int, float v) override {
		const int i = static_cast<int>(v);
		switch (n) {
			case OW_LATCH:  // as scene button 1
				core_.latch = i != 0;
				if (!core_.latch && core_.heldDegree < 0)
					core_.perf.release();
				break;
			case OW_ROWS: core_.colours = i > 0 ? 1 : 0, core_.jazzVoicing = i > 1 ? i - 1 : 0; break;
			case OW_ARP:
				if (i != core_.perf.arp.mode)
					core_.perf.setArp(i ? i : core_.perf.arp.mode);  // the same again: off
				break;
			case OW_ARPRATE: core_.perf.arp.rate = i; break;
			case OW_WANDER:
				if ((i != 0) != core_.player.genOn)
					onPlayer([this](chordsgen::Player& p, const chordscore::World& w, const chordsgen::Ctx& c, chordsgen::Sink& out) { p.toggleGen(w.tick, c, play_, host_, out); });
				break;
			case OW_VOICE: voiceEnabled.store(i != 0, std::memory_order_relaxed); break;
			default: break;
		}
	}
	static Step plainStep(int degree, int flavor) {  // a chord written by hand: a bar
		Step s = {static_cast<int8_t>(degree), static_cast<int8_t>(flavor)};
		s.ticks = static_cast<int16_t>(core::meter::ticksPerBar());
		return s;
	}
	/// Four chords, the first at home, the last on the fifth; `nearly`: a third of the chords of the row, others.
	void newRow(chordsbank::Progression& p, bool nearly) {
		static constexpr int kFlavors[5] = {0, 1, 4, 5, 6};
		if (nearly && p.len > 0) {
			for (int i = 0; i < p.len; i++) {
				Step& s = p.step[i];
				if (s.rest() || !rng_.chance(0.35f))
					continue;
				if (i > 0 && rng_.chance(0.5f))
					s.degree = static_cast<int8_t>(rng_.below(7));
				else
					s.flavor = static_cast<int8_t>(kFlavors[rng_.below(5)]);
				s.inv = s.wide = s.tens = 0;
			}
			return;
		}
		p = chordsbank::Progression();
		for (p.len = 0; p.len < 4; p.len++)
			p.step[p.len] = plainStep(p.len == 0 ? 0 : p.len == 3 ? 4 : rng_.below(7), kFlavors[rng_.below(5)]);
	}
	/// A row was changed: what plays follows, and stops where it holds nothing any more.
	void rowsChanged() {
		onPlayer([](chordsgen::Player& p, const chordscore::World& w, const chordsgen::Ctx& c, chordsgen::Sink& out) {
			if (p.playing >= 0 && p.bank.prog[p.playing].len <= 0)
				out.release();
			p.sync(w.tick, c, out);
		});
	}
	void rowEdit(int r, const char* what) { core_.player.bank.undo.keep(r, core_.player.bank.prog[r], "progression %d %s", r + 1, what); }
	/// "Clear all eight" is the last thing kept: Undo is its own.
	bool allNewest() const { return allArmed_ && core_.player.bank.undo.serial == allSerial_; }
	void allSwap() {
		for (int r = 0; r < kProgressions; r++)
			std::swap(all_[r], core_.player.bank.prog[r]);
		allUndone_ = !allUndone_;
		rowsChanged();
		flash("%s: eight progressions cleared", allUndone_ ? "UNDO" : "REDO");
	}
	void clickPad(int pad) {
		if (clicked_ >= 0)
			core_.onPushEvent(PushEvent::padUp(clicked_ / 8, clicked_ % 8), world(currentTick()));
		core_.onPushEvent(PushEvent::padDown(pad / 8, pad % 8, 96), world(currentTick()));
		clicked_ = pad, clickLeft_ = 0.5f;
	}
	void rackCopySceneFrom(int from, int to) override { editor.act(PG_ONTO, from * kProgressions + to); }  // (window) a row pasted on another
	void smallAsk(const core::EditAsk& a) override {
		chordsbank::Bank& bank = core_.player.bank;
		if (a.op == core::EA_SCENE && a.b >= 0 && a.b < kProgressions) {  // a row, from the scenes of the window
			if (a.a == core::SC_GO || a.a == core::SC_NOW)
				core_.select(a.b, world(currentTick()));
			else if (a.a == core::SC_CLEAR) {
				if (bank.clear(a.b))
					rowsChanged();
			}
			else if (a.a != core::SC_CHAIN && core_.player.playing >= 0 && core_.player.playing != a.b) {
				rowEdit(a.b, "overwritten");
				bank.prog[a.b] = bank.prog[core_.player.playing];
			}
			return;
		}
		if (a.op != core::EA_ACTION || a.b < 0)
			return;
		const int r = a.b;  // the row, where that is all it says
		if (a.a >= PG_COPY && a.a <= PG_MUTATE && r >= kProgressions)
			return;
		switch (a.a) {
			case PG_PAD:
				if (a.b < 64)
					clickPad(a.b);
				break;
			case PG_PLAY:
				if (r < kProgressions)
					onPlayer([this, r](chordsgen::Player& p, const chordscore::World& w, const chordsgen::Ctx& c, chordsgen::Sink& out) {
						p.genStarted = false;
						if (p.playing == r)
							p.stop(w.tick, c, out);
						else
							p.select(r, w.tick, c, out);
					});
				break;
			case PG_RECORD:  // the button of the row held, or let go
				if (bank.recording < 0 && r < kProgressions)
					bank.hold(r);
				else if (bank.recorded == 0)
					bank.recording = -1;
				else if (bank.recording >= 0)
					bank.release(bank.recording, currentTick());
				break;
			case PG_PUT: {  // row, place, flavour, degree: a chord there, or one more at the end
				const int row = a.b >> 10, at = (a.b >> 6) & 15;
				if (row >= kProgressions)
					break;
				chordsbank::Progression& p = bank.prog[row];
				if (at > p.len)
					break;
				rowEdit(row, "chord written");
				if (at == p.len)
					p.step[p.len++] = plainStep(a.b & 7, (a.b >> 3) & 7);
				else {
					const int16_t ticks = p.step[at].ticks;
					p.step[at] = plainStep(a.b & 7, (a.b >> 3) & 7), p.step[at].ticks = ticks;
				}
				rowsChanged();
				break;
			}
			case PG_CUT: {  // row, place
				const int row = a.b >> 4, at = a.b & 15;
				if (row >= kProgressions || at >= bank.prog[row].len)
					break;
				chordsbank::Progression& p = bank.prog[row];
				rowEdit(row, "chord taken away");
				for (int i = at; i + 1 < p.len; i++)
					p.step[i] = p.step[i + 1];
				p.step[--p.len] = Step();
				rowsChanged();
				break;
			}
			case PG_COPY: clip_ = bank.prog[r], clipOn_.store(clip_.len > 0, std::memory_order_relaxed); break;
			case PG_PASTE:
				if (clip_.len > 0) {
					rowEdit(r, "overwritten");
					bank.prog[r] = clip_;
					rowsChanged();
				}
				break;
			case PG_ONTO: {
				const int from = a.b / kProgressions, to = a.b % kProgressions;
				if (from >= kProgressions || from == to || bank.prog[from].len <= 0)
					break;
				rowEdit(to, "overwritten");
				bank.prog[to] = bank.prog[from];
				rowsChanged();
				break;
			}
			case PG_CLEAR:
				if (bank.clear(r))
					rowsChanged();
				break;
			case PG_CLEAR_ALL:
				if (bank.firstUsed() < 0)
					break;
				for (int k = 0; k < kProgressions; k++)
					all_[k] = bank.prog[k], bank.prog[k] = chordsbank::Progression();
				allSerial_ = bank.undo.serial, allArmed_ = true, allUndone_ = false, allCount_++;
				rowsChanged();
				break;
			case PG_GEN:
			case PG_MUTATE:
				rowEdit(r, a.a == PG_GEN ? "replaced" : "changed");
				newRow(bank.prog[r], a.a == PG_MUTATE);
				rowsChanged();
				break;
			case PG_DICE: core_.player.reroll(), showNews(); break;
			case PG_KEEP: core_.player.capture(), showNews(); break;
			default: break;
		}
	}
	void smallShow() override {
		const chordsgen::Player& pl = core_.player;
		const chordscore::Performer& pf = core_.perf;
		for (int r = 0; r < kProgressions; r++) {
			const chordsbank::Progression& p = pl.bank.prog[r];
			for (int i = 0; i < p.len; i++)
				rowSaid[r][i].store(static_cast<uint32_t>((p.step[i].degree + 1) & 15) | static_cast<uint32_t>(p.step[i].flavor & 15) << 4 | static_cast<uint32_t>(p.step[i].ticks & 0xFFFF) << 8, std::memory_order_relaxed);
			rowLen[r].store(p.len, std::memory_order_relaxed);
		}
		nowSaid.store(static_cast<uint32_t>((pl.playing + 1) & 15) | static_cast<uint32_t>((pl.position() + 1) & 31) << 4 | static_cast<uint32_t>((pl.bank.recording + 1) & 15) << 9
		              | static_cast<uint32_t>((pf.litDegree + 1) & 15) << 13 | static_cast<uint32_t>((pf.litRow + 1) & 15) << 17 | (pf.chordOn ? 1u << 21 : 0u), std::memory_order_relaxed);
		uint64_t notes = 0;
		for (int i = 0; pf.chordOn && i < pf.voicing.sound.size && i < 8; i++)
			notes |= static_cast<uint64_t>(math::clamp(pf.voicing.sound.pitches[i] - root() + 64, 1, 127)) << (8 * i);
		notesSaid.store(notes, std::memory_order_relaxed);
	}
	void pageTick(float dt) {
		smallTick();
		if (clicked_ >= 0 && (clickLeft_ -= dt) <= 0.f) {
			core_.onPushEvent(PushEvent::padUp(clicked_ / 8, clicked_ % 8), world(currentTick()));
			clicked_ = -1;
		}
		if (seqOn != seqWas_) {  // SEQ OFF: its rows stop, the hand and the arpeggio go on
			seqWas_ = seqOn;
			if (seqOn)
				core_.player.resync = true;
			else if (!core_.handOwns)
				onPanic();
		}
	}
#endif

	// --- Push events ------------------------------------------------------------
	void onPushEvent(const PushEvent& e) override {
#ifdef PUSHRACK_APP
		if (e.type == PushEvent::Type::Button && e.button == push::Button::Undo && e.down && allNewest()) {
			allSwap();
			return;
		}
#endif
		if (e.type == PushEvent::Type::Encoder) {
			onEncoder(static_cast<int>(e.encoder), e.delta);
			return;
		}
		bool sideKey = e.type == PushEvent::Type::LowerButton && e.down && shiftHeld() && e.index >= 6;
		core_.onPushEvent(e, world(currentTick()));
		if (sideKey)
			saySide(e.index - 6);
		showNews();
	}

	void onEncoder(int idx, int delta) {
		int id = encoderParam(idx);
		if (id < 0)
			return;
		ParamQuantity* q = paramQuantities[id];
		float range = q->maxValue - q->minValue;
		float step = range * 0.02f * delta * (shiftHeld() ? 0.1f : 1.f);
		if (id == TENSION_PARAM || id == SPREAD_PARAM || id == OCTAVE_PARAM)
			step = delta > 0 ? 1.f : -1.f;
		params[id].setValue(math::clamp(params[id].getValue() + step, q->minValue, q->maxValue));
	}

	// --- clock --------------------------------------------------------------------
	void onTransportReset() override { core_.player.onTransportReset(); }
	/// Stop, PANIC: the chord is let go, or the synth next door holds it for ever (LATCH stays on).
	void onPanic() override {
		core_.player.offAt = -1;
		core_.perf.release();
	}
	void onHush() override { onPanic(); }  // (lot36) LATCH stays on: the next chord latches
	bool ran_ = false;
	void onTick(int64_t tick) override {
#ifdef PUSHRACK_APP
		if (!seqOn) {
			core_.now = tick;
			core_.perf.arpTick(tick, settings(), [this](int n) { return n <= 0 ? 0 : static_cast<int>(core_.rng.uniform() * static_cast<float>(n)); });
			return;
		}
#endif
		core_.onTick(tick, world(tick));
	}

	// --- the synths next door -------------------------------------------------------
	/// What the side does, as the displays say it.
	const char* sideDoes(int s) const {
		const Side& sd = side_[s];
		return chordscore::sideText(core_.sideOn[s], core_.sideRole(s, sd.voices), sd.state, sd.refused);
	}
	void saySide(int s) {
		const Side& sd = side_[s];
		if (!sd.name)
			flash("%s: no PushRack synth next to Chords", s == 0 ? "LEFT" : "RIGHT");
		else if (sd.voices > 1)
			flash("%s %s: %s", s == 0 ? "<" : ">", sd.name, core_.sideOn[s] ? "chords" : "off");
		else
			flash("%s %s: %s", s == 0 ? "<" : ">", sd.name, !core_.sideOn[s] ? "off" : core_.sideMono[s] == core::NoteLink::Lead ? "lead" : "bass");
	}
	/// Every sample: who is next door, and the notes it gets.
	void driveNeighbours(const ProcessArgs& args, const chordscore::Settings& set) {
		bool changed = false;
		for (int s = 0; s < 2; s++) {
			Side& sd = side_[s];
			// The menu asked for a mode (UI thread).
			int ask = sideAsk_[s].exchange(-1, std::memory_order_relaxed);
			if (ask >= 0) {
				core_.sideOn[s] = ask != 2;
				if (ask != 2)
					core_.sideMono[s] = ask == 1 ? core::NoteLink::Lead : core::NoteLink::Bass;
			}
			Module* m = s == 0 ? leftExpander.module : rightExpander.module;
			int64_t there = m ? m->id : -1;
			if (there != sd.seen) {
				sd.seen = there;
				sd.inst = dynamic_cast<Instrument*>(m);
				sd.voices = sd.inst ? sd.inst->linkVoices() : 0;
				if (sd.voices <= 0)
					sd.inst = nullptr;
				sd.name = sd.inst ? sd.inst->pushName() : nullptr;
				sd.tag = sd.inst ? sd.inst->linkTag() : nullptr;
				sd.refused = false;
				sd.state = core::NoteLink::Off;
				changed = true;
			}
			if (m && sd.inst) {
				core::NoteLink& link = sd.inst->noteLink;
				if (core_.sideOn[s]) {
					core::NoteFrame f;
					core_.perf.frame(set, sd.voices, core_.sideMono[s], f);
					sd.refused = !link.write(args.frame, id, f, core_.sideRole(s, sd.voices), "CHORDS");
					sd.state = sd.refused ? static_cast<int>(core::NoteLink::Off) : static_cast<int>(link.state());
				}
				else {
					link.drop(id);
					sd.state = core::NoteLink::Off;
				}
			}
			sideVoices_[s].store(sd.voices, std::memory_order_relaxed);
			sideMode_[s].store(!core_.sideOn[s] ? 2 : core_.sideMono[s] == core::NoteLink::Lead ? 1 : 0, std::memory_order_relaxed);
		}
		if (changed) {
			int back = 1 - nameFront_.load(std::memory_order_relaxed);
			chordscore::rowName(side_[0].tag, side_[1].tag, nameBuf_[back], 9);
			nameFront_.store(back, std::memory_order_release);
		}
	}

	// --- audio --------------------------------------------------------------------
	void processAudio(const ProcessArgs& args) override {
#ifdef PUSHRACK_APP
		pageTick(args.sampleTime);
#endif
		spaceSend.store(params[SPACE_PARAM].getValue(), std::memory_order_relaxed);
		float bright = params[BRIGHT_PARAM].getValue();
		float release = params[LENGTH_PARAM].getValue();
		chordscore::Settings set = settings();
		chordscore::Performer& perf = core_.perf;
		if (const bool run = running(); run != ran_) {
			ran_ = run;
			if (!run)
				onPanic();
		}
		bool voice = voiceOn();
		for (int v = 0; v < kVoices; v++)
			perf.line[v].tail = voice && voices_[v].env.active();
		perf.advance(args.sampleTime, set);
		driveNeighbours(args, set);
		// The chord of the moment, for the instruments that follow it (Push Chant:
		// core/HarmonyLink.hpp). The last chord stays published once released.
		{
			core::HarmonyFrame hf;
			const theory::Chord& sound = perf.voicing.sound;
			hf.chord = perf.chordOn && sound.size > 0;
			hf.mask = sound.size > 0 ? chordscore::chordMask(sound) : 0;
			hf.rootPc = theory::floorMod(sound.root, 12);
			hf.degree = perf.litDegree;
			hf.flavor = perf.litFlavor < 0 ? 0 : perf.litFlavor;
			core::HarmonyBus::get().publish(id, args.frame, hf);
		}

		float l = 0.f, r = 0.f;
		outputs[POLY_VOCT_OUTPUT].setChannels(kVoices);
		outputs[POLY_GATE_OUTPUT].setChannels(kVoices);
		outputs[POLY_VEL_OUTPUT].setChannels(kVoices);
		sampled_.swapIn();
		bool useSampled = sampled_.ready();
		sampled_.release = std::max(0.05f, release);
		for (int v = 0; v < kVoices; v++) {
			const chordscore::Line& line = perf.line[v];
			SynthVoice& sv = voices_[v];
			bool gate = line.gate;
			outputs[POLY_VOCT_OUTPUT].setVoltage(line.pitch, v);
			outputs[POLY_GATE_OUTPUT].setVoltage(gate ? 10.f : 0.f, v);
			outputs[POLY_VEL_OUTPUT].setVoltage(chordscore::Performer::velOut(line.vel, set) * 10.f, v);
			if (gate && !sv.env.gate) {
				// A voice still sounding (held over from the last chord, or in its
				// release) keeps its phase: restarting the oscillator there clicks.
				bool sounding = sv.env.active();
				sv.env.setGate(true);
				if (!sounding)
					sv.synth.reset(rng_.uniform());
			}
			else if (!gate && sv.env.gate)
				sv.env.setGate(false);
			if (!voice)
				continue;
			if (useSampled) {
				if (gate && !sampGate_[v])
					sampled_.noteOn(v, static_cast<int>(std::lround(line.pitch * 12.f)), line.vel, args.sampleRate, sv.pan);
				else if (!gate && sampGate_[v])
					sampled_.noteOff(v);
				sampGate_[v] = gate;
				continue;
			}
			sampGate_[v] = false;
			float env = sv.env.process(args.sampleTime, 0.006f, 0.6f, 0.65f, release);
			if (env <= 0.f)
				continue;
			float hz = voltsToFreq(line.pitch);
			// Filter: tracks the note, opens with brightness / energy / velocity,
			// and follows the envelope so every chord has an attack.
			float open = std::exp2(4.8f * (bright * 0.7f + core_.energy * 0.3f));
			float cutoff = hz * 0.8f + 220.f * open * (0.2f + 0.8f * env) * (0.5f + 0.7f * line.vel);
			float out = sv.synth.process(args.sampleRate, hz, 0.35f, 0.55f, cutoff, 0.22f, 0.4f) * env * line.vel * 1.9f;
			float gl, gr;
			panGains(sv.pan, gl, gr);
			l += out * gl;
			r += out * gr;
		}
		if (voice)
			sampled_.process(args.sampleTime, l, r);
		const float outL = softClip(l * 0.5f) * 5.f, outR = softClip(r * 0.5f) * 5.f;
		outputs[LEFT_OUTPUT].setVoltage(outL);
		outputs[RIGHT_OUTPUT].setVoltage(outR);
		// (corr3) No cable: Core mixes the built-in voice (its channel, Space). Never switched on: no channel taken.
		if (voice || audioLink.used())
			shareAudio(args, outL, outR, outputs[LEFT_OUTPUT].isConnected() || outputs[RIGHT_OUTPUT].isConnected());
		outputs[BASS_VOCT_OUTPUT].setVoltage(perf.bass);
		outputs[LEAD_VOCT_OUTPUT].setVoltage(perf.lead);
		outputs[BASS_GATE_OUTPUT].setVoltage(perf.anyGate() ? 10.f : 0.f);

		// The quantizer: any melody, on the notes of the chord that sounds.
		if (outputs[QNT_OUTPUT].isConnected()) {
			bool chord = params[QMODE_PARAM].getValue() < 0.5f && perf.chordOn && perf.voicing.sound.size > 0;
			uint16_t mask = chord ? chordscore::chordMask(perf.voicing.sound) : chordscore::moodMask(scale(), root());
			outputs[QNT_OUTPUT].setVoltage(quant_.process(inputs[QNT_VOCT_INPUT].getVoltage(), inputs[QNT_TRIG_INPUT].isConnected(),
			                                              inputs[QNT_TRIG_INPUT].getVoltage(), mask));
		}
	}

	// --- Push view ------------------------------------------------------------------
	/// The names of the buttons, shown while Select or Shift is held (core/Guide.hpp).
	void legend(core::Legend& l, bool shiftLayer) const override {
		chordsgen::legend(l, shiftLayer, core_.player, core_.latch, core_.perf.arp.mode, core_.perf.arp.rate);
		if (shiftLayer)
			for (int s = 0; s < 2; s++) {
				char name[9];
				std::snprintf(name, sizeof(name), "%s%.7s", s == 0 ? "<" : ">", side_[s].tag ? side_[s].tag : "none");
				l.setLower(6 + s, name, side_[s].name ? sideDoes(s) : "");
			}
	}

	void render(core::Canvas& c) override {
		const theory::Scale& s = scale();
		const chordscore::Performer& perf = core_.perf;
		const chordsgen::Player& player = core_.player;
		const chordsbank::Bank& bank = player.bank;
		const Arp& arp = perf.arp;
		bool latch = core_.latch;
		int playing = player.playing;
		for (int col = 0; col < 8; col++) {
			int family = theory::degreeFamily(s, col);
			PushColor hue = family == 0 ? PushColor::Blue : family == 1 ? PushColor::Orchid : PushColor::Red;
			bool active = perf.chordOn && col == perf.litDegree;
			for (int row = 0; row < 8; row++) {
				PushColor pc = active ? (row == perf.litRow ? PushColor::White : hue) : (row == 0 ? hue : dim(hue));
				if (row >= 4 && !active)
					pc = dark(hue);
				c.setPad(row, col, pc);
			}
		}
		c.setScene(0, latch ? ButtonColor::Green : ButtonColor::Amber, latch ? Led::Full : Led::Dim);
		for (int i = 1; i <= 4; i++)
			c.setScene(i, arp.mode == i ? ButtonColor::Green : ButtonColor::Amber, arp.mode == i ? Led::Full : Led::Dim);
		for (int i = 5; i < 8; i++)
			c.setScene(i, arp.rate == i - 5 ? ButtonColor::Yellow : ButtonColor::Amber, arp.rate == i - 5 ? Led::Full : Led::Dim);
		for (int i = 0; i < 8; i++) {
			bool has = bank.prog[i].len > 0;
			// The material of the generative player is yellow instead of green.
			c.setLower(i, bank.recording == i ? ButtonColor::Red : playing == i ? (player.genOn ? ButtonColor::Yellow : ButtonColor::Green) : ButtonColor::Amber,
			           bank.recording == i || playing == i ? Led::Full : (has ? Led::Dim : Led::Off));
		}
		if (shiftHeld()) {
			// The Shift layer: GEN, RE-ROLL, CAPTURE, and the two synths next door.
			c.setLower(0, player.genOn ? ButtonColor::Yellow : ButtonColor::Amber, player.genOn ? Led::Full : Led::Dim);
			c.setLower(1, ButtonColor::Amber, Led::Dim);
			c.setLower(2, ButtonColor::Amber, player.histCount > 0 && bank.firstFree() >= 0 ? Led::Dim : Led::Off);
			for (int i = 3; i < 6; i++)
				c.setLower(i, ButtonColor::Amber, Led::Off);
			for (int sd = 0; sd < 2; sd++)
				c.setLower(6 + sd, core_.sideOn[sd] ? ButtonColor::Green : ButtonColor::Amber,
				           !side_[sd].name ? Led::Off : core_.sideOn[sd] ? Led::Full : Led::Dim);
		}
		c.setButton(push::Button::OctaveUp, core_.octaveShift > 0 ? Led::Full : Led::Dim);
		c.setButton(push::Button::OctaveDown, core_.octaveShift < 0 ? Led::Full : Led::Dim);
		c.setButton(push::Button::Delete, Led::Dim);
		c.setButton(push::Button::Undo, bank.undo.armed ? Led::Dim : Led::Off);
		c.setButton(push::Button::Shift, shiftHeld() ? Led::Full : Led::Dim);

		char buf[24];
		chordscore::World w = world(currentTick());
		chordsgen::Ctx ctx = core_.context(w);
		bool resting = player.active() && player.cur.index >= 0 && player.cur.step.rest() && !perf.chordOn;
		if (!player.genOn)
			std::snprintf(buf, sizeof(buf), "CHORDS");
		else if (player.source == chordsgen::Player::Loop)
			std::snprintf(buf, sizeof(buf), "CHORDS GEN L%d", player.sourceKey + 1);
		else if (playing >= 0)
			std::snprintf(buf, sizeof(buf), "CHORDS GEN P%d", playing + 1);
		else
			std::snprintf(buf, sizeof(buf), "CHORDS GEN");
		c.setBlock(0, 0, buf);
		if (resting)
			std::snprintf(buf, sizeof(buf), "rest");
		else if (perf.litDegree >= 0)
			std::snprintf(buf, sizeof(buf), "%s %s", DegreeName(s, perf.litDegree).text, theory::flavorName(static_cast<ChordFlavor>(perf.litFlavor)));
		else
			std::snprintf(buf, sizeof(buf), "play a pad");
		c.setBlock(0, 1, buf);
		// What it is clipped to ("> JUNO-106 chords"); alone, the latch and the
		// arpeggio as before (the scene buttons show them too).
		char clip[24];
		chordscore::clipText(side_[0].name, side_[0].tag, sideDoes(0), side_[1].name, side_[1].tag, sideDoes(1), clip, sizeof(clip));
		if (clip[0])
			std::snprintf(buf, sizeof(buf), "%s", clip);
		else
			std::snprintf(buf, sizeof(buf), "%s %s", latch ? "latch" : "hold",
			              arp.mode == Arp::Off ? "" : arp.mode == Arp::Up ? "arp up" : arp.mode == Arp::Down ? "arp dn" : arp.mode == Arp::UpDown ? "arp updn" : "arp rnd");
		c.setBlock(0, 2, buf);
		if (bank.recording >= 0)
			std::snprintf(buf, sizeof(buf), "REC prog %d: %d ch", bank.recording + 1, bank.recorded);
		else if (player.genOn && player.active()) {
			// The chord the generative player will play next, as the controls stand.
			core_.player.params = w.gen;
			chordsgen::Event next = player.peek(ctx);
			if (next.index < 0)
				std::snprintf(buf, sizeof(buf), "next -");
			else if (next.step.rest())
				std::snprintf(buf, sizeof(buf), "next rest");
			else
				std::snprintf(buf, sizeof(buf), "next %s %s", DegreeName(s, next.step.degree).text, theory::flavorName(static_cast<ChordFlavor>(next.step.flavor)));
		}
		else if (player.genOn)
			std::snprintf(buf, sizeof(buf), "GEN: tap a PROG");
		else if (playing >= 0)
			std::snprintf(buf, sizeof(buf), "prog %d step %d", playing + 1, player.position() + 1);
		else if (clip[0])
			std::snprintf(buf, sizeof(buf), "%s oct %+d", latch ? "latch" : "hold", core_.octaveShift);
		else
			std::snprintf(buf, sizeof(buf), "oct %+d  %s", core_.octaveShift, kArpRateNames[arp.rate]);
		c.setBlock(0, 3, buf);
		bool voice = voiceOn();
		for (int i = 0; i < 8; i++)
			c.setColumn(1, i, i == 7 && !voice ? "" : chordscore::encoderLabel(i, voice));  // (corr3) Space: the voice's
		std::snprintf(buf, sizeof(buf), "%d", static_cast<int>(std::lround(params[TENSION_PARAM].getValue())));
		c.setColumn(2, 0, buf);
		std::snprintf(buf, sizeof(buf), "%d", static_cast<int>(std::lround(params[SPREAD_PARAM].getValue())));
		c.setColumn(2, 1, buf);
		std::snprintf(buf, sizeof(buf), "%+d", static_cast<int>(std::lround(params[OCTAVE_PARAM].getValue())));
		c.setColumn(2, 2, buf);
		std::snprintf(buf, sizeof(buf), "%dms", static_cast<int>(params[STRUM_PARAM].getValue() * 1000.f));
		c.setColumn(2, 3, buf);
		std::snprintf(buf, sizeof(buf), "%dms", static_cast<int>(params[GLIDE_PARAM].getValue() * 1000.f));
		c.setColumn(2, 4, buf);
		if (voice) {
			std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(params[BRIGHT_PARAM].getValue() * 100.f));
			c.setColumn(2, 5, buf);
			std::snprintf(buf, sizeof(buf), "%.2fs", params[LENGTH_PARAM].getValue());
			c.setColumn(2, 6, buf);
		}
		else {
			std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(std::lround(params[VEL_PARAM].getValue() * 200.f)));
			c.setColumn(2, 5, buf);
			chordscore::gateText(params[GATE_PARAM].getValue(), buf, sizeof(buf));
			c.setColumn(2, 6, buf);
		}
		std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(params[SPACE_PARAM].getValue() * 100.f));
		c.setColumn(2, 7, voice ? buf : "");
		// The panel: what it plays next door, then the chord.
		char chord[20];
		if (resting)
			std::snprintf(chord, sizeof(chord), "rest");
		else if (perf.litDegree >= 0)
			std::snprintf(chord, sizeof(chord), "%s%s %s", player.genOn ? "GEN " : "", DegreeName(s, perf.litDegree).text, theory::flavorName(static_cast<ChordFlavor>(perf.litFlavor)));
		else
			std::snprintf(chord, sizeof(chord), "-");
		if (clip[0])
			setStatus("%s  %s", clip, chord);
		else
			setStatus("%s", chord);
	}

	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		const chordsbank::Bank& bank = core_.player.bank;
		json_object_set_new(rootJ, "energy", json_real(core_.energy));
		if (core_.colours)
			json_object_set_new(rootJ, "jazzRows", json_true());  // (corr melodie, M3) absent: the rows of before
		if (core_.jazzVoicing)
			json_object_set_new(rootJ, "jazzVoicing", json_integer(core_.jazzVoicing));  // (lot1512 son, 6) absent: as before
		if (core_.tensionFill)
			json_object_set_new(rootJ, "tensionFill", json_true());  // (corr2 melodie, M17) absent: the steps of before
		json_object_set_new(rootJ, "voice", voiceToJson());
		json_object_set_new(rootJ, "voiceChosen", json_true());
		json_object_set_new(rootJ, "sampled", sampled_.toJson());
		// "progressions": degree and flavour of each step, as always (a rest is
		// degree -1). "progSteps": what a captured step has more, six numbers a
		// step (ticks, gate, octave, inversion, spread, velocity).
		json_t* progs = json_array();
		json_t* more = json_array();
		for (int p = 0; p < kProgressions; p++) {
			json_t* steps = json_array();
			json_t* extra = json_array();
			for (int i = 0; i < bank.prog[p].len; i++) {
				const Step& st = bank.prog[p].step[i];
				json_array_append_new(steps, json_integer(st.degree));
				json_array_append_new(steps, json_integer(st.flavor));
				json_array_append_new(extra, json_integer(st.ticks));
				json_array_append_new(extra, json_integer(st.gate));
				json_array_append_new(extra, json_integer(st.oct));
				json_array_append_new(extra, json_integer(st.inv));
				json_array_append_new(extra, json_integer(st.wide));
				json_array_append_new(extra, json_integer(st.vel));
			}
			json_array_append_new(progs, steps);
			json_array_append_new(more, extra);
		}
		json_object_set_new(rootJ, "progressions", progs);
		json_object_set_new(rootJ, "progSteps", more);
		json_object_set_new(rootJ, "latch", json_boolean(core_.latch));
		json_object_set_new(rootJ, "arpMode", json_integer(core_.perf.arp.mode));
		json_object_set_new(rootJ, "arpRate", json_integer(core_.perf.arp.rate));
		json_object_set_new(rootJ, "octaveShift", json_integer(core_.octaveShift));
		// The generative player: on or off, its dice, and its material (so that
		// a patch saved while it played plays again on Play).
		json_object_set_new(rootJ, "genOn", json_boolean(core_.player.genOn));
		json_object_set_new(rootJ, "genSeed", json_integer(core_.player.seed));
		json_object_set_new(rootJ, "genProg", json_integer(core_.player.genOn ? core_.player.playing : -1));
		json_object_set_new(rootJ, "playingProg", json_integer(core_.player.playing));  // GEN off too
		// What a captured or played step has more since the progressions keep
		// what was played: the tension pressure added.
		json_t* tens = json_array();
		for (int p = 0; p < kProgressions; p++) {
			json_t* row = json_array();
			for (int i = 0; i < bank.prog[p].len; i++)
				json_array_append_new(row, json_integer(bank.prog[p].step[i].tens));
			json_array_append_new(tens, row);
		}
		json_object_set_new(rootJ, "progTension", tens);
		// The voicing each progression and each loop was led from (the octave it
		// was in, then its notes): a pass is voiced like the passage played.
		json_object_set_new(rootJ, "progAnchors", anchorsToJson(core_.progAnchor, kProgressions));
		json_object_set_new(rootJ, "loopAnchors", anchorsToJson(core_.loopAnchor, core::PlayWrite::kLoops));
		// The synths next door: left, right.
		json_t* sides = json_array();
		for (int s = 0; s < 2; s++)
			json_array_append_new(sides, json_integer(!core_.sideOn[s] ? 2 : core_.sideMono[s] == core::NoteLink::Lead ? 1 : 0));
		json_object_set_new(rootJ, "clip", sides);
#ifdef PUSHRACK_APP
		if (!seqOn)
			json_object_set_new(rootJ, "seqOff", json_true());
#endif
		return rootJ;
	}

	static json_t* anchorsToJson(const chordscore::Anchor* a, int n) {
		json_t* all = json_array();
		for (int i = 0; i < n; i++) {
			json_t* row = json_array();
			if (a[i].set) {
				json_array_append_new(row, json_integer(a[i].octave));
				for (int k = 0; k < a[i].chain.size; k++)
					json_array_append_new(row, json_integer(a[i].chain.pitches[k]));
			}
			json_array_append_new(all, row);
		}
		return all;
	}
	static void anchorsFromJson(json_t* all, chordscore::Anchor* a, int n) {
		for (int i = 0; i < n; i++) {
			a[i] = chordscore::Anchor();
			json_t* row = all ? json_array_get(all, i) : nullptr;
			int count = row ? static_cast<int>(json_array_size(row)) - 1 : -1;
			if (count < 0 || count > theory::kMaxChordSize)
				continue;
			a[i].set = true;
			a[i].octave = math::clamp(static_cast<int>(json_integer_value(json_array_get(row, 0))), -8, 8);
			for (int k = 0; k < count; k++)
				a[i].chain.pitches[k] = math::clamp(static_cast<int>(json_integer_value(json_array_get(row, k + 1))), -96, 96);
			a[i].chain.size = count;
		}
	}

	void dataFromJson(json_t* rootJ) override {
#ifdef PUSHRACK_APP
		seqOn = !json_is_true(json_object_get(rootJ, "seqOff"));
#endif
		chordsbank::Bank& bank = core_.player.bank;
		core_.colours = json_is_true(json_object_get(rootJ, "jazzRows")) ? 1 : 0;  // (corr melodie, M3)
		{  // (lot1512 son, 6) absent: as before
			json_t* jv = json_object_get(rootJ, "jazzVoicing");
			const int v = jv ? static_cast<int>(json_integer_value(jv)) : 0;
			core_.jazzVoicing = v < 0 || v > 2 ? 0 : v;
		}
		core_.tensionFill = json_is_true(json_object_get(rootJ, "tensionFill")) ? 1 : 0;  // (corr2 melodie, M17)
		if (json_t* v = json_object_get(rootJ, "energy"))
			core_.energy = math::clamp(static_cast<float>(json_real_value(v)), 0.f, 1.f);
		// Patches saved before the voice was off by default stored "voice": true
		// without anyone choosing it: only a value saved since then counts.
		if (json_object_get(rootJ, "voiceChosen"))
			voiceFromJson(rootJ);
		sampled_.fromJson(json_object_get(rootJ, "sampled"));
		json_t* progs = json_object_get(rootJ, "progressions");
		json_t* more = json_object_get(rootJ, "progSteps");
		if (progs)
			for (int p = 0; p < kProgressions && p < static_cast<int>(json_array_size(progs)); p++) {
				json_t* steps = json_array_get(progs, p);
				json_t* extra = more ? json_array_get(more, p) : nullptr;
				int n = static_cast<int>(json_array_size(steps)) / 2;
				bank.prog[p] = chordsbank::Progression();
				bank.prog[p].len = std::min(n, kProgressionMax);
				for (int i = 0; i < bank.prog[p].len; i++) {
					Step& st = bank.prog[p].step[i];
					st.degree = static_cast<int8_t>(math::clamp(static_cast<int>(json_integer_value(json_array_get(steps, 2 * i))), -1, 7));
					st.flavor = static_cast<int8_t>(math::clamp(static_cast<int>(json_integer_value(json_array_get(steps, 2 * i + 1))), 0, 7));
					if (!extra || static_cast<int>(json_array_size(extra)) < 6 * (i + 1))
						continue;
					auto num = [&](int k) { return static_cast<int>(json_integer_value(json_array_get(extra, 6 * i + k))); };
					st.ticks = static_cast<int16_t>(math::clamp(num(0), 1, chordsgen::kMaxSlotTicks));
					st.gate = static_cast<int16_t>(math::clamp(num(1), -chordsgen::kMaxSlotTicks, chordsgen::kMaxSlotTicks));
					st.oct = static_cast<int8_t>(math::clamp(num(2), -2, 2));
					st.inv = static_cast<int8_t>(math::clamp(num(3), -chordsgen::kMaxInversion, chordsgen::kMaxInversion));
					st.wide = static_cast<int8_t>(math::clamp(num(4), 0, 2));
					st.vel = static_cast<uint8_t>(math::clamp(num(5), 0, 127));
				}
			}
		if (json_t* v = json_object_get(rootJ, "latch"))
			core_.latch = json_boolean_value(v);
		if (json_t* v = json_object_get(rootJ, "arpMode"))
			core_.perf.arp.mode = math::clamp(static_cast<int>(json_integer_value(v)), 0, 4);
		if (json_t* v = json_object_get(rootJ, "arpRate"))
			core_.perf.arp.rate = math::clamp(static_cast<int>(json_integer_value(v)), 0, 2);
		if (json_t* v = json_object_get(rootJ, "octaveShift"))
			core_.octaveShift = math::clamp(static_cast<int>(json_integer_value(v)), -3, 3);
		if (json_t* v = json_object_get(rootJ, "genOn"))
			core_.player.genOn = json_boolean_value(v);
		if (json_t* v = json_object_get(rootJ, "genSeed"))
			core_.player.seed = static_cast<uint32_t>(json_integer_value(v));
		core_.player.playing = -1;
		if (json_t* v = json_object_get(rootJ, "genProg")) {
			int p = static_cast<int>(json_integer_value(v));
			if (core_.player.genOn && p >= 0 && p < kProgressions && bank.prog[p].len > 0)
				core_.player.playing = core_.player.lastPlayed = p;
		}
		if (json_t* v = json_object_get(rootJ, "playingProg")) {
			int p = static_cast<int>(json_integer_value(v));
			if (p >= 0 && p < kProgressions && bank.prog[p].len > 0)
				core_.player.playing = core_.player.lastPlayed = p;
		}
		core_.player.resync = true;
		if (json_t* tens = json_object_get(rootJ, "progTension"))
			for (int p = 0; p < kProgressions; p++) {
				json_t* row = json_array_get(tens, p);
				for (int i = 0; row && i < bank.prog[p].len && i < static_cast<int>(json_array_size(row)); i++)
					bank.prog[p].step[i].tens = static_cast<int8_t>(math::clamp(static_cast<int>(json_integer_value(json_array_get(row, i))), 0, 2));
			}
		anchorsFromJson(json_object_get(rootJ, "progAnchors"), core_.progAnchor, kProgressions);
		anchorsFromJson(json_object_get(rootJ, "loopAnchors"), core_.loopAnchor, core::PlayWrite::kLoops);
		if (json_t* sides = json_object_get(rootJ, "clip"))
			for (int s = 0; s < 2; s++) {
				int mode = static_cast<int>(json_integer_value(json_array_get(sides, s)));
				core_.sideOn[s] = mode != 2;
				core_.sideMono[s] = mode == 1 ? core::NoteLink::Lead : core::NoteLink::Bass;
			}
	}
};

// The ids the Device page of the generative player is written with (ChordsGen.hpp).
static_assert(Chords::DRIFT_PARAM == chordsgen::device::kDrift && Chords::DENSITY_PARAM == chordsgen::device::kDensity
              && Chords::RANGE_PARAM == chordsgen::device::kRange && Chords::NUM_PARAMS == chordsgen::device::kRackParams,
              "the Device page of Chords counts the params of the module");
static_assert(Chords::GATE_PARAM == chordsgen::device::kGate && Chords::VEL_PARAM == chordsgen::device::kVelocity
              && Chords::QMODE_PARAM == chordsgen::device::kQuantMode && Chords::GATE_PARAM == chordscore::kGateParam
              && Chords::VEL_PARAM == chordscore::kVelocityParam && Chords::BRIGHT_PARAM == chordscore::kBrightParam
              && Chords::LENGTH_PARAM == chordscore::kLengthParam,
              "the encoders of Chords are written with the ids of its params");

struct ChordsWidget : SmallPanel {
	ChordsWidget(Chords* module)
		: SmallPanel(module, cernes::guestGeom::kHpChords, PanelSpec{
			"CHORDS", 0x3A7CFF,
			"Chords for the synths · clip-on · quantizer",
			true,
			"Next to a PushRack synth: no cable · else V/OCT + GATE ×6",
			{
				"Every pad is a chord that fits the mood. Columns = degree I…VII (+ I an octave up); "
				"rows = flavour: plain, wide, low, high, 7th, 9th, sus, sparse.",
				"Voices move as little as possible, so any pad after any pad sounds smooth. "
				"Press harder for more tension. Octave ± moves the whole grid.",
				"Scene 1 = latch (the chord keeps ringing). Scenes 2–5 = arpeggio up, down, up-down, random; "
				"scenes 6–8 = its speed.",
				"Progressions: hold a lower-row button, tap chords, release. Tap that button later to play "
				"them on the clock, one chord per bar. Delete + button clears one, Undo brings it back.",
				"Generative player: Shift + lower button 1 = GEN on / off: the progression (or the recorded loop) "
				"is played with variations. Device = its page: Drift (0 = as recorded, up = it wanders), Density, "
				"Range. Shift + button 2 = other dice, Shift + button 3 = capture the path into a free progression.",
				"Clip-on: put Chords directly next to a PushRack synth and it plays it with no cable. A poly synth "
				"(Juno-106, Polysix, Solina, Keybed, DX7, Virus B, Nord Lead 2, PPG Wave 2.2, Mono/Poly, CZ-101, Prophet-5, Jupiter-8, PS-3100, JP-8000) gets the chord; a mono synth (Minimoog, MS-20, SEM, SH-101, Pro-One, Easel, Taurus, ARP 2600, Odyssey, Wasp, Racine) "
				"gets the bass, or the lead: Shift + lower button 7 (left synth) or 8 (right synth), or this menu. "
				"A cable in the synth's GATE jack takes over; the synth's own pads still play.",
				"Quantizer: QNT IN takes any melody (V/oct), QNT OUT gives it back on the notes of the chord that "
				"sounds. TRIG samples it (else it follows).",
				"Encoders: Tension, Spread, Octave, Strum, Glide, Velocity, Gate, Space (reverb send in Core). Gate: "
				"legato (voices held over are not struck again), full, or a time. With the built-in voice on, "
				"encoders 6 and 7 are its Bright and Length.",
			},
			{
				// (CERNES) the voice and the six voices on the first line, the lines and the quantizer under them
				{"AUDIO", {
					{Chords::LEFT_OUTPUT, "L", JackKind::Audio}, {Chords::RIGHT_OUTPUT, "R", JackKind::Audio},
				}},
				{"POLY ×6", {
					{Chords::POLY_VOCT_OUTPUT, "V/OCT", JackKind::Poly}, {Chords::POLY_GATE_OUTPUT, "GATE", JackKind::Poly},
					{Chords::POLY_VEL_OUTPUT, "VEL", JackKind::Poly},
				}},
				{"LINES", {
					{Chords::BASS_VOCT_OUTPUT, "BASS"}, {Chords::BASS_GATE_OUTPUT, "B GATE"}, {Chords::LEAD_VOCT_OUTPUT, "LEAD"},
				}},
				{"QUANTIZER", {
					{Chords::QNT_VOCT_INPUT, "IN", JackKind::Cv, true}, {Chords::QNT_TRIG_INPUT, "TRIG", JackKind::Cv, true},
					{Chords::QNT_OUTPUT, "OUT"},
				}},
			}, cernes::kIdChords, "PROG 2  vi min9"}) {}

	/// (CERNES) The chord in big, what it plays next door under it.
	void screenLines(const std::string& status, std::string& big, std::string& small) const override {
		size_t cut = status.rfind("  ");
		if (cut == std::string::npos) {
			big = status;
			small.clear();
			return;
		}
		big = status.substr(cut + 2);
		small = status.substr(0, cut);
	}

	void step() override {
		InstrumentPanel::step();
		if (auto* m = dynamic_cast<Chords*>(module))
			m->sampled_.collectTrash();
	}

	void appendContextMenu(Menu* menu) override {
		InstrumentPanel::appendContextMenu(menu);
		auto* m = dynamic_cast<Chords*>(module);
		if (!m)
			return;
		// What the synth on each side gets (a poly synth takes the chord).
		for (int s = 0; s < 2; s++) {
			int voices = m->sideVoices_[s].load(std::memory_order_relaxed);
			const char* title = s == 0 ? "Synth on the left" : "Synth on the right";
			if (voices <= 0) {
				menu->addChild(createMenuLabel(std::string(title) + ": none (a PushRack synth right next to Chords)"));
				continue;
			}
			menu->addChild(createSubmenuItem(title, "", [m, s, voices](Menu* sub) {
				auto item = [m, s, sub](const char* name, int mode, bool shownFor) {
					if (!shownFor)
						return;
					sub->addChild(createCheckMenuItem(name, "",
						[m, s, mode]() {
							int now = m->sideMode_[s].load(std::memory_order_relaxed);
							return mode == 2 ? now == 2 : (now != 2 && (mode < 0 || now == mode));
						},
						[m, s, mode]() { m->sideAsk_[s].store(mode < 0 ? 0 : mode, std::memory_order_relaxed); }));
				};
				item("Chords (all the voices)", -1, voices > 1);
				item("Bass (the lowest note, an octave down)", 0, voices == 1);
				item("Lead (the highest note)", 1, voices == 1);
				item("Off", 2, true);
			}));
		}
		menu->addChild(createCheckMenuItem("Quantizer always follows the mood (not the chord)", "",
			[m]() { return m->params[Chords::QMODE_PARAM].getValue() > 0.5f; },
			[m]() { m->paramQuantities[Chords::QMODE_PARAM]->setValue(m->params[Chords::QMODE_PARAM].getValue() > 0.5f ? 0.f : 1.f); }));
		m->sampled_.appendMenu(menu);
	}
#ifdef PUSHRACK_APP
	bool appDo(const char* verb, const char* word, int n, std::string& said) override {
		(void) word;
		auto* m = dynamic_cast<Chords*>(module);
		if (!m || n < 0)
			return false;
		const auto is = [verb](const char* w) { return !std::strcmp(verb, w); };
		if (is("rows")) {  // {"play":row,"pos":its chord,"rec":row,"d":degree lit,"f":its pad row,"notes":[over the root],"rows":[[[degree,flavour,bars]...]x8]}
			const uint32_t s = m->nowSaid.load(std::memory_order_relaxed);
			said = string::f("{\"play\":%d,\"pos\":%d,\"rec\":%d,\"d\":%d,\"f\":%d,\"on\":%d,\"notes\":[", static_cast<int>(s & 15) - 1, static_cast<int>((s >> 4) & 31) - 1,
			                 static_cast<int>((s >> 9) & 15) - 1, static_cast<int>((s >> 13) & 15) - 1, static_cast<int>((s >> 17) & 15) - 1, static_cast<int>((s >> 21) & 1));
			const uint64_t notes = m->notesSaid.load(std::memory_order_relaxed);
			for (int i = 0; i < 8 && ((notes >> (8 * i)) & 255); i++)
				said += string::f(i ? ",%d" : "%d", static_cast<int>((notes >> (8 * i)) & 255) - 64);
			said += "],\"rows\":[";
			const float bar = static_cast<float>(core::meter::ticksPerBar());
			for (int r = 0; r < kProgressions; r++) {
				said += r ? ",[" : "[";
				const int len = std::min(m->rowLen[r].load(std::memory_order_relaxed), kProgressionMax);
				for (int i = 0; i < len; i++) {
					const uint32_t c = m->rowSaid[r][i].load(std::memory_order_relaxed);
					said += string::f("%s[%d,%d,%g]", i ? "," : "", static_cast<int>(c & 15) - 1, static_cast<int>((c >> 4) & 15), std::round(static_cast<float>(c >> 8) / bar * 100.f) / 100.f);
				}
				said += "]";
			}
			said += "]}";
			return true;
		}
		if (is("paste") && !m->clipOn_.load(std::memory_order_relaxed))
			return said = "Nothing copied", false;
		if (is("keep") && m->usedPatterns() == 0xFFu)
			return said = "The eight rows are full", false;
		const int ask = is("pad") ? Chords::PG_PAD : is("play") ? Chords::PG_PLAY : is("record") ? Chords::PG_RECORD : is("put") ? Chords::PG_PUT : is("cut") ? Chords::PG_CUT
		              : is("copy") ? Chords::PG_COPY : is("paste") ? Chords::PG_PASTE : is("clear") ? Chords::PG_CLEAR : is("clearall") ? Chords::PG_CLEAR_ALL
		              : is("gen") ? Chords::PG_GEN : is("mutate") ? Chords::PG_MUTATE : is("dice") ? Chords::PG_DICE : is("keep") ? Chords::PG_KEEP : -1;
		return ask >= 0 && smallDo(ask, n);
	}
#endif
};

Model* modelChords = createModel<Chords, ChordsWidget>("Chords");
