#pragma once
// Push Mono/Poly — the Korg Mono/Poly played from the Push: four oscillators
// through one filter, stacked on one key or handed out to four, and its
// arpeggiator. Pure C++17, no Rack dependency: tests/test_monopoly.cpp drives
// it with the host compiler.
//
// The sound is the engine of the Mono/Poly replica ("Mono Poly"). Voice.hpp,
// Assigner.hpp, Synth.hpp and Panel.hpp in this folder are copies of
// "Desktop\machines vcv\MONOPOLY\src\dsp\", unchanged, and must be kept in sync
// with it (see ../README.txt, `make machines-check`). monopoly::Engine runs
// whole: the four VCOs, the EFFECTS section, the filter, the two envelopes,
// the two modulation generators and the key assigner (monopoly::Assigner),
// which decides what each VCO plays in the four KEY ASSIGN modes, keeps the
// keys of HOLD, memorises the chord of CHORD MEMORY and runs the arpeggiator.
//
// The replica has no keyboard: its keys are the channels of the polyphonic
// cable in its GATE jack. Here the surface is that cable (`key`, sixteen
// channels): the pads, the cable in the module's own jacks and a Push Chords
// next door all close its contacts, and everything else is the assigner's:
// the last key in UNISON, who gets which VCO in UNISON/SHARE and POLY, the
// chord of CHORD MEMORY (hold a chord in POLY or UNISON/SHARE and press CHORD
// MEMORY: the machine's own gesture), HOLD, AUTO DAMP, the trigger.
//
// The pads follow KEY ASSIGN (row 0 = bottom):
//   UNISON, CHORD MEMORY   one key plays the four VCOs: the 64 pads are one
//                keyboard in the mood, laid out like Keys (pad = degree col +
//                3 * row, roots lit), the bottom left pad being the root in
//                octave 1: a bass.
//   UNISON/SHARE, POLY     the keys share the VCOs: rows 7-4 are chords of the
//                mood, four notes at most, one per VCO (column = degree I..VII
//                then I above; row = plain, wide, seventh, ninth without its
//                fifth, from the bottom), voice led from the previous chord
//                (theory::buildChord / voiceLead, as Chords, Juno and Polysix
//                do), the lowest note on the first key; rows 3-0 a keyboard in
//                the mood, from the root in octave 3.
//   white = a key a VCO plays, grey = a key that counts but is not played now
//   (held under the last one, waiting its turn in the arpeggio, kept by HOLD).
//   lower row    latch | HOLD | CHORD MEMORY | UNISON | UNISON/SHARE | POLY |
//                ARPEGGIO (off, on, latch) | EFFECTS
//     + Shift    PHASE RESET | TRIGGER | AUTO DAMP | arpeggio RANGE | arpeggio
//                MODE | FREQ MOD source | EFFECTS mode | SINGLE / DOUBLE
//     + Delete   3 = the chord of CHORD MEMORY forgotten
//   scene        factory presets 1-8
//     + Shift    1-4 = presets 9-12, 5 = the blank panel, 6-8 = the step of
//                the arpeggiator under Core's clock: 1/8, 1/16, 1/32
//   encoders     Cutoff, Resonance, EG Intensity, VCF Decay, VCA Release,
//                Detune, X-Mod, Freq Mod
//   touch strip  the BEND wheel (springs back); Shift + strip = the MG1 wheel
//                (stays where the finger leaves it)
//   Octave -/+   the pads by octaves
// No velocity, no pressure: the instrument has neither.
//
// The latch is the surface's, as in Juno, Polysix and Virus: what is kept is
// replaced by the next gesture. HOLD is the assigner's and is not that in POLY,
// where it piles keys up and turns them round the four VCOs. What the latch
// kept is let go in the sample the new keys go down (the assigner lets keys go
// before it takes new ones: POLY gives VCO 1 to the first key again, the
// arpeggio starts over on the new keys); in UNISON and CHORD MEMORY with the
// arpeggiator off it is let go one sample later, so that the machine hears a
// legato: TRIGGER on SINGLE then gives no new attack and PORTAMENTO glides.
//
// The clock. While Core's transport runs, the surface feeds the engine's own
// ARPEGGIO TRIG IN path (monopoly::Inputs::arpTrig, arpTrigOn), which takes MG2
// off the arpeggiator exactly as a plug in that jack does: one pulse per step
// of Core's 24 ppqn ticks, high for half a step, the time the assigner holds
// the note. A cable in the module's own ARPEGGIO TRIG IN wins over Core; with
// the transport stopped, or the clock switch on MG2, MG2 runs the pattern, as
// on the replica. Under Core's clock a key pressed between two steps goes down
// with the next one (up to a tick late it is still in time): the assigner
// plays the first note of a pattern the instant its first key arrives, which
// between two pulses would be a note of one sample and a pattern that starts
// on its second note. A key let go before its step is not played, unless the
// arpeggiator is on LATCH: a pad tapped is then struck on the step and kept.
//
// `knob` is the whole panel in the order of the replica's Rack params
// (monopoly::ParamId), plus the clock switch: the module binds one Rack param
// to each entry. The panel draws the BEND wheel from what process() publishes
// (`shownBend`): an atomic, the panel is drawn from the UI thread.
#include "../Machine.hpp"
#include "../../core/Device.hpp"
#include "../../core/Guide.hpp"
#include "../../core/Analog.hpp"
#include "../../core/NoteLink.hpp"
#include "Panel.hpp"
#include "Presets.hpp"

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace pushmonopoly {

using machine::Context;

// Every control of the panel as one list: the replica's params under their own
// ids (monopoly::ParamId, Panel.hpp), then what the Push adds. One Rack param
// per entry. New entries go at the end.
constexpr int P_CLOCK = monopoly::PARAMS_LEN;  // added: what steps the arpeggiator while Core runs
constexpr int P_COUNT = P_CLOCK + 1;

enum Clock { CLK_MG2, CLK_8, CLK_16, CLK_32 };
constexpr const char* kClockNames[4] = {"MG2", "1/8", "1/16", "1/32"};
constexpr float kClockDefault = static_cast<float>(CLK_16);

inline int position(const float* v, int i) {
	return static_cast<int>(std::lround(v[i]));
}

/// True on the tick where a step of the arpeggiator starts (the law of the
/// Polysix's and of the Pro-One's). The grid is the sixteenths of every
/// instrument (machine::stepStarts: the off-beat ones delayed by the global
/// swing, up to half a step). An eighth is every other sixteenth, the ones that
/// never move; a thirty-second is each sixteenth and the middle of the way to
/// the next one.
inline bool stepDue(int64_t tick, float swing, int clock) {
	int64_t sixteenth = tick / machine::kTicksPerStep;
	int phase = static_cast<int>(tick % machine::kTicksPerStep);
	bool off = sixteenth % 2 == 1;
	int late = static_cast<int>(swing * machine::kHalfStep);
	if (clock == CLK_8)
		return !off && phase == 0;
	int start = off ? late : 0;
	if (phase == start)
		return true;
	if (clock != CLK_32)
		return false;
	int next = machine::kTicksPerStep + (off ? 0 : late);
	return phase == (start + next) / 2;
}
/// Ticks the clock line stays high: half a step, the time a note lasts.
constexpr int highTicks(int clock) {
	return clock == CLK_8 ? machine::kTicksPerStep : clock == CLK_16 ? machine::kHalfStep : 1;
}

// The eight encoders. A rolling bass is the filter and its pluck (Cutoff,
// Resonance, EG Intensity, the Decay of the filter envelope) and the tail of
// the note (the Release of the amplifier); then what this machine has that the
// others have not: DETUNE, which pulls VCO 2 and VCO 4 apart under a unison,
// and the two knobs of the EFFECTS section, alive once EFFECTS is on (the
// button under them).
constexpr int kEncoderParam[push::kEncoders] = {
	monopoly::CUTOFF_PARAM, monopoly::RESONANCE_PARAM, monopoly::EG_INT_PARAM, monopoly::FILTER_D_PARAM,
	monopoly::AMP_R_PARAM, monopoly::DETUNE_PARAM, monopoly::XMOD_PARAM, monopoly::FREQ_MOD_PARAM};
constexpr const char* kEncoderLabels[push::kEncoders] = {"Cutoff", "Reso", "EG Int", "VCF Dec", "VCA Rel", "Detune", "X-Mod", "Freq Mod"};

// The lower row: the latch, then the row of buttons of the machine in its
// order (HOLD and the four KEY ASSIGN modes), the ARPEGGIATOR switch and
// EFFECTS, which stands first on the machine and here under its two encoders.
enum Lower { L_LATCH, L_HOLD, L_CHORD, L_UNISON, L_SHARE, L_POLY, L_ARP, L_EFFECTS };
// With Shift: the other switches one flips while playing, one position per
// press. PHASE RESET first (what Rack added, for the rolling basses), then
// the two of the keys, the two of the arpeggiator, the three of EFFECTS.
constexpr int kShiftParam[push::kRowButtons] = {
	monopoly::PHASE_RESET_PARAM, monopoly::TRIGGER_PARAM, monopoly::AUTO_DAMP_PARAM, monopoly::ARP_RANGE_PARAM,
	monopoly::ARP_MODE_PARAM, monopoly::FREQ_MOD_SOURCE_PARAM, monopoly::EFFECT_MODE_PARAM, monopoly::SINGLE_PARAM};
// Shift + scene.
constexpr int kSceneBlank = 4;  // 5: the blank panel
constexpr int kSceneClock = 5;  // 6-8: 1/8, 1/16, 1/32

constexpr int kKeyRows = 4;         // UNISON/SHARE and POLY: rows 0-3 are the keyboard
constexpr int kRowDegrees = 3;      // degrees between two keyboard rows, as in Keys
constexpr int kChordNotes = monopoly::kVcos;  // a note per VCO
constexpr int kMaxOctave = 2;
// The octave of the bottom left pad, from C4: a bass where one key plays the
// four VCOs (the root in octave 1), the middle of the keyboard where the keys
// share them (octave 3, as on the Juno and the Polysix).
constexpr int kMonoOctave = -3, kPolyOctave = -1;
constexpr push::PushColor kHue = push::PushColor::Ocean;
// Chord rows, from row 4 up. The ninth is played without its fifth: four VCOs.
constexpr theory::ChordFlavor kFlavors[4] = {
	theory::ChordFlavor::Basic, theory::ChordFlavor::Wide, theory::ChordFlavor::Seventh, theory::ChordFlavor::Ninth,
};
constexpr const char* kModeNames[4] = {"CHORD", "UNISON", "SHARE", "POLY"};

/// The chord of CHORD MEMORY in semitones above the key, VCO 1 to 4, "-" for
/// a VCO that is silent ("0 4 7 -").
inline void chordText(const bool* on, const float* offset, char* out, size_t size) {
	int n = 0;
	if (size)
		out[0] = 0;
	for (int i = 0; i < monopoly::kVcos && n >= 0 && n < static_cast<int>(size); i++) {
		if (on[i])
			n += std::snprintf(out + n, size - static_cast<size_t>(n), "%s%d", i ? " " : "", static_cast<int>(std::lround(12.f * offset[i])));
		else
			n += std::snprintf(out + n, size - static_cast<size_t>(n), "%s-", i ? " " : "");
	}
}

struct In {
	// The rear panel as the replica's module reads it: V/OCT and GATE (a key per
	// channel), ARPEGGIO TRIG IN, PORTAMENTO, VCF fcM IN, VCO FM IN, TRIG IN, CV IN.
	monopoly::Inputs jacks;
	// A Push Chords next door (core/NoteLink.hpp), while it plays this synth.
	bool linked = false;
	core::NoteFrame link;
};

struct Surface {
	monopoly::Engine engine;
	float sampleRate = 48000.f;  // the engine's, as it is built
	float knob[P_COUNT];
	// (2026-11-05, son) Core's "Analog character": the four VCOs wander,
	// each its own way (engine.drift).
	core::DriftBank<monopoly::kVcos> drift{0x4D4F4E4Fu};

	// The cable the engine reads: who holds each of its sixteen channels.
	enum Source : uint8_t { K_FREE, K_PAD, K_CABLE, K_LINK };
	struct Key {
		uint8_t source = K_FREE;
		bool down = false;  // held
		bool wait = false;  // it goes down with the next step of Core's clock
		bool tap = false;   // let go while it waited, under the latch of the arpeggiator: struck on the step all the same
		int id = 0;         // a pad key: its MIDI note; else the channel of the cable or of the link
		float volts = 0.f;  // 1 V/oct, 0 V = C4 on 8'
	};
	Key key[monopoly::kMaxKeys];
	bool cableDown[monopoly::kMaxKeys] = {};
	bool linkDown[core::kLinkVoices] = {};

	// What each pad plays while it is down (MIDI notes, -1 = nothing).
	int8_t padNotes[push::kPadCount][kChordNotes];
	bool padDown[push::kPadCount] = {};
	uint8_t refs[128] = {};       // pads (or the latch) holding each note
	bool latchedNote[128] = {};   // kept by the latch
	bool leaving[128] = {};       // kept until now: let go when the new keys are down
	bool anyLeaving = false;
	bool latch = false;
	theory::Chord lastChord;      // for the voice leading
	int litRow = -1, litCol = -1; // the chord pad played last
	int octave = 0;
	bool deleteHeld = false;

	// The BEND wheel under the strip.
	float bend = 0.f;
	bool stripTouched = false, stripWheel = false;
	float stripRest;

	// Core's clock on the arpeggiator.
	bool clockHigh = false;       // the level of the clock line
	bool clockRise = false;       // a new pulse starts at the next sample
	int highLeft = 0;             // ticks until the line falls
	int sinceStep = 0;            // ticks since the last step started
	bool coreClock = false;       // Core stepped the arpeggiator at the last sample
	bool extClock = false;        // a cable in ARPEGGIO TRIG IN did

	// The front panel (UI thread on the other side).
	std::atomic<float> shownBend{0.f};  // -1..1, the BEND wheel and the touch strip

	// What Select and Shift show, and the two-second messages (core/Guide.hpp).
	core::Guide guide;

	// The factory preset loaded last (Presets.hpp), -1 = none: the machine has
	// no memory, this is only what the Browse list marks.
	int loaded = -1;

	// One level of undo: the panel and the chord of CHORD MEMORY as they were
	// before a preset or the blank panel was called over them (the retouches),
	// or before a chord was memorised or forgotten. A second Undo puts the change
	// back.
	struct Undo {
		uint32_t serial = 0;  // one more each time something is kept (Instrument::undoStamp)
		bool armed = false, undone = false;
		float knob[P_COUNT] = {};
		int loaded = -1;
		bool chordOn[monopoly::kVcos] = {};
		float chordOffset[monopoly::kVcos] = {};
		char what[40] = {};
	} undo;
	void keepPanel(const char* fmt, const char* name = "") {
		for (int i = 0; i < P_COUNT; i++)
			undo.knob[i] = knob[i];
		undo.loaded = loaded;
		for (int i = 0; i < monopoly::kVcos; i++) {
			undo.chordOn[i] = engine.assigner.chordOn[i];
			undo.chordOffset[i] = engine.assigner.chordOffset[i];
		}
		undo.armed = true;
		undo.serial++;
		undo.undone = false;
		std::snprintf(undo.what, sizeof(undo.what), fmt, name);
	}
	void undoPress() {
		if (!undo.armed) {
			guide.say("UNDO: nothing to undo");
			return;
		}
		for (int i = 0; i < P_COUNT; i++) {
			float now = knob[i];
			knob[i] = undo.knob[i];
			undo.knob[i] = now;
		}
		int now = loaded;
		loaded = undo.loaded;
		undo.loaded = now;
		for (int i = 0; i < monopoly::kVcos; i++) {
			bool on = engine.assigner.chordOn[i];
			float offset = engine.assigner.chordOffset[i];
			engine.assigner.chordOn[i] = undo.chordOn[i];
			engine.assigner.chordOffset[i] = undo.chordOffset[i];
			undo.chordOn[i] = on;
			undo.chordOffset[i] = offset;
		}
		undo.undone = !undo.undone;
		guide.say("%s: %s", undo.undone ? "UNDO" : "REDO", undo.what);
	}

	Surface() {
		// The module opens blank, as the replica does: the four sawtooths in
		// unison, the filter open.
		monopoly::panelInit(knob);
		knob[P_CLOCK] = kClockDefault;
		for (auto& pad : padNotes)
			for (int8_t& n : pad)
				n = -1;
		stripRest = push::stripValue(8192);
	}

	void setSampleRate(float sr) {
		if (sr == sampleRate)
			return;
		sampleRate = sr;
		engine.setSampleRate(sr);
		drift.setSampleRate(sr);
	}

	// --- the switches -----------------------------------------------------------------
	static int clampInt(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
	/// The position of a switch of the panel, inside its travel.
	int at(int id) const {
		return clampInt(position(knob, id), static_cast<int>(monopoly::kPanel[id].min), static_cast<int>(monopoly::kPanel[id].max));
	}
	bool isOn(int id) const { return knob[id] > 0.5f; }
	/// The place of a switch in the order of its presses: 0 is where the machine
	/// has it when switched on (UP, 1 OCT, SYNC, MULTIPLE...), and a press goes
	/// one position away from there, then round.
	int stepOf(int id) const {
		int top = static_cast<int>(monopoly::kPanel[id].max);
		return monopoly::kPanel[id].init >= monopoly::kPanel[id].max ? top - at(id) : at(id);
	}
	void press(int id) {
		int top = static_cast<int>(monopoly::kPanel[id].max);
		int next = (stepOf(id) + 1) % (top + 1);
		knob[id] = static_cast<float>(monopoly::kPanel[id].init >= monopoly::kPanel[id].max ? top - next : next);
	}
	int keyMode() const { return at(monopoly::KEY_ASSIGN_PARAM); }
	/// One key plays the four VCOs: the pads are one keyboard.
	bool mono() const { return keyMode() == monopoly::MODE_UNISON || keyMode() == monopoly::MODE_CHORD; }
	int arpSwitch() const { return at(monopoly::ARP_PARAM); }
	int clock() const { return clampInt(position(knob, P_CLOCK), CLK_MG2, CLK_32); }
	/// Core's clock steps the arpeggiator: a new key goes down with a step.
	bool arpWaits() const { return coreClock && arpSwitch() != monopoly::ARP_OFF; }
	/// The step that started on this very tick has been given to the engine: a
	/// key that comes now is still in time for it.
	bool inTime() const { return clockHigh && !clockRise && sinceStep == 0; }
	/// The latch lets what it kept go one sample after the new keys went down.
	bool legato() const { return mono() && arpSwitch() == monopoly::ARP_OFF; }

	// --- the factory presets --------------------------------------------------------
	/// The arpeggiator runs on: a preset does not switch it off (all the files but
	/// one say OFF: the replica plays them from a sequencer; here the arpeggiator
	/// is what rolls a bass, and it goes on from one sound to the next). A preset
	/// that wants it on switches it on.
	void keepArpeggio(int was) {
		if (was != monopoly::ARP_OFF && arpSwitch() == monopoly::ARP_OFF)
			knob[monopoly::ARP_PARAM] = static_cast<float>(was);
	}
	/// A factory preset onto the panel, as Rack loads the replica's file: the
	/// params it names and its chord of CHORD MEMORY; the others stay (the
	/// wheels, MASTER TUNE, VOLUME, the OUTPUT switch, the clock switch). Undo
	/// brings the panel and the chord back.
	void loadPreset(int n) {
		if (n < 0 || n >= kPresetCount)
			return;
		const Preset& sound = kPresets[n];
		keepPanel("%s loaded", sound.name);
		int arp = arpSwitch();
		for (int i = 0; i < sound.count; i++)
			if (sound.params[i].id >= 0 && sound.params[i].id < monopoly::PARAMS_LEN)
				knob[sound.params[i].id] = sound.params[i].value;
		keepArpeggio(arp);
		if (sound.hasChord) {
			for (int i = 0; i < monopoly::kVcos; i++) {
				engine.assigner.chordOn[i] = sound.chordOn[i];
				engine.assigner.chordOffset[i] = monopoly::clampf(sound.chord[i], -5.f, 5.f);
			}
		}
		loaded = n;
		guide.say("%d %s", n + 1, sound.title);
	}
	/// The blank panel, as the module opens: every control that is part of a
	/// sound where the machine has it when switched on, no chord memorised.
	void blankPanel() {
		keepPanel("blank panel");
		int arp = arpSwitch();
		for (int i = 0; i < monopoly::PARAMS_LEN; i++)
			if (monopoly::kPanel[i].preset)
				knob[i] = monopoly::kPanel[i].init;
		keepArpeggio(arp);
		engine.assigner.clearChord();
		loaded = -1;
		guide.say("BLANK PANEL");
	}
	/// The preset of that file name (the patch keeps the name, not the place).
	static int presetNamed(const char* file) {
		for (int i = 0; file && i < kPresetCount; i++)
			if (!std::strcmp(kPresets[i].file, file))
				return i;
		return -1;
	}

	// --- the keys of the cable -------------------------------------------------------
	int find(uint8_t source, int id) const {
		for (int k = 0; k < monopoly::kMaxKeys; k++)
			if (key[k].down && key[k].source == source && key[k].id == id)
				return k;
		return -1;
	}
	int held() const {
		int n = 0;
		for (const Key& x : key)
			n += x.down;
		return n;
	}
	/// A key goes down, on the lowest channel that is free and that the engine
	/// sees up: the keys of a chord, struck from the lowest, reach the assigner
	/// in that order. With the sixteen channels taken the key is not played.
	void strike(uint8_t source, int id, float volts) {
		int k = find(source, id);
		if (k >= 0) {
			// Struck again while it is held (a pad of what the latch keeps, pressed
			// once more). Under Core's clock the arpeggio just goes on. Otherwise it
			// is a new note: this key is let go and another channel takes the note
			// in the same sample, which the assigner reads as a key let go and
			// pressed again, in its place among the notes of a chord.
			if (arpWaits()) {
				key[k].volts = volts;
				key[k].tap = false;
				return;
			}
			key[k] = Key();
			k = -1;
		}
		for (int i = 0; i < monopoly::kMaxKeys && k < 0; i++)
			if (!key[i].down && !engine.keyGate[i].high)
				k = i;
		if (k < 0)
			return;
		Key& x = key[k];
		x.source = source;
		x.id = id;
		x.down = true;
		x.volts = volts;
		x.wait = source != K_CABLE && arpWaits() && !inTime();
	}
	/// A key comes up. `tapped`: by the hand that pressed it (not by the latch
	/// letting go of what it kept). A key tapped between two steps while the
	/// arpeggiator is on LATCH has not reached the engine yet: it is struck on
	/// the step all the same, for one sample, and the arpeggiator keeps it.
	void lift(uint8_t source, int id, bool tapped = false) {
		int k = find(source, id);
		if (k < 0)
			return;
		if (tapped && key[k].wait && arpWaits() && arpSwitch() == monopoly::ARP_LATCH)
			key[k].tap = true;
		else
			key[k] = Key();
	}

	// --- notes of the pads -------------------------------------------------------------
	static float noteVolts(int note) { return static_cast<float>(note - 60) / 12.f; }
	/// The MIDI note of a pitch of the assigner, -1 when it is between two notes
	/// (a cable) or off the range.
	static int noteOf(float volts) {
		float semis = volts * 12.f + 60.f;
		int note = static_cast<int>(std::lround(semis));
		return std::fabs(semis - static_cast<float>(note)) < 0.01f && note >= 0 && note <= 127 ? note : -1;
	}
	void noteOn(int note) {
		if (note < 0 || note > 127)
			return;
		if (latchedNote[note] || leaving[note]) {  // struck again under the latch: it is the pad's now
			latchedNote[note] = leaving[note] = false;
			refs[note]--;
		}
		if (refs[note]++ == 0)
			strike(K_PAD, note, noteVolts(note));
	}
	void noteOff(int note, bool tapped = false) {
		if (note < 0 || note > 127 || refs[note] == 0)
			return;
		if (--refs[note] == 0)
			lift(K_PAD, note, tapped);
	}
	void releaseLatched() {
		for (int n = 0; n < 128; n++)
			if (latchedNote[n] || leaving[n]) {
				latchedNote[n] = leaving[n] = false;
				noteOff(n);
			}
		anyLeaving = false;
	}
	/// A new gesture under the latch: what was kept goes, once the new keys are
	/// down (process() lets it go).
	void leaveLatched() {
		for (int n = 0; n < 128; n++)
			if (latchedNote[n]) {
				latchedNote[n] = false;
				leaving[n] = true;
				anyLeaving = true;
			}
	}
	void letGo() {
		if (!anyLeaving)
			return;
		anyLeaving = false;
		for (int n = 0; n < 128; n++)
			if (leaving[n]) {
				leaving[n] = false;
				noteOff(n);
			}
	}
	bool anyPadDown() const {
		for (bool d : padDown)
			if (d)
				return true;
		return false;
	}

	/// The note of a keyboard pad, -1 when the pad is a chord or off the range.
	int keyNote(int row, int col, const Context& c) const {
		bool one = mono();
		if (!one && row >= kKeyRows)
			return -1;
		int note = theory::degreePitch(*c.scale, c.root, col + kRowDegrees * row, octave + (one ? kMonoOctave : kPolyOctave)) + 60;
		return note >= 0 && note <= 127 ? note : -1;
	}
	/// The chord of a pad of the upper rows: four notes at most, a VCO each.
	theory::Chord padChord(int row, int col, const Context& c) const {
		theory::ChordFlavor flavor = kFlavors[row - kKeyRows];
		theory::Chord chord = theory::buildChord(*c.scale, c.root, col, flavor, octave);
		if (flavor == theory::ChordFlavor::Ninth && chord.size == 5) {
			// 1 3 5 7 9, ascending: the fifth goes, as a hand of four fingers leaves it out.
			for (int i = 2; i < 4; i++)
				chord.pitches[i] = chord.pitches[i + 1];
			chord.size = 4;
		}
		return chord;
	}

	void padPress(int row, int col, const Context& c) {
		int index = row * push::kPadCols + col;
		if (padDown[index])
			return;
		// Latched: a new gesture replaces what was kept.
		if (latch && !anyPadDown())
			leaveLatched();
		int8_t* notes = padNotes[index];
		for (int i = 0; i < kChordNotes; i++)
			notes[i] = -1;
		if (mono() || row < kKeyRows) {
			notes[0] = static_cast<int8_t>(keyNote(row, col, c));
		}
		else {
			theory::Chord chord = theory::voiceLead(lastChord, padChord(row, col, c));
			lastChord = chord;
			litRow = row;
			litCol = col;
			for (int i = 0; i < chord.size && i < kChordNotes; i++) {
				// A note of a chord that falls off the range comes back by octaves.
				int note = chord.pitches[i] + 60;
				while (note < 0)
					note += 12;
				while (note > 127)
					note -= 12;
				notes[i] = static_cast<int8_t>(note);
			}
		}
		padDown[index] = true;
		for (int i = 0; i < kChordNotes; i++)
			if (notes[i] >= 0)
				noteOn(notes[i]);
	}

	void padRelease(int row, int col) {
		int index = row * push::kPadCols + col;
		if (!padDown[index])
			return;
		padDown[index] = false;
		for (int i = 0; i < kChordNotes; i++) {
			int note = padNotes[index][i];
			if (note < 0)
				continue;
			if (latch && !latchedNote[note] && !leaving[note] && refs[note] == 1)
				latchedNote[note] = true;  // the latch keeps it
			else
				noteOff(note, true);
		}
	}

	// --- events -------------------------------------------------------------------
	void onEvent(const push::PushEvent& e, const Context& c) {
		using T = push::PushEvent::Type;
		guide.onEvent(e, c.shift);
		switch (e.type) {
			case T::PadDown: padPress(e.row, e.col, c); break;
			case T::PadUp: padRelease(e.row, e.col); break;
			case T::StripTouch:
				stripTouched = e.down;
				stripWheel = e.down && c.shift;
				if (!e.down)
					bend = 0.f;  // the BEND wheel springs back, the MG1 wheel stays
				break;
			case T::Strip:
				if (stripWheel)  // Shift + strip: the MG1 wheel, from the bottom up
					knob[monopoly::MG_WHEEL_PARAM] = e.strip < 0.f ? 0.f : (e.strip > 1.f ? 1.f : e.strip);
				else  // the BEND wheel, around the rest position of the strip
					bend = e.strip < stripRest ? (e.strip - stripRest) / stripRest : (e.strip - stripRest) / (1.f - stripRest);
				break;
			case T::LowerButton:
				if (e.down)
					lowerDown(e.index, c.shift);
				break;
			case T::SceneButton:
				if (e.down)
					sceneDown(e.index, c.shift);
				break;
			case T::Encoder: {
				int i = static_cast<int>(e.encoder);
				if (i < push::kEncoders) {
					const monopoly::ParamInfo& info = monopoly::kPanel[kEncoderParam[i]];
					machine::KnobDef k{"", info.min, info.max, info.init, false};
					knob[kEncoderParam[i]] = machine::nudge(k, knob[kEncoderParam[i]], e.delta, c.shift);
				}
				break;
			}
			case T::Button:
				if (e.button == push::Button::Delete)
					deleteHeld = e.down;
				else if (!e.down)
					break;
				else if (e.button == push::Button::OctaveDown)
					octave = octave > -kMaxOctave ? octave - 1 : octave;
				else if (e.button == push::Button::OctaveUp)
					octave = octave < kMaxOctave ? octave + 1 : octave;
				else if (e.button == push::Button::Undo)
					undoPress();
				break;
			default:
				break;
		}
	}

	/// The CHORD MEMORY button. With a chord held in POLY or UNISON/SHARE the
	/// assigner memorises it when it sees the mode change (Assigner::memorise);
	/// with none it keeps the chord it has: here the display says which.
	void chordButton() {
		const monopoly::Assigner& a = engine.assigner;
		char text[24];
		if (deleteHeld) {
			keepPanel("chord forgotten");
			engine.assigner.clearChord();
			guide.say("CHORD MEMORY: forgotten");
			return;
		}
		if (keyMode() != monopoly::MODE_CHORD && a.heldChord) {
			keepPanel("chord memorised");
			chordText(a.heldOn, a.heldOffset, text, sizeof(text));
			guide.say("CHORD MEMORY: %s memorised", text);
		}
		else {
			chordText(a.chordOn, a.chordOffset, text, sizeof(text));
			guide.say("CHORD MEMORY: %s", text);
		}
		knob[monopoly::KEY_ASSIGN_PARAM] = static_cast<float>(monopoly::MODE_CHORD);
	}

	void lowerDown(int index, bool shift) {
		auto flip = [&](int id) { knob[id] = knob[id] > 0.5f ? 0.f : 1.f; };
		if (shift) {
			if (index < push::kRowButtons)
				press(kShiftParam[index]);
			return;
		}
		switch (index) {
			case L_LATCH:
				latch = !latch;
				if (!latch)
					releaseLatched();
				break;
			case L_HOLD: flip(monopoly::HOLD_PARAM); break;
			case L_CHORD: chordButton(); break;
			case L_UNISON: knob[monopoly::KEY_ASSIGN_PARAM] = static_cast<float>(monopoly::MODE_UNISON); break;
			case L_SHARE: knob[monopoly::KEY_ASSIGN_PARAM] = static_cast<float>(monopoly::MODE_SHARE); break;
			case L_POLY: knob[monopoly::KEY_ASSIGN_PARAM] = static_cast<float>(monopoly::MODE_POLY); break;
			case L_ARP: press(monopoly::ARP_PARAM); break;  // off, on, latch
			case L_EFFECTS: flip(monopoly::EFFECTS_PARAM); break;
			default: break;
		}
	}

	void sceneDown(int index, bool shift) {
		if (!shift)
			loadPreset(index);
		else if (index < kSceneBlank)
			loadPreset(push::kSceneButtons + index);
		else if (index == kSceneBlank)
			blankPanel();
		else if (index < push::kSceneButtons)
			knob[P_CLOCK] = static_cast<float>(CLK_8 + index - kSceneClock);
	}

	/// The Push went to another instrument: the pads are released, what the
	/// latch (or HOLD, or the latch of the arpeggiator) keeps stays.
	void releaseAll() {
		for (int row = 0; row < push::kPadRows; row++)
			for (int col = 0; col < push::kPadCols; col++)
				padRelease(row, col);
		bend = 0.f;
		stripTouched = stripWheel = false;
		deleteHeld = false;
		guide.release();
	}

	/// The module was reset: silence, no chord memorised, nothing held. The
	/// params go back to their defaults (the blank panel) by themselves.
	void reset() {
		engine.reset();
		engine.assigner.clearChord();
		for (Key& x : key)
			x = Key();
		for (int n = 0; n < 128; n++) {
			refs[n] = 0;
			latchedNote[n] = leaving[n] = false;
		}
		for (bool& d : padDown)
			d = false;
		for (bool& d : cableDown)
			d = false;
		for (bool& d : linkDown)
			d = false;
		anyLeaving = false;
		latch = deleteHeld = false;
		lastChord = theory::Chord();
		litRow = litCol = -1;
		octave = 0;
		bend = 0.f;
		stripTouched = stripWheel = false;
		clockHigh = clockRise = false;
		highLeft = sinceStep = 0;
		loaded = -1;
	}

	// --- clock --------------------------------------------------------------------
	/// One 24 ppqn tick of Push Core: the clock line falls half a step after it
	/// rose, and rises when a step is due.
	void onTick(int64_t tick, const Context& c) {
		if (highLeft > 0 && --highLeft == 0)
			clockHigh = false;
		sinceStep++;
		int clk = clock();
		if (clk == CLK_MG2 || !stepDue(tick, c.swing, clk))
			return;
		clockHigh = clockRise = true;
		highLeft = highTicks(clk);
		sinceStep = 0;
	}

	void onTransportReset() {
		clockHigh = clockRise = false;
		highLeft = 0;
		// The pattern starts over from its first note.
		engine.assigner.arpIndex = -1;
		engine.assigner.arpDir = 1;
	}

	// --- audio --------------------------------------------------------------------
	/// The cable in GATE and the Chords next door: their notes are keys beside
	/// the pads'. A key of the cable goes down at 2 V and comes up under 1 V, as
	/// the engine reads it; while it is held its pitch follows.
	void outside(const In& in) {
		int channels = clampInt(in.jacks.channels, 0, monopoly::kMaxKeys);
		for (int ch = 0; ch < monopoly::kMaxKeys; ch++) {
			float g = ch < channels ? monopoly::sane(in.jacks.gate[ch]) : 0.f;
			bool now = cableDown[ch] ? g >= 1.f : g >= 2.f;
			float volts = ch < channels ? monopoly::sane(in.jacks.pitch[ch]) : 0.f;
			if (now && !cableDown[ch])
				strike(K_CABLE, ch, volts);
			else if (!now && cableDown[ch])
				lift(K_CABLE, ch);
			else if (now) {
				int k = find(K_CABLE, ch);
				if (k >= 0)
					key[k].volts = volts;
			}
			cableDown[ch] = now;
		}
		// The chord, a key per voice. Where one key plays the four VCOs the
		// machine takes the bass: the lowest note of the chord an octave down, as
		// the BASS jack of Chords and the mono synths have it, followed under a
		// held gate.
		bool one = mono();
		int voices = in.linked ? (in.link.channels > core::kLinkVoices ? core::kLinkVoices : in.link.channels) : 0;
		int low = -1;
		for (int ch = 0; ch < voices; ch++)
			if (in.link.gate[ch] >= 1.f && (low < 0 || in.link.pitch[ch] < in.link.pitch[low]))
				low = ch;
		for (int ch = 0; ch < core::kLinkVoices; ch++) {
			int from = one ? (ch == 0 ? low : -1) : (ch < voices && in.link.gate[ch] >= 1.f ? ch : -1);
			bool now = from >= 0;
			float volts = now ? in.link.pitch[from] - (one ? 1.f : 0.f) : 0.f;
			if (now && !linkDown[ch])
				strike(K_LINK, ch, volts);
			else if (!now && linkDown[ch])
				lift(K_LINK, ch, true);
			else if (now) {
				int k = find(K_LINK, ch);
				if (k >= 0)
					key[k].volts = volts;
			}
			linkDown[ch] = now;
		}
	}

	/// One sample. `voiceOn` false: OUTPUT and PHONES are silent, the assigner
	/// goes on: CV OUT and TRIG OUT keep working.
	monopoly::Outputs process(const In& in, const Context& c, bool voiceOn = true) {
		monopoly::Params p;
		monopoly::readPanel(knob, p);
		guide.advance(1.f / sampleRate);
		// The strip moves the BEND wheel from where the panel holds it.
		p.bend = monopoly::clampf(p.bend + bend, -1.f, 1.f);

		monopoly::Inputs ei = in.jacks;
		// Core's clock is a plug in ARPEGGIO TRIG IN; a real cable there wins.
		bool rise = false;
		extClock = in.jacks.arpTrigOn;
		coreClock = c.running && !extClock && clock() != CLK_MG2;
		if (coreClock) {
			ei.arpTrigOn = true;
			if (clockRise && engine.arpGate.high)
				ei.arpTrig = 0.f;  // one sample low, so that the edge of the step is seen
			else {
				rise = clockRise;
				clockRise = false;
				ei.arpTrig = clockHigh ? 10.f : 0.f;
			}
		}
		else {
			clockHigh = clockRise = false;
			highLeft = 0;
		}
		outside(in);
		// The keys that waited for the step go down with it (and at once when
		// nothing steps the arpeggiator any more).
		bool waiting = false;
		for (Key& x : key) {
			if (x.wait && (rise || !arpWaits())) {
				x.wait = false;
				if (x.tap && !(rise && p.arp == monopoly::ARP_LATCH))
					x = Key();  // nothing would keep that tap any more
			}
			waiting = waiting || (x.down && x.wait);
		}
		// What the latch kept leaves when the new keys are down: in this sample,
		// or after it for a legato.
		bool leave = anyLeaving && !waiting;
		if (leave && !legato())
			letGo();

		ei.channels = monopoly::kMaxKeys;
		for (int k = 0; k < monopoly::kMaxKeys; k++) {
			const Key& x = key[k];
			ei.gate[k] = x.down && !x.wait ? 10.f : 0.f;
			ei.pitch[k] = x.volts;
		}
		monopoly::Outputs out;
		drift.step(engine.drift);
		engine.process(p, ei, out);
		if (leave)
			letGo();
		// A tap was struck for this one sample: the arpeggiator has it.
		for (Key& x : key)
			if (x.tap && !x.wait)
				x = Key();
		shownBend.store(p.bend, std::memory_order_relaxed);
		if (!voiceOn)
			out.audio = out.phones = 0.f;
		return out;
	}

	// --- Push view ----------------------------------------------------------------
	/// What steps the arpeggiator right now.
	const char* clockText(const Context& c) const {
		return extClock ? "ext" : c.running ? kClockNames[clock()] : kClockNames[CLK_MG2];
	}
	/// The control an encoder turns does nothing as the switches stand: X-MOD
	/// outside the modes that cross-modulate, FREQ MOD with EFFECTS off.
	bool idle(int id) const {
		if (id == monopoly::FREQ_MOD_PARAM)
			return !isOn(monopoly::EFFECTS_PARAM);
		if (id == monopoly::XMOD_PARAM)
			return !isOn(monopoly::EFFECTS_PARAM) || at(monopoly::EFFECT_MODE_PARAM) == monopoly::FX_SYNC;
		return false;
	}

	void render(core::Canvas& cv, const Context& c) const {
		using push::PushColor;
		using push::Led;
		using push::ButtonColor;
		using namespace monopoly;
		const Assigner& a = engine.assigner;
		bool one = mono();
		// The keys that count for the assigner (held, latched, kept by HOLD or by
		// the latch of the arpeggiator, waiting for their step) and those a VCO
		// plays right now.
		bool counts[128] = {}, sounds[128] = {};
		for (const monopoly::Key& k : a.key) {
			int note = k.used ? noteOf(k.pitch) : -1;
			if (note >= 0)
				counts[note] = true;
		}
		for (const Key& x : key)
			if (x.down && x.source == K_PAD)
				counts[x.id] = true;
		for (const Slot& s : a.slot) {
			int note = s.on && s.key >= 0 && a.key[s.key].used ? noteOf(a.key[s.key].pitch) : -1;
			if (note >= 0)
				sounds[note] = true;
		}
		int rows = one ? push::kPadRows : kKeyRows;
		for (int row = 0; row < rows; row++)
			for (int col = 0; col < push::kPadCols; col++) {
				int degree = theory::floorMod(col + kRowDegrees * row, c.scale->size);
				int note = keyNote(row, col, c);
				PushColor pc = note < 0 ? PushColor::Off
				             : sounds[note] ? PushColor::White  // a VCO plays it
				             : counts[note] ? PushColor::Grey   // it counts, and waits
				             : degree == 0 ? kHue
				             : theory::isThirdOrFifth(*c.scale, degree) ? push::dim(kHue) : PushColor::DarkGrey;
				cv.setPad(row, col, pc);
			}
		// Chords, coloured as in Chords: I IV V, the minor family, the diminished one.
		for (int row = rows; row < push::kPadRows; row++)
			for (int col = 0; col < push::kPadCols; col++) {
				int family = theory::degreeFamily(*c.scale, col);
				PushColor hue = family == 0 ? PushColor::Blue : family == 1 ? PushColor::Orchid : PushColor::Red;
				bool down = padDown[row * push::kPadCols + col];
				cv.setPad(row, col, down || (row == litRow && col == litCol && latch) ? PushColor::White
				                  : row == kKeyRows ? hue : push::dim(hue));
			}

		// One position per press: green (where the machine is switched on with
		// it), yellow, red.
		static const ButtonColor kThree[3] = {ButtonColor::Green, ButtonColor::Yellow, ButtonColor::Red};
		auto sw = [&](int i, bool on, ButtonColor color) { cv.setLower(i, on ? color : ButtonColor::Amber, on ? Led::Full : Led::Dim); };
		int mode = keyMode(), arp = arpSwitch();
		bool effects = isOn(EFFECTS_PARAM);
		if (c.shift) {
			for (int i = 0; i < push::kRowButtons; i++) {
				int id = kShiftParam[i];
				if (id == PHASE_RESET_PARAM || id == AUTO_DAMP_PARAM)
					sw(i, isOn(id), ButtonColor::Green);
				else  // two or three positions that are all something
					cv.setLower(i, kThree[stepOf(id) % 3], Led::Full);
			}
		}
		else {
			sw(L_LATCH, latch, ButtonColor::Green);
			sw(L_HOLD, isOn(HOLD_PARAM), ButtonColor::Green);
			sw(L_CHORD, mode == MODE_CHORD, ButtonColor::Yellow);
			sw(L_UNISON, mode == MODE_UNISON, ButtonColor::Green);
			sw(L_SHARE, mode == MODE_SHARE, ButtonColor::Green);
			sw(L_POLY, mode == MODE_POLY, ButtonColor::Green);
			// Green = on, yellow = latch.
			sw(L_ARP, arp != ARP_OFF, arp == ARP_LATCH ? ButtonColor::Yellow : ButtonColor::Green);
			// Green = SYNC, yellow = S&X, red = X-MOD.
			sw(L_EFFECTS, effects, kThree[stepOf(EFFECT_MODE_PARAM) % 3]);
		}
		for (int i = 0; i < push::kSceneButtons; i++) {
			if (!c.shift || i < kSceneBlank) {
				int n = i + (c.shift ? push::kSceneButtons : 0);
				if (n >= kPresetCount)
					cv.setScene(i, ButtonColor::Off, Led::Dim);
				else
					cv.setScene(i, n == loaded ? ButtonColor::Green : ButtonColor::Amber, n == loaded ? Led::Full : Led::Dim);
			}
			else if (i == kSceneBlank)
				cv.setScene(i, loaded < 0 ? ButtonColor::Green : ButtonColor::Amber, loaded < 0 ? Led::Full : Led::Dim);
			else {
				bool on = CLK_8 + i - kSceneClock == clock();
				cv.setScene(i, on ? ButtonColor::Yellow : ButtonColor::Amber, on ? Led::Full : Led::Dim);
			}
		}
		machine::drawHeld(cv, push::Button::Shift, c.shift);
		machine::drawHeld(cv, push::Button::Delete, deleteHeld);
		machine::drawHeld(cv, push::Button::OctaveDown, octave < 0);
		machine::drawHeld(cv, push::Button::OctaveUp, octave > 0);
		cv.setButton(push::Button::Undo, undo.armed ? Led::Dim : Led::Off);

		// --- display ---
		char buf[40], text[24];
		cv.setBlock(0, 0, "Mono/Poly");
		if (loaded >= 0)
			std::snprintf(buf, sizeof(buf), "%d %s", loaded + 1, kPresets[loaded].name);
		else
			std::snprintf(buf, sizeof(buf), "blank panel");
		cv.setBlock(0, 1, buf);
		const char* kept = isOn(HOLD_PARAM) ? (latch ? " hold latch" : " hold") : (latch ? " latch" : "");
		if (mode == MODE_CHORD) {
			chordText(a.chordOn, a.chordOffset, text, sizeof(text));
			std::snprintf(buf, sizeof(buf), "CHORD %s%s", text, kept);
		}
		else
			std::snprintf(buf, sizeof(buf), "%s%s", kModeNames[mode], kept);
		cv.setBlock(0, 2, buf);
		// The arpeggiator and what steps it, the octave of the pads, PHASE RESET.
		const char* reset = isOn(PHASE_RESET_PARAM) ? " PR" : "";
		if (arp == ARP_OFF)
			std::snprintf(buf, sizeof(buf), "arp off o%+d%s", octave, reset);
		else
			std::snprintf(buf, sizeof(buf), "%s %s o%+d%s", arp == ARP_LATCH ? "arpL" : "arp", clockText(c), octave, reset);
		cv.setBlock(0, 3, buf);

		for (int i = 0; i < push::kEncoders; i++) {
			int id = kEncoderParam[i];
			cv.setColumn(1, i, kEncoderLabels[i]);
			if (id == CUTOFF_PARAM) {
				float hz = cutoffHz(knob[id]);
				std::snprintf(text, sizeof(text), hz < 1000.f ? "%.0f Hz" : "%.1f k", hz < 1000.f ? hz : hz / 1000.f);
			}
			else if (id == FILTER_D_PARAM || id == AMP_R_PARAM) {
				float s = decayTau(knob[id]);  // a time constant
				std::snprintf(text, sizeof(text), s < 1.f ? "%.0f ms" : "%.1f s", s < 1.f ? s * 1000.f : s);
			}
			else if (id == EG_INT_PARAM)  // its own scale, -5 to +5
				std::snprintf(text, sizeof(text), "%+.1f", knob[id] * 5.f);
			else if (id == DETUNE_PARAM)
				std::snprintf(text, sizeof(text), "%.0f ct", knob[id] * kDetuneCents);
			else
				std::snprintf(text, sizeof(text), "%.1f", knob[id] * 10.f);
			// In brackets while it does nothing.
			if (idle(id))
				std::snprintf(buf, sizeof(buf), "[%s]", text);
			else
				std::snprintf(buf, sizeof(buf), "%s", text);
			cv.setColumn(2, i, buf);
		}
		guide.apply(cv, c.shift, [&](core::Legend& l, bool shiftLayer) { legend(l, shiftLayer, c); });
	}

	/// The names of the buttons (Select held, Shift held: core/Guide.hpp).
	void legend(core::Legend& l, bool shiftLayer, const Context& c) const {
		using namespace monopoly;
		static const char* const kFx[3] = {"x-mod", "s&x", "sync"};
		auto onOff = [&](int id) { return isOn(id) ? "on" : "off"; };
		if (shiftLayer) {
			static const char* const kRanges[3] = {"1 oct", "2 oct", "full"};
			static const char* const kModes[3] = {"up/down", "down", "up"};
			l.setLower(0, "PH RESET", onOff(PHASE_RESET_PARAM));
			l.setLower(1, "TRIGGER", isOn(TRIGGER_PARAM) ? "single" : "multiple");
			l.setLower(2, "AUTODAMP", onOff(AUTO_DAMP_PARAM));
			l.setLower(3, "ARP RNGE", kRanges[at(ARP_RANGE_PARAM)]);
			l.setLower(4, "ARP MODE", kModes[at(ARP_MODE_PARAM)]);
			l.setLower(5, "FM SRC", isOn(FREQ_MOD_SOURCE_PARAM) ? "VCF EG" : "MG1");
			l.setLower(6, "FX MODE", kFx[at(EFFECT_MODE_PARAM)]);
			l.setLower(7, "SNGL/DBL", isOn(SINGLE_PARAM) ? "single" : "double");
			for (int i = 0; i < kSceneBlank && push::kSceneButtons + i < kPresetCount; i++)
				l.setScene(i, kPresets[push::kSceneButtons + i].name, push::kSceneButtons + i == loaded ? "on" : "");
			l.setScene(kSceneBlank, "BLANK", loaded < 0 ? "on" : "");
			char name[9];
			for (int k = CLK_8; k <= CLK_32; k++) {
				std::snprintf(name, sizeof(name), "ARP %s", kClockNames[k]);
				l.setScene(kSceneClock + k - CLK_8, name, k == clock() ? (c.running ? "on" : "stop") : "");
			}
			return;
		}
		int mode = keyMode(), arp = arpSwitch();
		l.setLower(L_LATCH, "LATCH", latch ? "on" : "off");
		l.setLower(L_HOLD, "HOLD", onOff(HOLD_PARAM));
		l.setLower(L_CHORD, "CHORDMEM", mode == MODE_CHORD ? "on" : "off");
		l.setLower(L_UNISON, "UNISON", mode == MODE_UNISON ? "on" : "off");
		l.setLower(L_SHARE, "UNI/SHAR", mode == MODE_SHARE ? "on" : "off");
		l.setLower(L_POLY, "POLY", mode == MODE_POLY ? "on" : "off");
		l.setLower(L_ARP, "ARPEGGIO", arp == ARP_OFF ? "off" : arp == ARP_LATCH ? "latch" : "on");
		l.setLower(L_EFFECTS, "EFFECTS", isOn(EFFECTS_PARAM) ? kFx[at(EFFECT_MODE_PARAM)] : "off");
		for (int i = 0; i < push::kSceneButtons && i < kPresetCount; i++)
			l.setScene(i, kPresets[i].name, i == loaded ? "on" : "");
	}

	/// The line of the module panel.
	void status(char* buf, size_t size) const {
		static const char* const kModes[4] = {"chord memory", "unison", "unison/share", "poly"};
		int arp = arpSwitch();
		std::snprintf(buf, size, "%s  %s%s%s%s", loaded >= 0 ? kPresets[loaded].name : "blank", kModes[keyMode()],
		              arp == monopoly::ARP_OFF ? "" : arp == monopoly::ARP_LATCH ? "  arp latch" : "  arp",
		              isOn(monopoly::HOLD_PARAM) ? "  hold" : "", latch ? "  latch" : "");
	}
};


// --- the Device button: the pages of controls after the first one ---------------
// Plain data (core/Device.hpp): for each encoder of a page, the Rack param of
// the module it turns, a name of eight characters at most and how the value
// reads. The first page is the one above. The others are the replica's own
// pages of eight (the order of its params, monopoly::ParamId): every param is
// on one of them, once, and the clock switch takes a free place of the last.
namespace device {

using namespace core;
using namespace monopoly;
constexpr int kRackParams = P_COUNT;  // the module's params are this list (MonoPoly.cpp)

// The positions of a switch, from the bottom of the panel to the top (from
// left to right for a selector and for the buttons).
constexpr const char* kOnOff = "OFF|ON";
constexpr const char* kWave = "TRI|SAW|PWM|PW";
constexpr const char* kOctave = "16'|8'|4'|2'";
constexpr const char* kDest = "VCF|PITCH|VCO1/SLV";

constexpr DevicePage kPages[] = {
	{"VCF", {
		{CUTOFF_PARAM, "Cutoff", DEV_DIAL, nullptr}, {RESONANCE_PARAM, "Reso", DEV_DIAL, nullptr},
		{EG_INT_PARAM, "EG Int", DEV_BIPOLAR, nullptr}, {KBD_TRACK_PARAM, "Kbd Trk", DEV_DIAL, nullptr},
		{FILTER_A_PARAM, "Attack", DEV_DIAL, nullptr}, {FILTER_D_PARAM, "Decay", DEV_DIAL, nullptr},
		{FILTER_S_PARAM, "Sustain", DEV_DIAL, nullptr}, {FILTER_R_PARAM, "Release", DEV_DIAL, nullptr}}},
	{"VCA+LEVELS", {
		{AMP_A_PARAM, "Attack", DEV_DIAL, nullptr}, {AMP_D_PARAM, "Decay", DEV_DIAL, nullptr},
		{AMP_S_PARAM, "Sustain", DEV_DIAL, nullptr}, {AMP_R_PARAM, "Release", DEV_DIAL, nullptr},
		{LEVEL_1_PARAM, "VCO 1", DEV_DIAL, nullptr}, {LEVEL_2_PARAM, "VCO 2", DEV_DIAL, nullptr},
		{LEVEL_3_PARAM, "VCO 3", DEV_DIAL, nullptr}, {LEVEL_4_PARAM, "VCO 4", DEV_DIAL, nullptr}}},
	{"VCO", {
		{WAVE_1_PARAM, "Wave 1", DEV_SWITCH, kWave}, {WAVE_2_PARAM, "Wave 2", DEV_SWITCH, kWave},
		{WAVE_3_PARAM, "Wave 3", DEV_SWITCH, kWave}, {WAVE_4_PARAM, "Wave 4", DEV_SWITCH, kWave},
		{OCTAVE_1_PARAM, "Oct 1", DEV_SWITCH, kOctave}, {OCTAVE_2_PARAM, "Oct 2", DEV_SWITCH, kOctave},
		{OCTAVE_3_PARAM, "Oct 3", DEV_SWITCH, kOctave}, {OCTAVE_4_PARAM, "Oct 4", DEV_SWITCH, kOctave}}},
	{"TUNING", {
		{NOISE_PARAM, "Noise", DEV_DIAL, nullptr}, {TUNE_2_PARAM, "Tune 2", DEV_BIPOLAR, nullptr},
		{TUNE_3_PARAM, "Tune 3", DEV_BIPOLAR, nullptr}, {TUNE_4_PARAM, "Tune 4", DEV_BIPOLAR, nullptr},
		{DETUNE_PARAM, "Detune", DEV_DIAL, nullptr}, {PORTAMENTO_PARAM, "Porta", DEV_DIAL, nullptr},
		{TRANSPOSE_PARAM, "Transpos", DEV_SWITCH, "DOWN|NORMAL|UP"}, {MASTER_TUNE_PARAM, "MastTune", DEV_BIPOLAR, nullptr}}},
	{"EFFECTS+PW", {
		{EFFECTS_PARAM, "Effects", DEV_SWITCH, kOnOff}, {EFFECT_MODE_PARAM, "Mode", DEV_SWITCH, "X-MOD|S&X|SYNC"},
		{SINGLE_PARAM, "Sngl/Dbl", DEV_SWITCH, "DOUBLE|SINGLE"}, {XMOD_PARAM, "X-Mod", DEV_DIAL, nullptr},
		{FREQ_MOD_PARAM, "Freq Mod", DEV_DIAL, nullptr}, {FREQ_MOD_SOURCE_PARAM, "FM Src", DEV_SWITCH, "MG1|VCF EG"},
		{PW_PARAM, "PW", DEV_DIAL, nullptr}, {PWM_INT_PARAM, "PWM Int", DEV_DIAL, nullptr}}},
	{"MG+WHEELS", {
		{PWM_SOURCE_PARAM, "PWM Src", DEV_SWITCH, "MG2|MG1|VCF EG"}, {MG1_FREQ_PARAM, "MG1Freq", DEV_DIAL, nullptr},
		{MG1_WAVE_PARAM, "MG1 Wave", DEV_SWITCH, "TRI|SAW DOWN|SAW UP|SQUARE"}, {MG2_FREQ_PARAM, "MG2Freq", DEV_DIAL, nullptr},
		{BEND_INT_PARAM, "Bend Int", DEV_DIAL, nullptr}, {BEND_DEST_PARAM, "BendDst", DEV_SWITCH, kDest},
		{MG_INT_PARAM, "MG1 Int", DEV_DIAL, nullptr}, {MG_DEST_PARAM, "MG1 Dest", DEV_SWITCH, kDest}}},
	{"KEYS+ARP", {
		{KEY_ASSIGN_PARAM, "KeyAssgn", DEV_SWITCH, "CHORD|UNISON|SHARE|POLY"}, {HOLD_PARAM, "Hold", DEV_SWITCH, kOnOff},
		{TRIGGER_PARAM, "Trigger", DEV_SWITCH, "MULTIPLE|SINGLE"}, {AUTO_DAMP_PARAM, "AutoDmp", DEV_SWITCH, kOnOff},
		{ARP_PARAM, "Arpeggio", DEV_SWITCH, "OFF|ON|LATCH"}, {ARP_MODE_PARAM, "ArpMode", DEV_SWITCH, "UP/DOWN|DOWN|UP"},
		{ARP_RANGE_PARAM, "ArpRange", DEV_SWITCH, "1 OCT|2 OCT|FULL"}, {PHASE_RESET_PARAM, "PhaseRst", DEV_SWITCH, kOnOff}}},
	{"WHEELS+OUT", {
		{BEND_WHEEL_PARAM, "BendWhl", DEV_BIPOLAR, nullptr}, {MG_WHEEL_PARAM, "MG1 Whl", DEV_DIAL, nullptr},
		{VOLUME_PARAM, "Volume", DEV_DIAL, nullptr}, {OUTPUT_PARAM, "Output", DEV_SWITCH, "OFF|LOW|HIGH"},
		{P_CLOCK, "ArpClock", DEV_SWITCH, "MG2|1/8|1/16|1/32"}, kDeviceNone, kDeviceNone, kDeviceNone}},
};
constexpr DeviceMap kMap = {kPages, sizeof(kPages) / sizeof(kPages[0])};

}  // namespace device

}  // namespace pushmonopoly
