#pragma once
// Push Polysix — the Korg Polysix played from the Push, notes, chords and its
// arpeggiator. Pure C++17, no Rack dependency: tests/test_polysix.cpp drives
// it with the host compiler.
//
// The sound is the engine of the Polysix replica ("Poly 6"). Voice.hpp,
// Effects.hpp, Assigner.hpp, Polysix.hpp and Program.hpp in this folder are
// copies of "Desktop\machines vcv\POLYSIX\src\dsp\", unchanged, and must be
// kept in sync with it (see ../README.txt, `make machines-check`). p6::Engine
// runs whole: six voices, its key assigner (POLY, UNISON, CHORD MEMORY, HOLD
// and the arpeggiator), MG, PWM oscillator, the three effects. The 32 programs
// and the nineteen buttons are the replica's panel logic, p6::Program.
//
// One view, split like Chords above Keys (row 0 = bottom):
//   rows 7-4  chords of the mood: column = degree I..VII then I above, row =
//             flavour (plain, wide, seventh, ninth, from the bottom), voice
//             led from the previous chord (theory::buildChord / voiceLead,
//             as Chords and Juno do)
//   rows 3-0  a polyphonic keyboard in the mood, laid out like Keys
//             (pad = degree col + 3 * row, roots lit); the keys that count for
//             the assigner (held, latched, kept by HOLD) are white
//   lower row    latch | HOLD | CHORD MEMORY | UNISON | POLY | ARPEGGIO |
//                arpeggiator MODE | EFFECTS mode
//     + Shift    6 = arpeggiator LATCH, 7 = arpeggiator RANGE
//   scene        programs 1-8 of the bank (after WRITE: store there)
//     + Shift    1-4 = bank A-D, 6-8 = arpeggiator step under Core's clock:
//                1/8, 1/16, 1/32
//   encoders     Cutoff, Resonance, EG Intensity, Attack, Decay, Sustain,
//                Release, Effects Speed/Intensity
//   touch strip  the BEND wheel (springs back); Shift + strip = the MG wheel
//                (stays where it is left, as the wheel does)
//   Octave -/+   keyboard and chords by octaves, within the 61 keys
//
// The latch is the surface's, as in Juno: what is kept is replaced by the next
// gesture. The assigner's HOLD is not that: it piles keys up until it is
// switched off (the manual uses it to enter a chord one note at a time), so
// it has its own button next to the latch.
//
// The arpeggiator is the assigner's, untouched. While Core's transport runs,
// the surface feeds the engine's ARPEGGIO TRIG IN path (p6::CvIn::trig, which
// disconnects the internal clock exactly as a plug in that jack does) one
// short pulse per step of Core's 24 ppqn ticks: an eighth, a sixteenth or a
// thirty-second (`P_ARPDIV`), on the swung grid of sixteenths. A transport
// reset is the engine's arpeggiator reset. A cable in the module's own TRIG IN
// wins over Core; with the transport stopped the SPEED knob runs the pattern,
// as on the replica.
//
// `knob` is the whole panel, in the order of the replica's Rack params
// (Poly6.cpp, ParamId), plus the step of the arpeggiator: the module binds
// one Rack param to each entry. The params are the sound: a Push encoder, a
// lower button and a panel knob move the same value, and a program called
// from the panel or from a scene button moves them, where the knobs of the
// instrument stay put. The keys of the panel play the same voices as the pads
// (`panelMouseKey`, `panelLatched`) and the panel draws every key that counts
// (`shownKeys`): atomics, the panel is drawn and clicked from the UI thread.
#include "../Machine.hpp"
#include "../../core/Device.hpp"
#include "../../core/Guide.hpp"
#include "../../core/Analog.hpp"
#include "Program.hpp"

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace pushp6 {

using machine::Context;

// Every control of the panel as one list, in the order of the replica's
// params: one Rack param per entry.
enum Param {
	P_KNOB,                            // the fourteen knobs, in p6::Knob order
	P_OCTAVE = P_KNOB + p6::K_COUNT,   // 16', 8', 4'
	P_WAVEFORM, P_SUB, P_VCAMODE, P_ATTENUATOR, P_MOD, P_FXMODE,
	P_ARPSPEED, P_ARPRANGE, P_ARPMODE, P_ARPLATCH,
	P_BUTTON,                          // the nineteen push buttons, in p6::Button order
	P_VOLUME = P_BUTTON + p6::B_COUNT,
	P_OUTPUT, P_TUNE, P_BENDINT, P_BEND, P_MGWHEEL, P_TAPE, P_WRITEENABLE,
	P_ARPDIV,                          // added: the step under Core's clock
	P_COUNT
};

enum Division { DIV_8, DIV_16, DIV_32 };
constexpr const char* kDivisionNames[3] = {"1/8", "1/16", "1/32"};

inline void fromPatch(const p6::Patch& p, float* v) {
	for (int i = 0; i < p6::K_COUNT; i++)
		v[P_KNOB + i] = p.k[i];
	v[P_OCTAVE] = p.octave;
	v[P_WAVEFORM] = p.waveform;
	v[P_SUB] = p.sub;
	v[P_VCAMODE] = p.vcaMode;
	v[P_ATTENUATOR] = p.attenuator;
	v[P_MOD] = p.mgMod;
	v[P_FXMODE] = p.fxMode;
}

inline int position(const float* v, int i) {
	return static_cast<int>(std::lround(v[i]));
}

inline void patchFrom(const float* v, p6::Patch& p) {
	auto pos = [&](int i, int max) {
		int n = position(v, i);
		return static_cast<uint8_t>(n < 0 ? 0 : (n > max ? max : n));
	};
	for (int i = 0; i < p6::K_COUNT; i++)
		p.k[i] = v[P_KNOB + i];
	p.octave = pos(P_OCTAVE, 2);
	p.waveform = pos(P_WAVEFORM, 2);
	p.sub = pos(P_SUB, 2);
	p.vcaMode = pos(P_VCAMODE, 1);
	p.attenuator = pos(P_ATTENUATOR, 10);
	p.mgMod = pos(P_MOD, 2);
	p.fxMode = pos(P_FXMODE, 3);
}

inline void controlsFrom(const float* v, p6::Controls& c) {
	c.volume = v[P_VOLUME];
	c.outputLevel = position(v, P_OUTPUT);
	c.tune = v[P_TUNE];
	c.bendIntensity = v[P_BENDINT];
	c.bend = v[P_BEND];
	c.mgWheel = v[P_MGWHEEL];
	c.arpSpeed = v[P_ARPSPEED];
}

inline void panelFrom(const float* v, p6::PanelIn& in) {
	p6::Patch p;
	patchFrom(v, p);
	for (int i = 0; i < p6::K_COUNT; i++)
		in.k[i] = p.k[i];
	in.octave = p.octave;
	in.waveform = p.waveform;
	in.sub = p.sub;
	in.vcaMode = p.vcaMode;
	in.attenuator = p.attenuator;
	in.mgMod = p.mgMod;
	in.fxMode = p.fxMode;
	for (int b = 0; b < p6::B_COUNT; b++)
		in.button[b] = v[P_BUTTON + b] > 0.5f;
	in.writeEnable = v[P_WRITEENABLE] >= 0.5f;
}

inline bool samePatch(const p6::Patch& a, const p6::Patch& b) {
	for (int i = 0; i < p6::K_COUNT; i++)
		if (a.k[i] != b.k[i])
			return false;
	return a.octave == b.octave && a.waveform == b.waveform && a.sub == b.sub && a.vcaMode == b.vcaMode
	    && a.attenuator == b.attenuator && a.mgMod == b.mgMod && a.fxMode == b.fxMode;
}

/// True on the tick where a step of the arpeggiator starts. The grid is the
/// sixteenths of every instrument (machine::stepStarts: the off-beat ones
/// delayed by the global swing, up to half a step). An eighth is every other
/// sixteenth, the ones that never move; a thirty-second is each sixteenth and
/// the middle of the way to the next one.
inline bool stepDue(int64_t tick, float swing, int division) {
	int64_t sixteenth = tick / machine::kTicksPerStep;
	int phase = static_cast<int>(tick % machine::kTicksPerStep);
	bool off = sixteenth % 2 == 1;
	int late = static_cast<int>(swing * machine::kHalfStep);
	if (division == DIV_8)
		return !off && phase == 0;
	int start = off ? late : 0;
	if (phase == start)
		return true;
	if (division != DIV_32)
		return false;
	int next = machine::kTicksPerStep + (off ? 0 : late);
	return phase == (start + next) / 2;
}

constexpr int kEncoderParam[push::kEncoders] = {
	P_KNOB + p6::K_CUTOFF, P_KNOB + p6::K_RESONANCE, P_KNOB + p6::K_EG_INT, P_KNOB + p6::K_ATTACK,
	P_KNOB + p6::K_DECAY, P_KNOB + p6::K_SUSTAIN, P_KNOB + p6::K_RELEASE, P_KNOB + p6::K_FX_SPEED,
};
constexpr const char* kEncoderLabels[push::kEncoders] = {"Cutoff", "Reso", "EG Int", "Attack", "Decay", "Sustain", "Release", "Effects"};
// The eighth encoder is named after the effect it sets.
constexpr const char* kFxNames[4] = {"FX off", "Chorus", "Phase", "Ensemble"};
enum Lower { L_LATCH, L_HOLD, L_CHORD, L_UNISON, L_POLY, L_ARP, L_ARPMODE, L_FX };
// With Shift.
constexpr int kLowerArpLatch = L_ARP, kLowerArpRange = L_ARPMODE;
constexpr int kSceneBanks = 4;          // Shift + scene 1-4
constexpr int kSceneDivision = 5;       // Shift + scene 6-8

constexpr int kKeyRows = 4;         // rows 0-3: the keyboard
constexpr int kRowDegrees = 3;      // degrees between two keyboard rows, as in Keys
constexpr int kChordNotes = theory::kMaxChordSize;
constexpr int kMaxOctave = 1;       // the pads stay on the 61 keys
constexpr push::PushColor kHue = push::PushColor::Blue;
// The keyboard: 61 keys from C2 (at 8'), the only ones the assigner scans.
constexpr int kPanelKeys = p6::kKeys;
constexpr int kLowestKey = p6::kLowestNote;
constexpr int kHighestKey = p6::kLowestNote + p6::kKeys - 1;
// Chord rows, from row 4 up.
constexpr theory::ChordFlavor kFlavors[4] = {
	theory::ChordFlavor::Basic, theory::ChordFlavor::Wide, theory::ChordFlavor::Seventh, theory::ChordFlavor::Ninth,
};

struct In {
	p6::CvIn cv;  // the rear panel: fcM, TRIG IN, the pedal, reset, V/OCT and GATE
};

struct Out {
	float out = 0.f;     // OUTPUT, after the HIGH / LOW / OFF switch
	float phones = 0.f;  // PHONES
};

struct Surface {
	p6::Engine engine;
	p6::Program program;          // buttons, the 32 programs, lamps
	float knob[P_COUNT];

	// What each pad plays while it is down (MIDI notes, -1 = nothing).
	int8_t padNotes[push::kPadCount][kChordNotes];
	bool padDown[push::kPadCount] = {};
	uint8_t refs[128] = {};       // pads, panel keys (or the latch) holding each note
	bool latchedNote[128] = {};   // kept by the latch
	bool latch = false;
	theory::Chord lastChord;      // for the voice leading
	int litRow = -1, litCol = -1; // the chord pad played last
	int octave = 0;
	float bend = 0.f;             // the strip, added to the wheel of the panel
	bool stripTouched = false, stripWheel = false;
	float stripRest;

	// Core's clock on the arpeggiator.
	int pulse = 0;                // samples the trigger stays high
	int resetPulse = 0;
	bool coreClock = false;       // Core stepped the arpeggiator at the last sample

	// The keys of the front panel.
	bool panelDown[kPanelKeys] = {};
	// UI thread on the other side.
	std::atomic<int> panelMouseKey{-1};       // the key under the mouse
	std::atomic<uint64_t> panelLatched{0};    // keys held with Ctrl+click
	std::atomic<uint64_t> shownKeys{0};       // keys that count, pads and mouse together

	// What Select and Shift show, and the two-second messages (core/Guide.hpp).
	core::Guide guide;

	// One level of undo: the panel as it was before a program was called over it
	// (the retouches a recall discards), or the program a WRITE replaced. A
	// second Undo puts the change back.
	struct Undo {
		uint32_t serial = 0;  // one more each time something is kept (Instrument::undoStamp)
		bool armed = false, undone = false, stored = false;
		float knob[P_COUNT] = {};       // a recall: the panel
		int bank = 0, number = 0;
		bool manual = true;
		p6::Patch patch;                // a WRITE: the program that was there
		int index = 0;
		char what[24] = {};
	} undo;
	void keepPanel() {
		for (int i = 0; i < P_COUNT; i++)
			undo.knob[i] = knob[i];
		undo.bank = program.bank;
		undo.number = program.number;
		undo.manual = program.manual;
		undo.stored = false;
		undo.armed = true;
		undo.serial++;
		undo.undone = false;
	}
	void undoPress() {
		if (!undo.armed) {
			guide.say("UNDO: nothing to undo");
			return;
		}
		if (undo.stored) {
			p6::Patch now = program.store[undo.index];
			program.store[undo.index] = undo.patch;
			undo.patch = now;
		}
		else {
			for (int i = 0; i < P_COUNT; i++) {
				float now = knob[i];
				knob[i] = undo.knob[i];
				undo.knob[i] = now;
			}
			int bank = program.bank, number = program.number;
			bool manual = program.manual;
			program.bank = undo.bank;
			program.number = undo.number;
			program.manual = undo.manual;
			undo.bank = bank;
			undo.number = number;
			undo.manual = manual;
			patchFrom(knob, program.cur);
		}
		undo.undone = !undo.undone;
		guide.say("%s: %s", undo.undone ? "UNDO" : "REDO", undo.what);
	}

	Surface() {
		for (float& v : knob)
			v = 0.f;
		// The panel opens on the first program of the memory, the rest as the
		// replica's panel does.
		fromPatch(p6::factoryPatch(0), knob);
		p6::Controls c;
		knob[P_ARPSPEED] = c.arpSpeed;
		knob[P_VOLUME] = c.volume;
		knob[P_OUTPUT] = static_cast<float>(c.outputLevel);
		knob[P_BENDINT] = c.bendIntensity;
		knob[P_WRITEENABLE] = 1.f;
		knob[P_ARPDIV] = static_cast<float>(DIV_16);
		program.load(0);
		for (auto& pad : padNotes)
			for (int8_t& n : pad)
				n = -1;
		stripRest = push::stripValue(8192);
	}

	void setSampleRate(float sr) {
		if (sr == engine.sampleRate)
			return;
		// The engine starts again with every key up.
		engine.setSampleRate(sr);
		forgetKeys();
	}

	// --- notes --------------------------------------------------------------------
	static bool onKeyboard(int note) { return note >= kLowestKey && note <= kHighestKey; }

	void noteOn(int note) {
		if (!onKeyboard(note))
			return;
		if (latchedNote[note]) {  // struck again under the latch: it is the pad's now
			latchedNote[note] = false;
			refs[note]--;
		}
		if (refs[note]++ == 0)
			engine.noteOn(note);
	}
	void noteOff(int note) {
		if (!onKeyboard(note) || refs[note] == 0)
			return;
		if (--refs[note] == 0)
			engine.noteOff(note);
	}
	void releaseLatched() {
		for (int n = 0; n < 128; n++)
			if (latchedNote[n]) {
				latchedNote[n] = false;
				noteOff(n);
			}
	}
	bool anyPadDown() const {
		for (bool d : padDown)
			if (d)
				return true;
		return false;
	}
	/// The engine let every key go by itself (a new sample rate, a reset).
	void forgetKeys() {
		for (int n = 0; n < 128; n++) {
			refs[n] = 0;
			latchedNote[n] = false;
		}
		for (bool& d : padDown)
			d = false;
		for (bool& d : panelDown)
			d = false;
	}

	/// The note of a keyboard pad, -1 when it is off the 61 keys.
	int keyNote(int row, int col, const Context& c) const {
		int note = theory::degreePitch(*c.scale, c.root, col + kRowDegrees * row, octave - 1) + 60;
		return onKeyboard(note) ? note : -1;
	}

	void padPress(int row, int col, const Context& c) {
		int index = row * push::kPadCols + col;
		if (padDown[index])
			return;
		// Latched: a new gesture replaces what was kept.
		if (latch && !anyPadDown())
			releaseLatched();
		int8_t* notes = padNotes[index];
		for (int i = 0; i < kChordNotes; i++)
			notes[i] = -1;
		if (row < kKeyRows) {
			notes[0] = static_cast<int8_t>(keyNote(row, col, c));
		}
		else {
			theory::Chord chord = theory::buildChord(*c.scale, c.root, col, kFlavors[row - kKeyRows], octave);
			chord = theory::voiceLead(lastChord, chord);
			lastChord = chord;
			litRow = row;
			litCol = col;
			for (int i = 0; i < chord.size && i < kChordNotes; i++) {
				// A note of a chord that falls off the keyboard comes back by octaves.
				int note = chord.pitches[i] + 60;
				while (note < kLowestKey)
					note += 12;
				while (note > kHighestKey)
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
			if (latch && !latchedNote[note] && refs[note] == 1)
				latchedNote[note] = true;  // the latch keeps it
			else
				noteOff(note);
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
					bend = 0.f;  // the BEND wheel springs back, the MG wheel stays
				break;
			case T::Strip:
				if (stripWheel)  // Shift + strip: the MG wheel, from the bottom up
					knob[P_MGWHEEL] = e.strip < 0.f ? 0.f : (e.strip > 1.f ? 1.f : e.strip);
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
					machine::KnobDef k{"", 0.f, 1.f, 0.f, false};
					knob[kEncoderParam[i]] = machine::nudge(k, knob[kEncoderParam[i]], e.delta, c.shift);
				}
				break;
			}
			case T::Button:
				if (e.button == push::Button::OctaveDown && e.down)
					octave = octave > -kMaxOctave ? octave - 1 : octave;
				else if (e.button == push::Button::OctaveUp && e.down)
					octave = octave < kMaxOctave ? octave + 1 : octave;
				else if (e.button == push::Button::Undo && e.down)
					undoPress();
				break;
			default:
				break;
		}
	}

	/// One of the nineteen buttons of the panel, pressed from the Push: the
	/// replica's own button logic, on what the params hold.
	void press(int button) {
		p6::PanelIn in;
		panelFrom(knob, in);
		patchFrom(knob, program.cur);
		program.press(button, in, engine.assigner);
		fromPatch(program.cur, knob);
	}

	void lowerDown(int index, bool shift) {
		auto cycle = [&](int id, int count) { knob[id] = static_cast<float>((position(knob, id) + 1) % count); };
		if (shift) {
			if (index == kLowerArpLatch)
				cycle(P_ARPLATCH, 2);
			else if (index == kLowerArpRange)
				cycle(P_ARPRANGE, 3);
			return;
		}
		switch (index) {
			case L_LATCH:
				latch = !latch;
				if (!latch)
					releaseLatched();
				break;
			case L_HOLD: press(p6::B_HOLD); break;
			case L_CHORD: press(p6::B_CHORD); break;
			case L_UNISON: press(p6::B_UNISON); break;
			case L_POLY: press(p6::B_POLY); break;
			case L_ARP: press(p6::B_ARPEGGIO); break;
			case L_ARPMODE: cycle(P_ARPMODE, 3); break;
			default: cycle(P_FXMODE, 4); break;
		}
	}

	void sceneDown(int index, bool shift) {
		if (!shift) {
			// Calls the program, or stores after WRITE: either way something is
			// replaced, and Undo brings it back.
			if (program.writing) {
				undo.index = program.bank * 8 + index;
				undo.patch = program.store[undo.index];
				undo.stored = true;
				undo.armed = true;
				undo.serial++;
				undo.undone = false;
				std::snprintf(undo.what, sizeof(undo.what), "prog %c%d overwritten", 'A' + program.bank, 1 + index);
			}
			else {
				keepPanel();
				std::snprintf(undo.what, sizeof(undo.what), "prog %c%d called", 'A' + program.bank, 1 + index);
			}
			press(p6::B_PROGRAM + index);
		}
		else if (index < kSceneBanks) {
			// A bank button calls the program of that bank too (not in MANUAL).
			if (!program.manual && !program.writing) {
				keepPanel();
				std::snprintf(undo.what, sizeof(undo.what), "prog %c%d called", 'A' + index, 1 + program.number);
			}
			press(p6::B_BANK + index);
		}
		else if (index >= kSceneDivision)
			knob[P_ARPDIV] = static_cast<float>(index - kSceneDivision);
	}

	/// Any of the 32 programs in one move (the Browse list): what a bank button
	/// and then a program button do, with one Undo for the panel it replaces.
	/// Nothing is stored, even after WRITE.
	void callProgram(int n) {
		if (n < 0 || n >= p6::kPrograms)
			return;
		keepPanel();
		std::snprintf(undo.what, sizeof(undo.what), "prog %c%d called", 'A' + n / 8, 1 + n % 8);
		program.load(n);
		fromPatch(program.cur, knob);
	}
	/// The program the panel is on, -1 after MANUAL.
	int programIndex() const { return program.manual ? -1 : program.bank * 8 + program.number; }

	int division() const {
		int d = position(knob, P_ARPDIV);
		return d < DIV_8 ? DIV_8 : (d > DIV_32 ? DIV_32 : d);
	}

	/// "prog A1" to "prog D8", or "manual (A)" after MANUAL, with the bank chosen.
	void programName(char* buf, size_t size) const {
		if (program.manual)
			std::snprintf(buf, size, "manual (%c)", 'A' + program.bank);
		else
			std::snprintf(buf, size, "prog %c%d", 'A' + program.bank, 1 + program.number);
	}

	// --- clock --------------------------------------------------------------------
	/// One 24 ppqn tick of Push Core: a step of the arpeggiator when it is due.
	void onTick(int64_t tick, const Context& c) {
		if (!stepDue(tick, c.swing, division()))
			return;
		// A millisecond: long enough for the engine's Schmitt trigger at any
		// rate, far shorter than the shortest step.
		int samples = static_cast<int>(engine.sampleRate * 0.001f);
		pulse = samples < 1 ? 1 : samples;
	}

	void onTransportReset() {
		resetPulse = 2;  // the pattern starts over from its first note
		pulse = 0;
	}

	/// The TEMPO lamp: the assigner lights it on its internal clock only, as
	/// with a plug in TRIG IN. Under Core's clock it shows the steps instead.
	bool tempoLamp() const {
		return program.leds[p6::L_TEMPO] || (coreClock && engine.assigner.stepGate);
	}

	// --- front panel ------------------------------------------------------------
	/// The machine's front panel, read a few hundred times a second: its
	/// buttons are in `knob` (the momentary params), `dt` is the time since the
	/// last call. Returns true when the pass changed the params (a program was
	/// called): the module then moves them.
	bool panelPass(float dt) {
		p6::PanelIn in;
		panelFrom(knob, in);
		// The params are the sound: what the Push and the mouse did is in them.
		p6::Patch p;
		patchFrom(knob, p);
		program.cur = p;
		program.update(in, dt, engine.assigner);
		bool changed = !samePatch(program.cur, p);
		if (changed)
			fromPatch(program.cur, knob);

		// The keys of the panel play the voices of the pads.
		int mouse = panelMouseKey.load(std::memory_order_relaxed);
		uint64_t want = panelLatched.load(std::memory_order_relaxed) | (mouse >= 0 && mouse < kPanelKeys ? uint64_t(1) << mouse : 0);
		for (int i = 0; i < kPanelKeys; i++) {
			bool down = (want >> i) & 1;
			if (down == panelDown[i])
				continue;
			panelDown[i] = down;
			if (down)
				noteOn(kLowestKey + i);
			else
				noteOff(kLowestKey + i);
		}
		uint64_t shown = want;
		for (int i = 0; i < kPanelKeys; i++)
			if (engine.assigner.member(i))
				shown |= uint64_t(1) << i;
		shownKeys.store(shown, std::memory_order_relaxed);
		return changed;
	}

	/// The keys of the panel let go (a reset of the module).
	void releasePanelKeys() {
		panelMouseKey.store(-1, std::memory_order_relaxed);
		panelLatched.store(0, std::memory_order_relaxed);
	}

	/// The module was reset: the memory of origin, POLY, nothing held. The
	/// params go back to their defaults by themselves.
	void reset() {
		releasePanelKeys();
		program = p6::Program();
		program.load(0);
		engine.reset();
		forgetKeys();
		p6::Assigner& a = engine.assigner;
		a.mode = p6::POLY;
		a.hold = false;
		a.arp = false;
		a.chordSize = 1;
		for (int v = 0; v < p6::kVoices; v++)
			a.chord[v] = 0.f;
		latch = false;
		lastChord = theory::Chord();
		litRow = litCol = -1;
		bend = 0.f;
		pulse = resetPulse = 0;
	}

	/// The Push went to another instrument: the pads are released, what the
	/// latch (or HOLD) keeps stays.
	void releaseAll() {
		for (int row = 0; row < push::kPadRows; row++)
			for (int col = 0; col < push::kPadCols; col++)
				padRelease(row, col);
		bend = 0.f;
		stripTouched = stripWheel = false;
		guide.release();
	}

	// --- audio --------------------------------------------------------------------
	Out process(const In& in, const Context& c, bool voiceOn = true) {
		Out out;
		guide.advance(1.f / engine.sampleRate);
		if (!voiceOn) {
			pulse = resetPulse = 0;
			coreClock = false;
			return out;
		}
		p6::Patch p;
		p6::Controls ctl;
		patchFrom(knob, p);
		controlsFrom(knob, ctl);
		// The strip moves the wheel from where the panel holds it.
		ctl.bend = p6::clampf(bend + knob[P_BEND], -1.f, 1.f);
		// The three slide switches of the arpeggiator, as the replica's module
		// hands them to the assigner.
		p6::Assigner& a = engine.assigner;
		a.setLatch(knob[P_ARPLATCH] >= 0.5f);
		int range = position(knob, P_ARPRANGE), mode = position(knob, P_ARPMODE);
		a.range = range < 0 ? 0 : (range > 2 ? 2 : range);
		a.arpMode = mode < 0 ? 0 : (mode > 2 ? 2 : mode);

		p6::CvIn cv = in.cv;
		// Core's clock is a plug in ARPEGGIO TRIG IN; a real cable there wins.
		coreClock = c.running && !cv.trigPatched;
		if (coreClock) {
			cv.trigPatched = true;
			cv.trig = pulse > 0 ? 10.f : 0.f;
		}
		if (pulse > 0)
			pulse--;
		if (resetPulse > 0) {
			resetPulse--;
			cv.reset = 10.f;
		}
		// (2026-11-05, son) Core's "Analog character": the filters at twice the rate.
		engine.common.filter2x = core::analogOn();
		out.out = engine.process(p, ctl, cv);
		out.phones = engine.phones;
		return out;
	}

	// --- Push view ----------------------------------------------------------------
	void render(core::Canvas& cv, const Context& c) const {
		using push::PushColor;
		using push::Led;
		using push::ButtonColor;
		const p6::Assigner& a = engine.assigner;
		for (int row = 0; row < kKeyRows; row++)
			for (int col = 0; col < push::kPadCols; col++) {
				int degree = theory::floorMod(col + kRowDegrees * row, c.scale->size);
				int note = keyNote(row, col, c);
				if (note < 0) {  // off the 61 keys
					cv.setPad(row, col, PushColor::Off);
					continue;
				}
				bool on = a.member(note - kLowestKey);
				cv.setPad(row, col, on ? PushColor::White : degree == 0 ? kHue
				                  : theory::isThirdOrFifth(*c.scale, degree) ? push::dim(kHue) : PushColor::DarkGrey);
			}
		// Chords, coloured as in Chords: I IV V, the minor family, the diminished one.
		for (int row = kKeyRows; row < push::kPadRows; row++)
			for (int col = 0; col < push::kPadCols; col++) {
				int family = theory::degreeFamily(*c.scale, col);
				PushColor hue = family == 0 ? PushColor::Blue : family == 1 ? PushColor::Orchid : PushColor::Red;
				bool down = padDown[row * push::kPadCols + col];
				cv.setPad(row, col, down || (row == litRow && col == litCol && latch) ? PushColor::White
				                  : row == kKeyRows ? hue : push::dim(hue));
			}

		static const ButtonColor kThree[3] = {ButtonColor::Green, ButtonColor::Yellow, ButtonColor::Red};
		auto sw = [&](int i, bool on, ButtonColor color) { cv.setLower(i, on ? color : ButtonColor::Amber, on ? Led::Full : Led::Dim); };
		int fx = position(knob, P_FXMODE) & 3;
		if (c.shift) {
			for (int i = 0; i < push::kRowButtons; i++)
				cv.setLower(i, ButtonColor::Off, Led::Dim);
			sw(kLowerArpLatch, a.latch, ButtonColor::Green);
			cv.setLower(kLowerArpRange, kThree[a.range % 3], a.arp ? Led::Full : Led::Dim);
		}
		else {
			sw(L_LATCH, latch, ButtonColor::Green);
			sw(L_HOLD, a.hold, ButtonColor::Green);
			sw(L_CHORD, a.mode == p6::CHORD, ButtonColor::Yellow);
			sw(L_UNISON, a.mode == p6::UNISON, ButtonColor::Green);
			sw(L_POLY, a.mode == p6::POLY, ButtonColor::Green);
			sw(L_ARP, a.arp, ButtonColor::Green);
			// One position per press: green = up, yellow = down, red = up / down.
			cv.setLower(L_ARPMODE, kThree[a.arpMode % 3], a.arp ? Led::Full : Led::Dim);
			// Green = chorus, yellow = phase, red = ensemble.
			sw(L_FX, fx != 0, kThree[(fx + 2) % 3]);
		}
		if (c.shift) {
			for (int i = 0; i < push::kSceneButtons; i++) {
				bool on = i < kSceneBanks ? i == program.bank : i - kSceneDivision == division();
				if (i >= kSceneBanks && i < kSceneDivision)
					cv.setScene(i, ButtonColor::Off, Led::Dim);
				else
					cv.setScene(i, on ? (i < kSceneBanks ? ButtonColor::Green : ButtonColor::Yellow) : ButtonColor::Amber,
					            on ? Led::Full : Led::Dim);
			}
		}
		else {
			for (int i = 0; i < push::kSceneButtons; i++) {
				bool on = !program.manual && i == program.number;
				// After WRITE the next program button stores: the eight wait in red.
				if (program.writing)
					cv.setScene(i, ButtonColor::Red, on ? Led::Full : Led::Dim);
				else
					cv.setScene(i, on ? ButtonColor::Green : ButtonColor::Amber, on ? Led::Full : Led::Dim);
			}
		}
		machine::drawHeld(cv, push::Button::Shift, c.shift);
		machine::drawHeld(cv, push::Button::OctaveDown, octave < 0);
		machine::drawHeld(cv, push::Button::OctaveUp, octave > 0);
		cv.setButton(push::Button::Undo, undo.armed ? Led::Dim : Led::Off);

		char buf[40], name[16];
		static const char* const kModeNames[3] = {"poly", "unison", "chord"};
		static const char* const kArpModes[3] = {"up", "dn", "u/d"};
		static const char* const kArpRanges[3] = {"1", "2", "full"};
		cv.setBlock(0, 0, "Polysix");
		programName(name, sizeof(name));
		std::snprintf(buf, sizeof(buf), "%s%s", name, latch ? "  latch" : "");
		cv.setBlock(0, 1, buf);
		if (a.mode == p6::CHORD)
			std::snprintf(buf, sizeof(buf), "chord %d%s", a.chordSize, a.hold ? " hold" : "");
		else
			std::snprintf(buf, sizeof(buf), "%s%s", kModeNames[a.mode % 3], a.hold ? " hold" : "");
		cv.setBlock(0, 2, buf);
		if (a.arp)
			std::snprintf(buf, sizeof(buf), "arp %s %s %s", kArpModes[a.arpMode % 3], kArpRanges[a.range % 3],
			              c.running ? kDivisionNames[division()] : "free");
		else
			std::snprintf(buf, sizeof(buf), "arp off  oct %+d", octave);
		cv.setBlock(0, 3, buf);
		for (int i = 0; i < push::kEncoders; i++) {
			int id = kEncoderParam[i];
			cv.setColumn(1, i, id == P_KNOB + p6::K_FX_SPEED ? kFxNames[fx] : kEncoderLabels[i]);
			if (id == P_KNOB + p6::K_EG_INT)  // its own scale, -5 to +5
				std::snprintf(buf, sizeof(buf), "%+.1f", knob[id] * 10.f - 5.f);
			else
				std::snprintf(buf, sizeof(buf), "%.1f", knob[id] * 10.f);
			cv.setColumn(2, i, buf);
		}
		// WRITE is armed (on the panel): the next scene button does not call a
		// program, it replaces one. Say so, in words.
		if (program.writing)
			push::writeField(cv.lines[0] + 2 * push::kDisplayBlockWidth, "WRITE ARMED: a scene STORES there",
			                 2 * push::kDisplayBlockWidth);
		guide.apply(cv, c.shift, [&](core::Legend& l, bool shiftLayer) { legend(l, shiftLayer, c); });
	}

	/// The names of the buttons (Select held, Shift held: core/Guide.hpp).
	void legend(core::Legend& l, bool shiftLayer, const Context& c) const {
		static const char* const kArpModes[3] = {"up", "down", "up/down"};
		static const char* const kArpRanges[3] = {"1 oct", "2 oct", "full"};
		static const char* const kFx[4] = {"off", "chorus", "phase", "ensemble"};
		const p6::Assigner& a = engine.assigner;
		char name[9];
		if (shiftLayer) {
			l.setLower(kLowerArpLatch, "ARPLATCH", a.latch ? "on" : "off");
			l.setLower(kLowerArpRange, "ARPRANGE", kArpRanges[a.range % 3]);
			for (int i = 0; i < kSceneBanks; i++) {
				std::snprintf(name, sizeof(name), "BANK %c", 'A' + i);
				l.setScene(i, name, i == program.bank ? "on" : "");
			}
			for (int d = 0; d < 3; d++) {
				std::snprintf(name, sizeof(name), "ARP %s", kDivisionNames[d]);
				l.setScene(kSceneDivision + d, name, d == division() ? (c.running ? "on" : "(stop)") : "");
			}
			return;
		}
		l.setLower(L_LATCH, "LATCH", latch ? "on" : "off");
		l.setLower(L_HOLD, "HOLD", a.hold ? "on" : "off");
		l.setLower(L_CHORD, "CHORD", a.mode == p6::CHORD ? "on" : "off");
		l.setLower(L_UNISON, "UNISON", a.mode == p6::UNISON ? "on" : "off");
		l.setLower(L_POLY, "POLY", a.mode == p6::POLY ? "on" : "off");
		l.setLower(L_ARP, "ARP", a.arp ? "on" : "off");
		l.setLower(L_ARPMODE, "ARP MODE", kArpModes[a.arpMode % 3]);
		l.setLower(L_FX, "EFFECT", kFx[position(knob, P_FXMODE) & 3]);
		for (int i = 0; i < push::kSceneButtons; i++) {
			std::snprintf(name, sizeof(name), "%s %c%d", program.writing ? "STORE" : "PROG", 'A' + program.bank, 1 + i);
			l.setScene(i, name, !program.manual && i == program.number ? "on" : "");
		}
	}

	void status(char* buf, size_t size) const {
		static const char* const kModeNames[3] = {"poly", "unison", "chord"};
		const p6::Assigner& a = engine.assigner;
		char name[16];
		if (program.manual)
			std::snprintf(name, sizeof(name), "manual");
		else
			std::snprintf(name, sizeof(name), "%c%d", 'A' + program.bank, 1 + program.number);
		std::snprintf(buf, size, "%s  %s%s  %d voices%s", name, kModeNames[a.mode % 3], a.arp ? " arp" : "",
		              a.gatedVoices(), latch ? "  latch" : "");
	}
};


// --- the Device button: the pages of controls after the first one ---------------
// Plain data (core/Device.hpp): for each encoder of a page, the Rack param of
// the module it turns, a name of eight characters at most and how the value
// reads. The first page is the one above, as it always was.
namespace device {

using namespace core;
constexpr int kRackParams = P_COUNT;  // the module's params are this list (Polysix.cpp)
constexpr int K = P_KNOB;
constexpr const char* kOnOff = "OFF|ON";

// In the order of the panel: VCO and MG, VCF and VCA, EG and EFFECTS, then
// the arpeggiator and the output section.
constexpr DevicePage kPages[] = {
	{"VCO+MG", {
		{P_OCTAVE, "Octave", DEV_SWITCH, "16'|8'|4'"}, {P_WAVEFORM, "Wavefrm", DEV_SWITCH, "SAW|PW|PWM"},
		{K + p6::K_PW, "PW/PWM", DEV_DIAL, nullptr}, {K + p6::K_PWM_SPEED, "PWM Spd", DEV_DIAL, nullptr},
		{P_SUB, "Sub Osc", DEV_SWITCH, "OFF|1 OCT|2 OCT"}, {K + p6::K_MG_FREQ, "MG Freq", DEV_DIAL, nullptr},
		{K + p6::K_MG_DELAY, "MG Delay", DEV_DIAL, nullptr}, {K + p6::K_MG_LEVEL, "MG Level", DEV_DIAL, nullptr}}},
	{"VCF+VCA", {
		{K + p6::K_CUTOFF, "Cutoff", DEV_DIAL, nullptr}, {K + p6::K_RESONANCE, "Reso", DEV_DIAL, nullptr},
		{K + p6::K_EG_INT, "EG Int", DEV_BIPOLAR, nullptr}, {K + p6::K_KBD_TRACK, "Kbd Trk", DEV_DIAL, nullptr},
		{P_MOD, "MG Mod", DEV_SWITCH, "VCO|VCF|VCA"}, {P_VCAMODE, "VCAMode", DEV_SWITCH, "EG|GATE"},
		{P_ATTENUATOR, "Attenuat", DEV_SWITCH, "-10 dB|-8 dB|-6 dB|-4 dB|-2 dB|0 dB|+2 dB|+4 dB|+6 dB|+8 dB|+10 dB"},
		{P_VOLUME, "Volume", DEV_DIAL, nullptr}}},
	{"EG+FX", {
		{K + p6::K_ATTACK, "Attack", DEV_DIAL, nullptr}, {K + p6::K_DECAY, "Decay", DEV_DIAL, nullptr},
		{K + p6::K_SUSTAIN, "Sustain", DEV_DIAL, nullptr}, {K + p6::K_RELEASE, "Release", DEV_DIAL, nullptr},
		{P_FXMODE, "Effects", DEV_SWITCH, "OFF|CHORUS|PHASE|ENSEMBLE"}, {K + p6::K_FX_SPEED, "FX Spd", DEV_DIAL, nullptr},
		{P_BENDINT, "Bend Int", DEV_DIAL, nullptr}, {P_MGWHEEL, "MG Wheel", DEV_DIAL, nullptr}}},
	{"ARP+OUT", {
		{P_ARPSPEED, "Arp Spd", DEV_DIAL, nullptr}, {P_ARPRANGE, "ArpRng", DEV_SWITCH, "1 OCT|2 OCT|FULL"},
		{P_ARPMODE, "Arp Mode", DEV_SWITCH, "UP|DOWN|UP/DOWN"}, {P_ARPLATCH, "ArpLtch", DEV_SWITCH, kOnOff},
		{P_ARPDIV, "ArpClock", DEV_SWITCH, "1/8|1/16|1/32"}, {P_TUNE, "Tune", DEV_BIPOLAR, nullptr},
		{P_OUTPUT, "Output", DEV_SWITCH, "OFF|LOW|HIGH"}, {P_WRITEENABLE, "Write", DEV_SWITCH, "DISABLE|ENABLE"}}},
};
constexpr DeviceMap kMap = {kPages, sizeof(kPages) / sizeof(kPages[0])};

}  // namespace device

}  // namespace pushp6
