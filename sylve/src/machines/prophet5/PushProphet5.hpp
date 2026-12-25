#pragma once
// Push Prophet-5 — the Sequential Circuits Prophet-5 played from the Push:
// pads and chords first, its two wheels under the hand, its forty programs on
// the scene buttons, and a roll for the basses. Pure C++17, no Rack
// dependency: tests/test_prophet5.cpp drives it with the host compiler.
//
// The sound is the engine of the Prophet-5 replica ("Prophet 5"). Voice.hpp,
// Cpu.hpp, Synth.hpp and Panel.hpp in this folder are copies of
// "Desktop\machines vcv\PROPHET5\src\dsp\", unchanged, and must be kept in
// sync with it (see ../README.txt, `make machines-check`). prophet5::Engine
// runs whole: the five voices, the LFO and WHEEL-MOD, POLY-MOD, the glide and
// the microcomputer (prophet5::Cpu), which reads the panel through its DAC,
// assigns the five voices (the first key to voice 1, then the voice used the
// longest ago, a repeated note to its own voice), plays UNISON on the lowest
// key and tunes the ten oscillators. The PROGRAMMER is the replica's too
// (prophet5::Programmer): forty programs, RECORD, PRESET, BANK SELECT.
//
// The pads are keys of the cable. The machine has 61 keys, C2 to C7 with the
// FREQUENCY knobs where the factory sounds leave them, and the replica adds a
// polyphonic V/OCT and GATE of sixteen channels, each "one more key" for the
// microcomputer, at any pitch: its own factory basses are written for A1,
// under the lowest key, and played into those two jacks. So the surface holds
// the sixteen channels (`key`): a pad, or a note of a Push Chords next door,
// takes the lowest channel that is free and the microcomputer gives it a voice
// as it does for a key. A cable in the module's own GATE jack keeps the
// channels it has, voltage for voltage, as on the replica; the pads take the
// others. The keys of the front panel close the 61 contacts (`panelKeys`).
//
// The pads follow UNISON (row 0 = bottom):
//   UNISON off  rows 7-4 chords of the mood (column = degree I..VII then I
//               above, row = plain, wide, seventh, ninth from the bottom),
//               voice led from the previous chord (theory::buildChord /
//               voiceLead, as Chords, Juno and Polysix do); rows 3-0 a
//               polyphonic keyboard in the mood, laid out like Keys (pad =
//               degree col + 3 * row, roots lit), from the root in octave 3.
//               Five voices: a sixth note takes the voice used the longest ago.
//   UNISON on   the five voices are on one note, the lowest key held (the
//               machine's rule), with the glide: the 64 pads are one keyboard
//               in the mood, the bottom left pad being the root in octave 1,
//               where the factory basses were written.
//   lower row    latch | UNISON | RECORD | WHEEL-MOD to FREQ A | FREQ B | PW A |
//                PW B | FILTER: what the MOD wheel does
//     + Shift    PHASE RESET | SYNC | POLY-MOD to FREQ A | PW A | FILTER | LFO
//                sawtooth | triangle | square
//   scene        PROGRAM SELECT 1-8 of the bank shown: calls the program
//                (PRESET goes on), or stores the panel there after RECORD
//     + Shift    1-5 = bank 1-5 (the first digit of the display), 8 = TUNE
//     + Repeat   held: the rate of the roll, 1/4 to 1/32t (as on Keys)
//   encoders     Cutoff, Resonance, Envelope Amount, Filter Decay, Amp Attack,
//                Amp Release, POLY-MOD Osc B, LFO Frequency
//   touch strip  the PITCH wheel (springs back); Shift + strip = the MOD wheel,
//                which stays where the finger leaves it
//   pressure     the MOD wheel too, while a pad is pressed, over a third of its
//                travel (`kPressureWheel`)
//   Repeat       held: ROLL, the keys held are struck again on every step of
//                Push Core's clock, the gate half a step long. Let go with
//                Shift down, the roll stays on (Repeat again stops it).
//   Octave -/+   the pads by octaves
// No velocity: the instrument has none.
//
// The roll is the surface's: the Prophet-5 has no arpeggiator. It only opens
// and closes the gates the microcomputer reads, on the swung sixteenths of
// every instrument (machine::stepStarts); a key pressed between two steps
// waits for the next one (up to a tick late it is still in time), so the line
// stays on the grid. A cable keeps its own gates.
//
// The latch is the surface's, as in Juno and Polysix: what is kept is replaced
// by the next gesture. In UNISON the kept key is let go once the microcomputer
// has taken the new one (its 2 ms), so that the machine hears a legato: no new
// attack, and the glide from one note to the next.
//
// `knob` is the whole panel: the replica's Rack params, id for id
// (prophet5::ParamId); the module binds one Rack param to each entry. A
// program called from a scene button, or a factory preset from Browse
// (Presets.hpp, written from the replica's own preset files), moves the knobs
// and switches that make a sound and leaves the others: VOLUME, MASTER TUNE,
// the wheels. The panel draws the keys, the wheels and the two digits from what
// process() publishes (`shownKeys`, `shownBend`, `shownWheel`, `shownPlace`):
// atomics, the panel is drawn and clicked from the UI thread.
#include "../Machine.hpp"
#include "../../core/Device.hpp"
#include "../../core/Guide.hpp"
#include "../../core/NoteLink.hpp"
#include "Panel.hpp"
#include "Presets.hpp"

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace pushprophet5 {

using machine::Context;
namespace p5 = prophet5;

// The module's params are the replica's list, under its ids: nothing is added.
constexpr int P_COUNT = p5::PARAMS_LEN;
constexpr int kChannels = p5::kChannels;  // of the cable the microcomputer reads

inline bool isOn(const float* v, int id) {
	return v[id] > 0.5f;
}

// The eight encoders: the filter's three, the decay that plucks a bass and the
// two times that shape a pad (the attack and the release of the amplifier),
// then the two that set the machine moving: how much of oscillator B POLY-MOD
// sends (the depth of the factory pads' own movement) and the speed of the
// LFO the MOD wheel and the pressure bring in.
constexpr int kEncoderParam[push::kEncoders] = {
	p5::CUTOFF_PARAM, p5::RESONANCE_PARAM, p5::ENV_AMOUNT_PARAM, p5::FILTER_D_PARAM,
	p5::AMP_A_PARAM, p5::AMP_R_PARAM, p5::PMOD_OSCB_PARAM, p5::LFO_FREQ_PARAM,
};
constexpr const char* kEncoderLabels[push::kEncoders] = {"Cutoff", "Reso", "Env Amt", "F Decay", "A Attack", "A Rel", "PM OscB", "LFO Freq"};

// The lower row: the latch, then switches of the machine. Buttons 4 to 8 are
// the five destinations of WHEEL-MOD, in the order of the panel.
enum Lower { L_LATCH, L_UNISON, L_RECORD, L_WFREQA, L_WFREQB, L_WPWA, L_WPWB, L_WFILTER };
constexpr int kLowerParam[push::kRowButtons] = {
	-1, p5::UNISON_PARAM, p5::RECORD_PARAM, p5::WMOD_FREQ_A_PARAM,
	p5::WMOD_FREQ_B_PARAM, p5::WMOD_PW_A_PARAM, p5::WMOD_PW_B_PARAM, p5::WMOD_FILTER_PARAM,
};
constexpr const char* kLowerNames[push::kRowButtons] = {"LATCH", "UNISON", "RECORD", "W>FREQ A", "W>FREQ B", "W>PW A", "W>PW B", "W>FILTER"};
// With Shift: PHASE RESET first (what Rack added, for the rolling basses),
// SYNC, the three destinations of POLY-MOD and the three shapes of the LFO.
constexpr int kShiftParam[push::kRowButtons] = {
	p5::PHASE_RESET_PARAM, p5::SYNC_PARAM, p5::PMOD_FREQ_A_PARAM, p5::PMOD_PW_A_PARAM,
	p5::PMOD_FILTER_PARAM, p5::LFO_SAW_PARAM, p5::LFO_TRI_PARAM, p5::LFO_SQUARE_PARAM,
};
constexpr const char* kShiftNames[push::kRowButtons] = {"PH RESET", "SYNC", "P>FREQ A", "P>PW A", "P>FILTER", "LFO SAW", "LFO TRI", "LFO SQR"};
constexpr int kLowerPhaseReset = 0;  // Shift + button 1
// On the display for as long as RECORD is lit: the scene buttons do not call
// a program then, they replace one.
constexpr const char* kRecordArmed = "RECORD ARMED: a scene STORES there";
// Shift + scene: the five banks, and TUNE on the last button.
constexpr int kSceneTune = push::kSceneButtons - 1;

constexpr int kKeyRows = 4;         // UNISON off: rows 0-3 are the keyboard
constexpr int kRowDegrees = 3;      // degrees between two keyboard rows, as in Keys
constexpr int kChordNotes = theory::kMaxChordSize;
constexpr int kMaxOctave = 2;
// The octave of the bottom left pad, from C4: a bass in UNISON (the root in
// octave 1), the middle of the keyboard otherwise (octave 3, as on the Juno
// and the Polysix).
constexpr int kUnisonOctave = -3, kPolyOctave = -1;
// The first of the 61 keys: with the keyboard voltage of C2 (see Cpu.hpp,
// kKeyVoltsAtZero: the third C is the 0 V of the cable).
constexpr int kLowestKey = 60 - p5::kMiddleKey;
constexpr int kDefaultRate = 4;     // of the roll: a sixteenth (core::kRepeatRateTicks)
// How far the hardest pressure takes the MOD wheel. The wheel of the machine
// is deep (at its top the LFO bends the pitch half an octave each way) and a
// player only nudges it: a third of its travel is two semitones of vibrato
// each way, or two octaves of filter, and its first tenth does next to
// nothing, so that a pad held with a quarter of the pressure stays still.
// (est., TODO(verify) on the device.)
constexpr float kPressureWheel = 0.35f;
// The module opens with OSC A at 4 on the mixer, where the replica's blank
// panel has it at 10: right for one voice (5 V), but a chord then drives the
// output amplifier flat (11 V), "as on the machine". The mixer is the machine's
// own level control ("these MIXER knobs are also used to set overall volume of
// the patch"): at 4 a key is 1.7 V and a triad 5 V, where the factory presets
// are. VOLUME stays at 10, as they expect it.
constexpr float kOpeningMixA = 0.4f;
/// The panel as the module opens, and what a blank program holds.
inline float openingValue(int id) {
	return id == p5::MIX_A_PARAM ? kOpeningMixA : p5::kPanel[id].init;
}
constexpr push::PushColor kHue = push::PushColor::Lime;
// Chord rows, from row 4 up.
constexpr theory::ChordFlavor kFlavors[4] = {
	theory::ChordFlavor::Basic, theory::ChordFlavor::Wide, theory::ChordFlavor::Seventh, theory::ChordFlavor::Ninth,
};

/// True on the tick where a step of the roll starts; `rate` is its length in
/// ticks (core::kRepeatRateTicks). The law of the Virus B's roll: the
/// sixteenths are those of every instrument (machine::stepStarts: the off-beat
/// ones delayed by the global swing, up to half a step); a thirty-second is
/// each sixteenth and the middle of the way to the next one; the other values
/// (quarters, eighths, the triplets) are counted from the bar and never move.
inline bool rollDue(int64_t tick, float swing, int rate) {
	if (rate != machine::kTicksPerStep && rate != machine::kHalfStep)
		return tick % rate == 0;
	int64_t sixteenth = tick / machine::kTicksPerStep;
	int phase = static_cast<int>(tick % machine::kTicksPerStep);
	bool off = sixteenth % 2 == 1;
	int late = static_cast<int>(swing * machine::kHalfStep);
	int start = off ? late : 0;
	if (phase == start)
		return true;
	if (rate != machine::kHalfStep)
		return false;
	int next = machine::kTicksPerStep + (off ? 0 : late);
	return phase == (start + next) / 2;
}

struct In {
	// The rear panel as the replica's module reads it (Prophet5.cpp): the cable
	// in GATE and V/OCT (`keys.channels`, 0 = no cable), BEND and WHEEL, the
	// sequencer interface, the two control voltages, the footswitch. Its
	// `keys.keys` are not read: the 61 contacts are the surface's.
	p5::Inputs jacks;
	// A Push Chords next door (core/NoteLink.hpp), while it plays this synth.
	bool linked = false;
	core::NoteFrame link;
};

struct Surface {
	p5::Engine engine;
	p5::Programmer programmer;  // the forty programs, and the two digits of the display
	float sampleRate = 48000.f;  // the engine's, as it is built
	float knob[P_COUNT];

	// The cable the microcomputer reads: who holds each of its sixteen channels.
	enum Source : uint8_t { K_FREE, K_PAD, K_LINK };
	struct Key {
		uint8_t source = K_FREE;
		bool down = false;
		bool fresh = false;    // the microcomputer has not taken it yet (it waits 2 ms)
		bool owed = false;     // let go while fresh: kept until it is taken
		bool joined = false;   // rolling: it was down when the step started
		bool retrig = false;   // one sample low before it goes up (again)
		int id = 0;            // a pad key: its MIDI note; a note of Chords: its channel there
		float volts = 0.f;     // 1 V/oct, 0 V = C4
		uint32_t stamp = 0;    // when it went down
	};
	Key key[kChannels];
	uint32_t stamp = 0;
	int cable = 0;                // channels the cable in GATE has: they are its own
	bool linkDown[core::kLinkVoices] = {};

	// What each pad plays while it is down (MIDI notes, -1 = nothing).
	int8_t padNotes[push::kPadCount][kChordNotes];
	bool padDown[push::kPadCount] = {};
	uint8_t refs[128] = {};       // pads (or the latch) holding each note
	bool latchedNote[128] = {};   // kept by the latch
	bool leaving[128] = {};       // kept until now: let go once the next key is taken
	bool anyLeaving = false;
	int leaveWait = 0;            // samples until then
	bool latch = false;
	theory::Chord lastChord;      // for the voice leading
	int litRow = -1, litCol = -1; // the chord pad played last
	int octave = 0;

	// The two wheels: the strip on the PITCH wheel, the pressure on the MOD wheel.
	float bend = 0.f;             // the strip, -1..1, added to the wheel of the panel
	float pressure = 0.f;         // of the pad held, 0..1
	bool stripTouched = false, stripWheel = false;
	float stripRest;

	// The roll, on Core's clock.
	bool roll = false, repeatHeld = false;
	bool rolling = false;         // at the last sample: the roll is on and Core runs
	int rollRate = kDefaultRate;  // index in core::kRepeatRateTicks
	bool rollGate = false;        // the open half of a step
	int rollSince = 0;            // ticks since the step started

	// What the panel is on: a factory preset (Presets.hpp) or one of the forty
	// programs (bank * 8 + number), the one called or stored last; -1 = neither.
	int factory = -1;
	int program = -1;
	int tunePulse = 0;            // samples the TUNE switch is held from the Push

	// The front panel (UI thread on the other side).
	std::atomic<uint64_t> panelKeys{0};   // keys held with the mouse: bit 0 is C0
	std::atomic<uint64_t> shownKeys{0};   // keys down, pads and mouse together
	std::atomic<float> shownBend{0.f};    // -1..1, the PITCH wheel and the touch strip
	std::atomic<float> shownWheel{0.f};   // 0..1, the MOD wheel and the pressure
	std::atomic<int> shownPlace{0};       // the two digits of the display: bank * 8 + program

	// What Select and Shift show, and the two-second messages (core/Guide.hpp).
	core::Guide guide;

	// One level of undo: the knobs and switches of a sound as they were before a
	// program or a factory preset was called over them (the retouches a recall
	// discards), or the program a RECORD replaced. A second Undo puts the change
	// back.
	struct Undo {
		uint32_t serial = 0;  // one more each time something is kept (Instrument::undoStamp)
		bool armed = false, undone = false;
		bool stored = false;            // what is kept: a program of the memory, else the panel
		float knob[P_COUNT] = {};       // a recall: the panel (what makes a sound)
		int factory = -1, program = -1; // what the panel was on
		int bank = 0, number = 0;       // the two digits of the display
		float memory[P_COUNT] = {};     // a RECORD: the program that was there
		int slot = 0;
		char what[40] = {};
	} undo;
	void keepMarks() {
		undo.factory = factory;
		undo.program = program;
		undo.bank = programmer.bank;
		undo.number = programmer.program;
		undo.armed = true;
		undo.serial++;
		undo.undone = false;
	}
	void keepPanel() {
		for (int i = 0; i < P_COUNT; i++)
			undo.knob[i] = knob[i];
		undo.stored = false;
		keepMarks();
	}
	void keepProgram(int slot) {
		for (int i = 0; i < P_COUNT; i++)
			undo.memory[i] = programmer.memory[slot][i];
		undo.slot = slot;
		undo.stored = true;
		keepMarks();
	}
	void undoPress() {
		if (!undo.armed) {
			guide.say("UNDO: nothing to undo");
			return;
		}
		if (undo.stored) {
			for (int i = 0; i < P_COUNT; i++) {
				float now = programmer.memory[undo.slot][i];
				programmer.memory[undo.slot][i] = undo.memory[i];
				undo.memory[i] = now;
			}
		}
		else {
			// The knobs and switches a sound is made of: the others (VOLUME, the
			// wheels, the switches of the PROGRAMMER) are where the hand has them.
			for (int i = 0; i < P_COUNT; i++) {
				if (!p5::kPanel[i].preset)
					continue;
				float now = knob[i];
				knob[i] = undo.knob[i];
				undo.knob[i] = now;
			}
		}
		auto swap = [](int& a, int& b) {
			int t = a;
			a = b;
			b = t;
		};
		swap(factory, undo.factory);
		swap(program, undo.program);
		swap(programmer.bank, undo.bank);
		swap(programmer.program, undo.number);
		undo.undone = !undo.undone;
		guide.say("%s: %s", undo.undone ? "UNDO" : "REDO", undo.what);
	}

	Surface() {
		// The module opens blank, as the replica does, but for OSC A on the mixer.
		for (int i = 0; i < P_COUNT; i++)
			knob[i] = openingValue(i);
		clearPrograms();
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
	}

	// --- the panel -----------------------------------------------------------------
	bool unison() const { return isOn(knob, p5::UNISON_PARAM); }
	bool recordArmed() const { return isOn(knob, p5::RECORD_PARAM); }

	// --- the PROGRAMMER ---------------------------------------------------------------
	/// "23": bank 2, program 3, as the display of the machine shows a program.
	static void programName(int slot, char* buf, size_t size) {
		std::snprintf(buf, size, "%d%d", 1 + slot / p5::kProgramsPerBank, 1 + slot % p5::kProgramsPerBank);
	}
	/// Every program blank: the panel as the module opens.
	void clearPrograms() {
		programmer.clear();
		for (auto& p : programmer.memory)
			for (int id = 0; id < P_COUNT; id++)
				p[id] = openingValue(id);
	}
	/// A program that holds a sound: anything but the blank panel.
	bool programUsed(int slot) const {
		if (slot < 0 || slot >= p5::kBanks * p5::kProgramsPerBank)
			return false;
		for (int id = 0; id < P_COUNT; id++)
			if (p5::kPanel[id].preset && programmer.memory[slot][id] != openingValue(id))
				return true;
		return false;
	}

	/// The PROGRAMMER of the panel, at every sample and at every press from the
	/// Push: its switches are in `knob`, and the replica's own logic does what
	/// they ask (prophet5::Programmer::process). What a PROGRAM SELECT switch is
	/// about to replace is kept for Undo first. Returns true when the pass
	/// changed `knob` (a program recalled, RECORD back off): the module then
	/// moves the params.
	bool programPass() {
		int slot = -1;
		for (int n = 0; n < p5::kProgramsPerBank; n++)
			if (isOn(knob, p5::PROGRAM_PARAM + n) && !programmer.programWas[n])
				slot = programmer.bank * p5::kProgramsPerBank + n;
		bool stores = slot >= 0 && recordArmed();
		bool recalls = slot >= 0 && !stores && isOn(knob, p5::PRESET_PARAM);
		if (stores || recalls) {
			char name[8];
			programName(slot, name, sizeof(name));
			if (stores)
				keepProgram(slot);
			else
				keepPanel();
			std::snprintf(undo.what, sizeof(undo.what), stores ? "prog %s overwritten" : "prog %s called", name);
		}
		if (!programmer.process(knob))
			return false;
		if (stores || recalls) {
			// The panel is that program now.
			program = slot;
			factory = -1;
		}
		return true;
	}

	/// A scene button: PRESET and the PROGRAM SELECT switch of that number, in
	/// the bank shown. The program is called, or after RECORD the panel is
	/// stored there (and RECORD goes off), as on the machine.
	void pressProgram(int n) {
		if (n < 0 || n >= p5::kProgramsPerBank)
			return;
		bool stores = recordArmed();
		knob[p5::PRESET_PARAM] = 1.f;
		float was = knob[p5::PROGRAM_PARAM + n];
		knob[p5::PROGRAM_PARAM + n] = 1.f;
		programPass();
		// The switch does not stay (unless the mouse holds it on the panel).
		knob[p5::PROGRAM_PARAM + n] = was;
		if (was <= 0.5f)
			programPass();
		if (stores) {
			char name[8];
			programName(programmer.bank * p5::kProgramsPerBank + n, name, sizeof(name));
			guide.say("PROGRAM %s: stored", name);
		}
	}

	// --- the factory presets ------------------------------------------------------------
	/// A factory preset onto the panel (the Browse list, the module's menu), as
	/// Rack loads the replica's file: the params it names, the others stay
	/// (VOLUME, MASTER TUNE, the wheels, the switches of the PROGRAMMER, whose
	/// forty programs are left alone). Undo brings the panel back.
	void loadPreset(int n) {
		if (n < 0 || n >= kPresetCount)
			return;
		const Preset& sound = kPresets[n];
		keepPanel();
		std::snprintf(undo.what, sizeof(undo.what), "%s loaded", sound.name);
		for (int i = 0; i < sound.count; i++)
			if (sound.params[i].id >= 0 && sound.params[i].id < P_COUNT)
				knob[sound.params[i].id] = sound.params[i].value;
		factory = n;
		program = -1;
		guide.say("%s", sound.title);
	}
	/// The preset of that file name (the patch keeps the name, not the place).
	static int presetNamed(const char* file) {
		for (int i = 0; file && i < kPresetCount; i++)
			if (!std::strcmp(kPresets[i].file, file))
				return i;
		return -1;
	}
	/// What the panel is on: the short name of a factory preset, "prog 23", or
	/// "blank panel" when nothing was called.
	void soundName(char* buf, size_t size) const {
		if (factory >= 0 && factory < kPresetCount)
			std::snprintf(buf, size, "%s", kPresets[factory].name);
		else if (program >= 0) {
			char name[8];
			programName(program, name, sizeof(name));
			std::snprintf(buf, size, "prog %s", name);
		}
		else
			std::snprintf(buf, size, "blank panel");
	}

	// --- the keys of the cable -------------------------------------------------------
	int find(uint8_t source, int id) const {
		for (int k = 0; k < kChannels; k++)
			if (key[k].down && key[k].source == source && key[k].id == id)
				return k;
		return -1;
	}
	void release(int k) {
		Key& x = key[k];
		x.down = x.fresh = x.owed = x.joined = false;
		x.source = K_FREE;
	}
	/// The key at `k` loses its channel (it was taken, or the cable has it now).
	void drop(int k) {
		Key& x = key[k];
		if (x.source == K_PAD && x.id >= 0 && x.id < 128) {
			refs[x.id] = 0;
			latchedNote[x.id] = leaving[x.id] = false;
		}
		release(k);
	}
	void strike(uint8_t source, int id, float volts) {
		int k = find(source, id);
		if (k >= 0) {
			// This very key, struck again. Before the microcomputer took it (see
			// lift()): it is simply held. Under the latch in UNISON, where it was
			// kept for the legato: one sample low, and the note starts again.
			Key& x = key[k];
			x.owed = false;
			if (!x.fresh) {
				x.fresh = true;
				x.retrig = engine.cpu.slots[k].high;
				x.stamp = ++stamp;
			}
			return;
		}
		// The lowest channel that is free: the notes of a chord are taken in the
		// order of the keys, the lowest first.
		for (int i = cable; i < kChannels && k < 0; i++)
			if (!key[i].down)
				k = i;
		if (k < 0) {
			// None: the key held the longest goes.
			for (int i = cable; i < kChannels; i++)
				if (k < 0 || key[i].stamp < key[k].stamp)
					k = i;
			if (k < 0)
				return;  // a cable of sixteen channels leaves the pads none
			drop(k);
		}
		Key& x = key[k];
		x.source = source;
		x.id = id;
		x.down = x.fresh = true;
		x.owed = false;
		x.volts = volts;
		x.stamp = ++stamp;
		// The microcomputer still sees a key there (the one that had the channel
		// a moment ago): one sample low and the note is a new one, where a
		// voltage that moved under a held gate would slide.
		x.retrig = engine.cpu.slots[k].high;
		// Rolling: a key that comes within the first tick of a step is in time
		// for it (a hand a hair late, a chord of the module next door that
		// changes on the beat); later, it waits for the next step.
		x.joined = roll && rollGate && rollSince == 0;
	}
	void lift(uint8_t source, int id) {
		int k = find(source, id);
		if (k < 0)
			return;
		// Let go before the microcomputer has taken it (it waits 2 ms for the
		// voltage to settle, and a gate that falls meanwhile is no note): the key
		// stays down until it has, so that the shortest tap, or a note of a loop
		// that begins and ends on one tick, is heard.
		if (!rolling && key[k].fresh) {
			key[k].owed = true;
			return;
		}
		release(k);
	}
	int heldKeys() const {
		int n = 0;
		for (const Key& x : key)
			n += x.down && !x.owed;
		return n;
	}
	/// Voices the microcomputer holds a gate on.
	int gatedVoices() const {
		int n = 0;
		for (const p5::Cpu::Assigned& a : engine.cpu.voices)
			n += a.held;
		return n;
	}

	// --- notes of the pads -------------------------------------------------------------
	static float noteVolts(int note) { return static_cast<float>(note - 60) / 12.f; }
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
	void noteOff(int note) {
		if (note < 0 || note > 127 || refs[note] == 0)
			return;
		if (--refs[note] == 0)
			lift(K_PAD, note);
	}
	void releaseLatched() {
		for (int n = 0; n < 128; n++)
			if (latchedNote[n] || leaving[n]) {
				latchedNote[n] = leaving[n] = false;
				noteOff(n);
			}
		anyLeaving = false;
	}
	/// A new gesture under the latch in UNISON: what was kept goes, but only
	/// once the microcomputer has taken the new key beside it (process() lets
	/// it go), so that it plays the two as a legato.
	void leaveLatched() {
		for (int n = 0; n < 128; n++)
			if (latchedNote[n]) {
				latchedNote[n] = false;
				leaving[n] = true;
				anyLeaving = true;
			}
		// The gate is read at the next sample (the one after, on a channel that
		// was still up) and the key taken `delaySamples` later.
		leaveWait = engine.cpu.delaySamples + 2;
	}
	void letGo() {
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
		bool one = unison();
		if (!one && row >= kKeyRows)
			return -1;
		int note = theory::degreePitch(*c.scale, c.root, col + kRowDegrees * row, octave + (one ? kUnisonOctave : kPolyOctave)) + 60;
		return note >= 0 && note <= 127 ? note : -1;
	}

	void padPress(int row, int col, const Context& c) {
		int index = row * push::kPadCols + col;
		if (padDown[index])
			return;
		// Latched: a new gesture replaces what was kept. Five voices: a chord
		// gives them back before the next one asks for them; UNISON hears a legato.
		if (latch && !anyPadDown()) {
			if (unison())
				leaveLatched();
			else
				releaseLatched();
		}
		int8_t* notes = padNotes[index];
		for (int i = 0; i < kChordNotes; i++)
			notes[i] = -1;
		if (unison() || row < kKeyRows) {
			notes[0] = static_cast<int8_t>(keyNote(row, col, c));
		}
		else {
			theory::Chord chord = theory::buildChord(*c.scale, c.root, col, kFlavors[row - kKeyRows], octave);
			chord = theory::voiceLead(lastChord, chord);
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
				noteOff(note);
		}
		if (!anyPadDown())
			pressure = 0.f;
	}

	// --- events -------------------------------------------------------------------
	void onEvent(const push::PushEvent& e, const Context& c) {
		using T = push::PushEvent::Type;
		guide.onEvent(e, c.shift);
		switch (e.type) {
			case T::PadDown: padPress(e.row, e.col, c); break;
			case T::PadUp: padRelease(e.row, e.col); break;
			case T::PadPressure:
				if (padDown[e.row * push::kPadCols + e.col])
					pressure = e.value / 127.f;
				break;
			case T::ChannelPressure:
				if (anyPadDown())
					pressure = e.value / 127.f;
				break;
			case T::StripTouch:
				stripTouched = e.down;
				stripWheel = e.down && c.shift;
				if (!e.down)
					bend = 0.f;  // the PITCH wheel springs back under the strip; the MOD wheel stays
				break;
			case T::Strip:
				if (stripWheel)  // Shift + strip: the MOD wheel, from the bottom up
					knob[p5::MOD_WHEEL_PARAM] = e.strip < 0.f ? 0.f : (e.strip > 1.f ? 1.f : e.strip);
				else  // the PITCH wheel, around the rest position of the strip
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
				if (e.button == push::Button::Repeat) {
					// Held: the roll. Let go with Shift down: it stays. (A release
					// whose press went to another instrument is nobody's.)
					if (!e.down && !repeatHeld)
						break;
					if (e.down && !roll)
						clearRoll();
					repeatHeld = e.down;
					roll = e.down || c.shift;
				}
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

	void lowerDown(int index, bool shift) {
		if (index < 0 || index >= push::kRowButtons)
			return;
		if (shift) {
			knob[kShiftParam[index]] = isOn(knob, kShiftParam[index]) ? 0.f : 1.f;
			return;
		}
		if (index == L_LATCH) {
			latch = !latch;
			if (!latch)
				releaseLatched();
			return;
		}
		knob[kLowerParam[index]] = isOn(knob, kLowerParam[index]) ? 0.f : 1.f;
		if (index == L_RECORD && recordArmed())
			guide.say("%s", kRecordArmed);
	}

	void sceneDown(int index, bool shift) {
		if (repeatHeld) {  // the rate of the roll, as on Keys
			rollRate = index;
			return;
		}
		if (!shift) {
			pressProgram(index);
			return;
		}
		if (index < p5::kBanks)
			// BANK SELECT, without stepping through the others. As on the machine
			// the sound does not change until a program is selected.
			programmer.bank = index;
		else if (index == kSceneTune) {
			// The TUNE switch, held long enough for the microcomputer to see it
			// (it looks at the panel once per loop of its program).
			tunePulse = 2 * engine.cpu.loopSamples;
			guide.say("TUNE: the ten oscillators");
		}
	}

	// --- clock --------------------------------------------------------------------
	int rollTicks() const { return core::kRepeatRateTicks[rollRate < 0 ? 0 : (rollRate >= push::kSceneButtons ? push::kSceneButtons - 1 : rollRate)]; }
	void clearRoll() {
		rollGate = false;
		rollSince = 0;
		for (Key& x : key)
			x.joined = false;
	}
	/// A step starts: the keys held are struck. In UNISON the microcomputer
	/// plays the lowest of them, as it does for keys held together.
	void joinStep() {
		for (int k = 0; k < kChannels; k++) {
			Key& x = key[k];
			x.joined = x.down;
			if (x.joined && engine.cpu.slots[k].high)
				x.retrig = true;  // still up from the step before: struck again all the same
		}
	}
	/// One 24 ppqn tick of Push Core: a step of the roll when it is due, and the
	/// gate down half a step later.
	void onTick(int64_t tick, const Context& c) {
		if (!roll)
			return;
		int rate = rollTicks();
		if (rollDue(tick, c.swing, rate)) {
			rollGate = true;
			rollSince = 0;
			joinStep();
		}
		else if (rollGate && ++rollSince >= (rate / 2 < 1 ? 1 : rate / 2))
			rollGate = false;
	}

	void onTransportReset() { clearRoll(); }

	/// The keys of the panel let go (a reset of the module).
	void releasePanelKeys() { panelKeys.store(0, std::memory_order_relaxed); }

	/// The module was reset: silence, the forty programs blank, nothing held.
	/// The params go back to their defaults (the blank panel) by themselves.
	void reset() {
		releasePanelKeys();
		engine.reset();
		clearPrograms();
		for (Key& x : key)
			x = Key();
		for (int n = 0; n < 128; n++) {
			refs[n] = 0;
			latchedNote[n] = leaving[n] = false;
		}
		for (bool& d : padDown)
			d = false;
		for (bool& d : linkDown)
			d = false;
		anyLeaving = false;
		latch = false;
		lastChord = theory::Chord();
		litRow = litCol = -1;
		octave = 0;
		bend = pressure = 0.f;
		roll = repeatHeld = rolling = false;
		clearRoll();
		factory = program = -1;
		tunePulse = 0;
	}

	/// The Push went to another instrument: the pads are released, what the
	/// latch keeps stays, and so does a roll that was left on.
	void releaseAll() {
		for (int row = 0; row < push::kPadRows; row++)
			for (int col = 0; col < push::kPadCols; col++)
				padRelease(row, col);
		bend = pressure = 0.f;
		stripTouched = stripWheel = false;
		if (repeatHeld) {
			repeatHeld = false;
			roll = false;
		}
		guide.release();
	}

	// --- audio --------------------------------------------------------------------
	/// A Push Chords next door: its notes are keys beside the pads', a key per
	/// voice, followed under a held gate. UNISON has one note and takes the
	/// bass: the lowest note of the chord an octave down, as the BASS jack of
	/// Chords and the mono synths have it.
	void outside(const In& in) {
		bool one = unison();
		int channels = in.linked ? (in.link.channels > core::kLinkVoices ? core::kLinkVoices : in.link.channels) : 0;
		int low = -1;
		for (int ch = 0; ch < channels; ch++)
			if (in.link.gate[ch] >= 1.f && (low < 0 || in.link.pitch[ch] < in.link.pitch[low]))
				low = ch;
		for (int ch = 0; ch < core::kLinkVoices; ch++) {
			int from = one ? (ch == 0 ? low : -1) : (ch < channels && in.link.gate[ch] >= 1.f ? ch : -1);
			bool now = from >= 0;
			float volts = now ? in.link.pitch[from] - (one ? 1.f : 0.f) : 0.f;
			if (now && !linkDown[ch])
				strike(K_LINK, ch, volts);
			else if (!now && linkDown[ch])
				lift(K_LINK, ch);
			else if (now) {
				int k = find(K_LINK, ch);
				if (k >= 0)
					key[k].volts = volts;
			}
			linkDown[ch] = now;
		}
	}

	/// One sample. `voiceOn` false: AUDIO OUT is silent, the microcomputer goes
	/// on: SEQUENCER VOLTAGE OUT and TRIGGER OUT keep working.
	p5::Outputs process(const In& in, const Context& c, bool voiceOn = true) {
		guide.advance(1.f / sampleRate);
		p5::Controls ctl;
		p5::readPanel(knob, ctl);
		if (tunePulse > 0) {
			tunePulse--;
			ctl.tune = true;
		}
		rolling = roll && c.running;
		// The cable in GATE has its channels; a key of the surface that was on
		// one of them gives it up.
		int n = in.jacks.keys.channels;
		cable = n < 0 ? 0 : (n > kChannels ? kChannels : n);
		outside(in);

		p5::Inputs ei = in.jacks;
		uint64_t panel = panelKeys.load(std::memory_order_relaxed);
		uint64_t shown = panel;
		ei.keys.keys = panel;
		ei.keys.channels = kChannels;
		for (int k = 0; k < kChannels; k++) {
			Key& x = key[k];
			if (k < cable) {
				if (x.down) {
					// One sample low, so that the cable's note is a new one.
					drop(k);
					ei.keys.gate[k] = 0.f;
				}
				continue;  // the cable's own voltages, as the jacks give them
			}
			// Let go before it was taken: it goes once the microcomputer has it.
			if (x.owed && (rolling || !x.fresh))
				release(k);
			bool up = x.down && !x.retrig;
			// Rolling: up from the start of a step to its middle, for the keys
			// that were down when it started.
			if (up && rolling)
				up = x.joined && rollGate;
			x.retrig = false;
			ei.keys.gate[k] = up ? 10.f : 0.f;
			ei.keys.voct[k] = x.volts;
			if (x.down) {
				int at = static_cast<int>(std::lround(x.volts * 12.f)) + p5::kMiddleKey;
				if (at >= 0 && at < p5::kKeys)
					shown |= 1ull << at;
			}
		}
		// The strip moves the PITCH wheel from where the panel holds it, the
		// pressure the MOD wheel; the BEND and WHEEL jacks add, as on the replica.
		float wheel = kPressureWheel * pressure;
		ei.bend = in.jacks.bend + bend;
		ei.wheel = in.jacks.wheel + wheel;

		p5::Outputs out;
		engine.process(ctl, ei, out);
		for (int k = cable; k < kChannels; k++)
			if (key[k].fresh && ei.keys.gate[k] > 0.f && engine.cpu.slots[k].active)
				key[k].fresh = false;  // taken: a voice has it
		if (anyLeaving && --leaveWait <= 0)
			letGo();
		shownKeys.store(shown, std::memory_order_relaxed);
		shownBend.store(p5::clampf(ctl.pitchWheel + bend, -1.f, 1.f), std::memory_order_relaxed);
		shownWheel.store(p5::clampf(ctl.modWheel + wheel, 0.f, 1.f), std::memory_order_relaxed);
		shownPlace.store(programmer.bank * p5::kProgramsPerBank + programmer.program, std::memory_order_relaxed);
		if (!voiceOn)
			out.audio = 0.f;
		return out;
	}

	/// The note UNISON plays, when a pad holds it: -1 = none.
	int lowestPadNote() const {
		int note = -1;
		for (const Key& x : key)
			if (x.down && !x.owed && x.source == K_PAD && (note < 0 || x.id < note))
				note = x.id;
		return note;
	}

	// --- Push view ----------------------------------------------------------------
	void render(core::Canvas& cv, const Context& c) const {
		using push::PushColor;
		using push::Led;
		using push::ButtonColor;
		bool one = unison();
		bool held[128] = {};
		for (const Key& x : key)
			if (x.down && !x.owed && x.source == K_PAD)
				held[x.id] = true;
		int sounding = one ? lowestPadNote() : -1;
		int rows = one ? push::kPadRows : kKeyRows;
		for (int row = 0; row < rows; row++)
			for (int col = 0; col < push::kPadCols; col++) {
				int degree = theory::floorMod(col + kRowDegrees * row, c.scale->size);
				int note = keyNote(row, col, c);
				PushColor pc = note < 0 ? PushColor::Off
				             : note == sounding || (!one && held[note]) ? PushColor::White  // the note that sounds
				             : held[note] ? PushColor::Grey                                 // held above it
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

		auto sw = [&](int i, bool on, ButtonColor color) { cv.setLower(i, on ? color : ButtonColor::Amber, on ? Led::Full : Led::Dim); };
		if (c.shift) {
			for (int i = 0; i < push::kRowButtons; i++)
				sw(i, isOn(knob, kShiftParam[i]), ButtonColor::Green);
		}
		else {
			sw(L_LATCH, latch, ButtonColor::Green);
			sw(L_UNISON, one, ButtonColor::Yellow);
			sw(L_RECORD, recordArmed(), ButtonColor::Red);
			for (int i = L_WFREQA; i < push::kRowButtons; i++)
				sw(i, isOn(knob, kLowerParam[i]), ButtonColor::Green);
		}
		for (int i = 0; i < push::kSceneButtons; i++) {
			if (repeatHeld) {  // the eight rates of the roll
				cv.setScene(i, i == rollRate ? ButtonColor::Green : ButtonColor::Amber, i == rollRate ? Led::Full : Led::Dim);
				continue;
			}
			if (c.shift) {  // the five banks, and TUNE
				if (i < p5::kBanks)
					cv.setScene(i, i == programmer.bank ? ButtonColor::Green : ButtonColor::Amber, i == programmer.bank ? Led::Full : Led::Dim);
				else
					cv.setScene(i, i == kSceneTune ? ButtonColor::Amber : ButtonColor::Off, Led::Dim);
				continue;
			}
			int slot = programmer.bank * p5::kProgramsPerBank + i;
			bool on = slot == program;
			// After RECORD the next program button stores: the eight wait in red.
			if (recordArmed())
				cv.setScene(i, ButtonColor::Red, on ? Led::Full : Led::Dim);
			else if (on)
				cv.setScene(i, ButtonColor::Green, Led::Full);
			else if (programUsed(slot))
				cv.setScene(i, ButtonColor::Amber, Led::Dim);
			else  // blank: it calls the blank panel all the same
				cv.setScene(i, ButtonColor::Off, Led::Dim);
		}
		machine::drawHeld(cv, push::Button::Shift, c.shift);
		machine::drawHeld(cv, push::Button::OctaveDown, octave < 0);
		machine::drawHeld(cv, push::Button::OctaveUp, octave > 0);
		machine::drawHeld(cv, push::Button::Repeat, roll);
		cv.setButton(push::Button::Undo, undo.armed ? Led::Dim : Led::Off);

		char buf[40], name[16];
		cv.setBlock(0, 0, "Prophet-5");
		soundName(name, sizeof(name));
		std::snprintf(buf, sizeof(buf), "%s  b%d", name, 1 + programmer.bank);
		cv.setBlock(0, 1, buf);
		if (sounding >= 0)
			std::snprintf(buf, sizeof(buf), "unison %s%d%s", theory::noteName(sounding), sounding / 12 - 1, latch ? " latch" : "");
		else
			std::snprintf(buf, sizeof(buf), "%s%s", one ? "unison" : "poly", latch ? " latch" : "");
		cv.setBlock(0, 2, buf);
		if (roll)
			std::snprintf(buf, sizeof(buf), "oct %+d roll %s", octave, core::kRepeatRateNames[rollRate & 7]);
		else
			std::snprintf(buf, sizeof(buf), "oct %+d%s", octave, isOn(knob, p5::PHASE_RESET_PARAM) ? "  ph reset" : "");
		cv.setBlock(0, 3, buf);
		// The values are what the circuit makes of each position: hertz and
		// seconds where the knob is a frequency or a time, else its dial, 0 to 10.
		for (int i = 0; i < push::kEncoders; i++) {
			int id = kEncoderParam[i];
			float v = knob[id];
			cv.setColumn(1, i, kEncoderLabels[i]);
			if (id == p5::CUTOFF_PARAM) {
				float hz = p5::cutoffKnobHz(v);
				std::snprintf(buf, sizeof(buf), hz < 1000.f ? "%.0f Hz" : "%.1f k", hz < 1000.f ? hz : hz / 1000.f);
			}
			else if (id == p5::LFO_FREQ_PARAM) {
				float hz = p5::lfoKnobHz(v);
				std::snprintf(buf, sizeof(buf), hz < 1.f ? "%.2f Hz" : "%.1f Hz", hz);
			}
			else if (id == p5::FILTER_D_PARAM || id == p5::AMP_R_PARAM || id == p5::AMP_A_PARAM) {
				// The length of an attack; the time constant of a decay or a release.
				float s = id == p5::AMP_A_PARAM ? p5::attackKnobSeconds(v) : p5::envKnobTau(v);
				std::snprintf(buf, sizeof(buf), s < 0.01f ? "%.1f ms" : s < 1.f ? "%.0f ms" : "%.1f s", s < 1.f ? s * 1000.f : s);
			}
			else
				std::snprintf(buf, sizeof(buf), "%.1f", v * 10.f);
			cv.setColumn(2, i, buf);
		}
		// RECORD is armed: the next scene button does not call a program, it
		// replaces one. Say so, in words.
		if (recordArmed())
			push::writeField(cv.lines[0] + 2 * push::kDisplayBlockWidth, kRecordArmed, 2 * push::kDisplayBlockWidth);
		guide.apply(cv, c.shift, [&](core::Legend& l, bool shiftLayer) { legend(l, shiftLayer, c); });
	}

	/// The names of the buttons (Select held, Shift held: core/Guide.hpp).
	void legend(core::Legend& l, bool shiftLayer, const Context&) const {
		auto onOff = [&](int id) { return isOn(knob, id) ? "on" : "off"; };
		char name[9], place[8];
		if (shiftLayer) {
			for (int i = 0; i < push::kRowButtons; i++)
				l.setLower(i, kShiftNames[i], onOff(kShiftParam[i]));
		}
		else {
			l.setLower(L_LATCH, kLowerNames[L_LATCH], latch ? "on" : "off");
			l.setLower(L_UNISON, kLowerNames[L_UNISON], onOff(p5::UNISON_PARAM));
			l.setLower(L_RECORD, kLowerNames[L_RECORD], recordArmed() ? "armed" : "off");
			for (int i = L_WFREQA; i < push::kRowButtons; i++)
				l.setLower(i, kLowerNames[i], onOff(kLowerParam[i]));
		}
		for (int i = 0; i < push::kSceneButtons; i++) {
			if (repeatHeld)
				l.setScene(i, "ROLL", core::kRepeatRateNames[i]);
			else if (!shiftLayer) {
				int slot = programmer.bank * p5::kProgramsPerBank + i;
				programName(slot, place, sizeof(place));
				std::snprintf(name, sizeof(name), "%s %s", recordArmed() ? "STORE" : "PROG", place);
				l.setScene(i, name, slot == program ? "on" : programUsed(slot) ? "" : "blank");
			}
			else if (i < p5::kBanks) {
				std::snprintf(name, sizeof(name), "BANK %d", 1 + i);
				l.setScene(i, name, i == programmer.bank ? "on" : "");
			}
			else if (i == kSceneTune)
				l.setScene(i, "TUNE");
		}
	}

	void status(char* buf, size_t size) const {
		char name[16];
		soundName(name, sizeof(name));
		std::snprintf(buf, size, "%s  %s  %d voices%s%s", name, unison() ? "unison" : "poly", gatedVoices(),
		              latch ? "  latch" : "", roll ? "  roll" : "");
	}
};


// --- the Device button: the pages of controls after the first one ---------------
// Plain data (core/Device.hpp): for each encoder of a page, the Rack param of
// the module it turns, a name of eight characters at most and how the value
// reads. The first page is the one above. The others are the replica's own
// pages of eight (the order of its params, prophet5::ParamId): oscillator A
// and the mixer, oscillator B, the filter, the amplifier, the sources of the
// two modulations, their destinations, the master section.
namespace device {

using namespace core;
constexpr int kRackParams = P_COUNT;  // the module's params are this list (Prophet5.cpp)
constexpr const char* kOnOff = "OFF|ON";

// A knob reads 0.0 to 10.0 over its travel, as its dial does; a switch names
// its positions; the two FREQUENCY knobs are semitones and move one per turn.
// What is on no page is momentary and has its button: TUNE (Shift + scene 8),
// BANK SELECT (Shift + scene 1-5) and the eight PROGRAM SELECT (the scene
// buttons), the last eight ids.
constexpr DevicePage kPages[] = {
	{"OSC A+MIX", {
		{p5::FREQ_A_PARAM, "Freq A", DEV_NUMBER, nullptr}, {p5::SAW_A_PARAM, "Saw A", DEV_SWITCH, kOnOff},
		{p5::PULSE_A_PARAM, "Pulse A", DEV_SWITCH, kOnOff}, {p5::PW_A_PARAM, "PW A", DEV_DIAL, nullptr},
		{p5::SYNC_PARAM, "Sync", DEV_SWITCH, kOnOff}, {p5::MIX_A_PARAM, "Mix A", DEV_DIAL, nullptr},
		{p5::MIX_B_PARAM, "Mix B", DEV_DIAL, nullptr}, {p5::MIX_NOISE_PARAM, "Noise", DEV_DIAL, nullptr}}},
	{"OSC B", {
		{p5::FREQ_B_PARAM, "Freq B", DEV_NUMBER, nullptr}, {p5::FINE_B_PARAM, "Fine", DEV_DIAL, nullptr},
		{p5::SAW_B_PARAM, "Saw B", DEV_SWITCH, kOnOff}, {p5::TRI_B_PARAM, "Tri B", DEV_SWITCH, kOnOff},
		{p5::PULSE_B_PARAM, "Pulse B", DEV_SWITCH, kOnOff}, {p5::PW_B_PARAM, "PW B", DEV_DIAL, nullptr},
		{p5::LO_FREQ_PARAM, "Lo Freq", DEV_SWITCH, "NORMAL|LO FREQ"}, {p5::KBD_B_PARAM, "Kbd B", DEV_SWITCH, "OFF|KBD"}}},
	{"FILTER", {
		{p5::CUTOFF_PARAM, "Cutoff", DEV_DIAL, nullptr}, {p5::RESONANCE_PARAM, "Reso", DEV_DIAL, nullptr},
		{p5::ENV_AMOUNT_PARAM, "Env Amt", DEV_DIAL, nullptr}, {p5::FILTER_KBD_PARAM, "Kbd", DEV_SWITCH, "OFF|KBD"},
		{p5::FILTER_A_PARAM, "Attack", DEV_DIAL, nullptr}, {p5::FILTER_D_PARAM, "Decay", DEV_DIAL, nullptr},
		{p5::FILTER_S_PARAM, "Sustain", DEV_DIAL, nullptr}, {p5::FILTER_R_PARAM, "Release", DEV_DIAL, nullptr}}},
	{"AMPLIFIER", {
		{p5::AMP_A_PARAM, "Attack", DEV_DIAL, nullptr}, {p5::AMP_D_PARAM, "Decay", DEV_DIAL, nullptr},
		{p5::AMP_S_PARAM, "Sustain", DEV_DIAL, nullptr}, {p5::AMP_R_PARAM, "Release", DEV_DIAL, nullptr},
		{p5::RELEASE_PARAM, "Rel Sw", DEV_SWITCH, kOnOff}, {p5::UNISON_PARAM, "Unison", DEV_SWITCH, kOnOff},
		{p5::GLIDE_PARAM, "Glide", DEV_DIAL, nullptr}, {p5::VOLUME_PARAM, "Volume", DEV_DIAL, nullptr}}},
	{"MOD SOURCE", {
		{p5::LFO_FREQ_PARAM, "LFO Freq", DEV_DIAL, nullptr}, {p5::LFO_SAW_PARAM, "LFO Saw", DEV_SWITCH, kOnOff},
		{p5::LFO_TRI_PARAM, "LFO Tri", DEV_SWITCH, kOnOff}, {p5::LFO_SQUARE_PARAM, "LFO Sqr", DEV_SWITCH, kOnOff},
		{p5::WMOD_MIX_PARAM, "Src Mix", DEV_DIAL, nullptr}, {p5::MOD_WHEEL_PARAM, "ModWhl", DEV_DIAL, nullptr},
		{p5::PMOD_ENV_PARAM, "PM FEnv", DEV_DIAL, nullptr}, {p5::PMOD_OSCB_PARAM, "PM OscB", DEV_DIAL, nullptr}}},
	{"MOD DEST", {
		{p5::WMOD_FREQ_A_PARAM, "W>Freq A", DEV_SWITCH, kOnOff}, {p5::WMOD_FREQ_B_PARAM, "W>FrqB", DEV_SWITCH, kOnOff},
		{p5::WMOD_PW_A_PARAM, "W>PW A", DEV_SWITCH, kOnOff}, {p5::WMOD_PW_B_PARAM, "W>PW B", DEV_SWITCH, kOnOff},
		{p5::WMOD_FILTER_PARAM, "W>Filter", DEV_SWITCH, kOnOff}, {p5::PMOD_FREQ_A_PARAM, "P>FrqA", DEV_SWITCH, kOnOff},
		{p5::PMOD_PW_A_PARAM, "P>PW A", DEV_SWITCH, kOnOff}, {p5::PMOD_FILTER_PARAM, "P>Filter", DEV_SWITCH, kOnOff}}},
	{"MASTER", {
		{p5::PITCH_WHEEL_PARAM, "PitchWhl", DEV_BIPOLAR, nullptr}, {p5::MASTER_TUNE_PARAM, "MstTune", DEV_DIAL, nullptr},
		{p5::PHASE_RESET_PARAM, "PhaseRst", DEV_SWITCH, kOnOff}, {p5::A440_PARAM, "A-440", DEV_SWITCH, kOnOff},
		kDeviceNone,
		{p5::PRESET_PARAM, "Preset", DEV_SWITCH, "MANUAL|PRESET"}, {p5::RECORD_PARAM, "Record", DEV_SWITCH, "OFF|RECORD"},
		kDeviceNone}},
};
constexpr DeviceMap kMap = {kPages, sizeof(kPages) / sizeof(kPages[0])};

}  // namespace device

}  // namespace pushprophet5
