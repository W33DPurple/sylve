#pragma once
// Push Wave — the PPG Wave 2.2 played from the Push: slow courses through a
// wavetable, pads, strange textures, and a bass that rolls. Pure C++17, no Rack
// dependency: tests/test_ppgwave.cpp drives it with the host compiler.
//
// The sound is the engine of the Wave 2.2 replica. Waves.hpp, Patch.hpp,
// Voice.hpp, Wave22.hpp, Panel.hpp and Display.hpp in this folder are copies of
// "Desktop\machines vcv\PPGWAVE\src\dsp\", unchanged, and must be kept in sync
// with it (see ../README.txt, `make machines-check`). presets.hpp is its
// tools/presets.hpp, the twelve factory presets, and Layout.hpp its
// src/Layout.hpp, unchanged too (dsp/Panel.hpp only sends those two to the
// engine one folder up). wave22::Engine runs whole: eight voices of two
// oscillators that read the wave memory at 195 kHz, the filter and the
// amplifier of the voice board, the control program, the LFO, and the machine's
// own way of giving voices to a key (the next one that no key holds, in turn).
//
// The replica has no keyboard: its notes are the channels of the polyphonic
// cable in its GATE jack. Here the surface is that cable (`key`): as many keys
// as the eight voices can render in the keyboard mode chosen (KEYB 0: eight, 1:
// four of two voices, 2: two of four, 3: one of eight), so that a key always
// gets all its voices; one more key takes the place of the oldest. The pads,
// the cable in the module's own GATE jack and a Push Chords next door all press
// those keys.
//
// One view, split like the Juno-106 and the DX7 (row 0 = bottom):
//   rows 7-4  chords of the mood: column = degree I..VII then I above, row =
//             flavour (plain, wide, seventh, ninth, from the bottom), voice
//             led from the previous chord (theory::buildChord / voiceLead).
//             A chord has as many notes as there are keys, from its root up:
//             in KEYB 3 a chord pad is its root, a bass line under the harmony
//   rows 3-0  a keyboard in the mood, laid out like Keys (pad = degree col +
//             3 * row, roots lit)
//   velocity     of the pad: the VELO voltage of the note (it acts once VF or VL
//                is on); Accent = every pad at full velocity
//   pressure     the TOUCH sensor of the keyboard (the hardest pad): it moves
//                the wave with TW on, the filter with TF, the loudness with TL,
//                the depth of the modulation with TM
//   lower row    latch | KEYB mode | PHASE RESET | SW sub-oscillator | UW upper
//                table | TW touch > waves | MW LFO > waves | VL velocity >
//                loudness
//     + Shift    MO | MS | ML | TM | TL | TF | MF | VF: the other switches of the
//                DIGITAL and TUNING displays one flips while playing
//   scene        the first eight sounds of the Browse list (Shift: 9-16): the
//                twelve factory presets, then programs 00-03
//     + Repeat   held: the rate of the roll, 1/4 to 1/32t (as on Keys)
//   encoders     WAVES-OSC, ENV 1 > WAVES, WAVETABLE | VCF CUTOFF, EMPHASIS,
//                ENV 1 > VCF | ATTACK 1, DECAY 1 (the times of that envelope)
//   touch strip  the bender (springs back): BD says what it bends, the pitch
//                at first; Shift + strip = the modulation wheel (it stays)
//   Repeat       held: ROLL, the keys held are struck again on every step of
//                Push Core's clock, the gate half a step long. Let go with
//                Shift down, the roll stays on (Repeat again stops it).
//   Duplicate    keeps the panel in the first empty program of the hundred
//                (Shift: over the program called last)
//   Octave -/+   keyboard and chords by octaves
//
// The roll is the surface's: the engine has no arpeggio (the machine's is not
// in the replica). It only opens and closes the gates the engine reads, on the
// swung sixteenths of every instrument (machine::stepStarts); a key pressed
// between two steps waits for the next one. A cable keeps its own gates.
//
// `knob` is the panel: the replica's 58 values, id for id (wave22::kParams);
// the module binds one Rack param to each, and the 22 keys of the digital
// panel after them. That panel is the replica's own logic, wave22::Display, run
// by panelPass() with the surface as its host (wave22::DisplayHost): so a
// number typed on the keypad of the façade, PROG nn and DTF 9 go the same way
// as an encoder, a sound called from Browse and the Duplicate button. The two
// lines of the display and its cursor are atomics: the façade draws them from
// the UI thread.
#include "../Machine.hpp"
#include "../TwinLevel.hpp"
#include "../../core/Device.hpp"
#include "../../core/Guide.hpp"
#include "../../core/Analog.hpp"
#include "../../core/NoteLink.hpp"
#include "Display.hpp"
#include "presets.hpp"
#include "GenPPG.hpp"  // (lot 0812D repliques) GEN / MUTATE of the sound

#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace pushwave {

using machine::Context;

// The values of the panel are the replica's list (wave22::kParams), in its
// order; the module has the 22 keys of the digital panel after them.
constexpr int kPanelParams = wave22::P_COUNT;

constexpr int kEncoderParam[push::kEncoders] = {
	wave22::P_WAVES_OSC, wave22::P_ENV1_WAVES, wave22::P_WAVETABLE, wave22::P_CUTOFF,
	wave22::P_EMPHASIS, wave22::P_ENV1_VCF, wave22::P_A1, wave22::P_D1,
};
constexpr const char* kEncoderLabels[push::kEncoders] = {"WavesOsc", "Env>Wav", "Wavetabl", "Cutoff", "Emphasis", "Env>VCF", "Attack 1", "Decay 1"};
enum Lower { L_LATCH, L_KEYB, L_PHASE, L_SUB, L_UPPER, L_TW, L_MW, L_VL };
// With Shift: the other switches, each a parameter of the panel.
constexpr int kShiftParam[push::kRowButtons] = {
	wave22::P_MO, wave22::P_MS, wave22::P_ML, wave22::P_TM, wave22::P_TL, wave22::P_TF, wave22::P_MF, wave22::P_VF,
};
constexpr const char* kShiftNames[push::kRowButtons] = {"MOD>OSC", "MOD>SUB", "MOD>LOUD", "TCH>MOD", "TCH>LOUD", "TCH>VCF", "MOD>VCF", "VEL>VCF"};

// Where MASTER VOLUME is in a new module. The replica opens at 44 (7 on the
// dial), where one oscillator is +/-5 V: a triad of the blank panel (three
// sawteeth, the filter open) then peaks at 16 V, beyond the +/-12 V the module
// (like the replica's) clips at, and three times what the other machines hand
// to Push Core's mixer. At 26 it is 9 dB lower (the law of the knob is a
// square): 5.6 V for that triad, 2.2 V for one note. The knob is the replica's:
// at 44 the level is the replica's. A factory preset sets its own (24 to 54).
constexpr float kOpeningMaster = 26.f;

constexpr int kKeyRows = 4;         // rows 0-3: the keyboard
constexpr int kRowDegrees = 3;      // degrees between two keyboard rows, as in Keys
constexpr int kChordNotes = theory::kMaxChordSize;
constexpr int kMaxOctave = 3;
constexpr int kDefaultRate = 4;     // of the roll: a sixteenth (core::kRepeatRateTicks)
constexpr int kSceneSounds = 2 * push::kSceneButtons;  // the scene buttons reach the first sixteen of the list
constexpr int kNameLen = push::kDisplayColumnWidth;    // a name under a button of the display
constexpr int kPresetRoom = 16;     // factory presets the list has room for
constexpr int kPrograms = wave22::Memory::kPrograms;
constexpr push::PushColor kHue = push::PushColor::Ocean;  // the blue of its panel
// Chord rows, from row 4 up.
constexpr theory::ChordFlavor kFlavors[4] = {
	theory::ChordFlavor::Basic, theory::ChordFlavor::Wide, theory::ChordFlavor::Seventh, theory::ChordFlavor::Ninth,
};
constexpr const char* kKeybNames[4] = {"POLY 8x1", "QUAD 4x2", "DUO 2x4", "MONO 1x8"};  // as the panel prints them
constexpr const char* kSubNames[4] = {"parallel", "fixed", "env 3", "off"};              // SW [OM p.29]
// The seventeen tables in the eight characters of a display column, with their
// number: the positions of the WAVETABLE switch (the Device page, the value
// under encoder 3, the name of a stored program in the Browse list). The whole
// names are wave22::kTableNames.
constexpr const char* kTableSteps =
	"0 Reso|1 SinSaw|2 Drawbr|3 Vowels|4 Choir|5 Bell|6 Glass|7 PulseW|8 Sync|9 Hollow"
	"|10Phaser|11Altern|12SubBas|13 Grit|14Ladder|15 Wild|16 User";

/// True on the tick where a step of the roll starts; `rate` is its length in
/// ticks (core::kRepeatRateTicks). The sixteenths are those of every
/// instrument (machine::stepStarts: the off-beat ones delayed by the global
/// swing, up to half a step); a thirty-second is each sixteenth and the middle
/// of the way to the next one. The other values (quarters, eighths, the
/// triplets) are counted from the bar and never move. (As the Virus B.)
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

/// A preset name in the eight characters of a display column: as it is when it
/// fits, then without its spaces, then cut: four letters of the first word,
/// every later word of one or two characters whole (the number of a bass), the
/// first letter of the last word, and the second word in what is left
/// ("Rolling Bass 1" = RollBas1, "Rolling Bass 2 Dark" = RollBa2D, "Slow Sweep
/// Pad" = SlowSweP).
inline void shortName(const char* name, char* out) {
	constexpr int kRoom = kNameLen;
	constexpr int kWords = 6;
	const char* word[kWords] = {};
	int size[kWords] = {};
	int words = 0, letters = 0;
	for (const char* p = name; *p && words < kWords;) {
		while (*p == ' ')
			p++;
		if (!*p)
			break;
		word[words] = p;
		while (*p && *p != ' ') {
			p++;
			size[words]++;
		}
		letters += size[words++];
	}
	int n = 0;
	auto put = [&](int w, int count) {
		for (int i = 0; i < count && i < size[w] && n < kRoom; i++)
			out[n++] = word[w][i];
	};
	if (static_cast<int>(std::strlen(name)) <= kRoom) {
		for (const char* p = name; *p; p++)
			out[n++] = *p;
	}
	else if (letters <= kRoom || words < 2) {
		for (int w = 0; w < words; w++)
			put(w, size[w]);
	}
	else {
		// What the words after the second one take: a short one whole, of the
		// last one its first letter, of the others nothing.
		int last = words - 1, tail = 0;
		for (int w = 2; w < words; w++)
			tail += size[w] <= 2 ? size[w] : (w == last ? 1 : 0);
		put(0, 4);
		put(1, kRoom - n - tail);
		for (int w = 2; w < words; w++)
			put(w, size[w] <= 2 ? size[w] : (w == last ? 1 : 0));
	}
	out[n] = 0;
}

/// The jacks of the module, in volts, as the replica's module reads them.
struct In {
	int channels = 0;                       // of the cable in GATE, 0 = no cable
	float pitch[wave22::kChannels] = {};    // V/OCT, 1 V/oct, 0 V = C4
	float gate[wave22::kChannels] = {};     // a key is down from 1 V up
	float velocity[wave22::kChannels] = {}; // VELO, 0..10 V
	bool velocityOn = false;                // a cable is in VELO
	float touch = 0.f;                      // TOUCH, 0..10 V: added to the pressure of the pads
	float wheel = 0.f;                      // WHEEL, 0..10 V: added to MOD WHEEL
	float bend = 0.f;                       // BEND, -5..+5 V: added to the strip
	float waves = 0.f;                      // WAVES, 0..10 V
	float vcf = 0.f;                        // VCF
	// A Push Chords next door (core/NoteLink.hpp), while it plays this synth.
	bool linked = false;
	core::NoteFrame link;
};

struct Out {
	float left = 0.f, right = 0.f;  // volts: CH 2 and CH 1
	float lfo = 0.f;                // -1..1
};

// (lot 0812B, niveaux) The level of each factory preset, tenths of dB on the
// outputs. A triad of pads held 3 s at velocity 100, a bass (its name) one pad
// (tools/lot0812b_niveaux.cpp): -19.2 .. -9.4 LUFS, median -15.0;
// brought to +-2 LU of the median, the
// timbre untouched.
constexpr twinlevel::Entry kSoundLevels[] = {
	{"SlowSweP", 22}, {"ChoiMisP", 20}, {"HarsAliL", -10}, {"RollBas1", 20}, {"RollBa2D", -6}, {"DeepLonB", -36},
};

struct Surface : wave22::DisplayHost {
	wave22::Engine engine;
	wave22::Patch patch;            // what the panel makes
	float knob[kPanelParams];
	float applied[kPanelParams];    // the values `patch` was made from

	// The rest of the instrument: the hundred programs, the digital panel.
	wave22::Memory memory;
	wave22::Display display;
	int sound = -1;                 // the sound of the list called last, -1 = none: the blank panel
	twinlevel::Trim level;          // (lot 0812B) the level of that factory preset (kSoundLevels)

	// The cable the engine reads: who holds each of its channels.
	enum Source : uint8_t { K_FREE, K_PAD, K_CABLE, K_LINK };
	struct Key {
		uint8_t source = K_FREE;
		bool down = false;
		bool joined = false;   // rolling: it was down when the step started
		bool retrig = false;   // one sample low before it goes up (again)
		int id = 0;            // a pad key: its MIDI note; else the channel of the cable or of the link
		float volts = 0.f;     // 1 V/oct, 0 V = C4
		float velocity = 10.f; // 0..10 V, as the VELO jack
		uint32_t stamp = 0;    // when it went down, or when it was let go
	};
	Key key[wave22::kChannels];
	uint32_t stamp = 0;
	bool cableDown[wave22::kChannels] = {};
	bool linkDown[core::kLinkVoices] = {};

	// What each pad plays while it is down (MIDI notes, -1 = nothing).
	int8_t padNotes[push::kPadCount][kChordNotes];
	bool padDown[push::kPadCount] = {};
	uint8_t padPressure[push::kPadCount] = {};
	uint8_t refs[128] = {};       // pads (or the latch) holding each note
	bool latchedNote[128] = {};   // kept by the latch
	bool latch = false;
	bool accent = false;          // the Accent button: every pad at full velocity
	theory::Chord lastChord;      // for the voice leading
	int litRow = -1, litCol = -1; // the chord pad played last
	int octave = 0;
	float bend = 0.f;             // the strip, -1..1
	float channelPressure = 0.f;  // 0..1, when the device sends one pressure for all the pads
	float wheelIn = 0.f;          // volts in the WHEEL jack at the last sample
	bool stripTouched = false, stripWheel = false;
	float stripRest;

	// The roll, on Core's clock.
	bool roll = false, repeatHeld = false;
	int rollRate = kDefaultRate;  // index in core::kRepeatRateTicks
	bool rollGate = false;        // the open half of a step
	int rollSince = 0;            // ticks since the step started

	// The factory presets (presets.hpp), and their names in eight characters.
	int presets = 0;
	char presetShort[kPresetRoom][kNameLen + 1] = {};

	// The digital panel (UI thread on the other side).
	std::atomic<char> lcd[2][wave22::Display::kColumns];
	std::atomic<int> cursorRow{0}, cursorCol{5};
	std::atomic<bool> secondPanel{false};
	bool panelMoved = false;      // the panel logic changed a param in this pass
	int programBefore = -1;       // during a pass: the number after PROG before the keys were read

	// What Select and Shift show, and the two-second messages (core/Guide.hpp).
	core::Guide guide;

	// One level of undo: everything a sound called or a program stored replaces
	// (the panel with its retouches, the place it came from, the hundred
	// programs). A second Undo redoes.
	struct Undo {
		uint32_t serial = 0;  // one more each time something is kept (Instrument::undoStamp)
		bool armed = false, undone = false;
		float knob[kPanelParams] = {};
		int sound = -1, program = 0;
		int genLabel = -1;  // (lot 0812D repliques)
		wave22::Memory memory;
		char what[32] = {};
	} undo;

	Surface() {
		// The module opens blank, as the replica does, but for the volume. The
		// list of the presets is read here, once, and so are the tables of the
		// display: nothing is allocated afterwards.
		wave22::defaultParams(knob);
		knob[wave22::P_MASTER] = kOpeningMaster;
		std::memcpy(applied, knob, sizeof(applied));
		wave22::patchFromParams(knob, patch);
		const std::vector<wave22::PresetDef>& list = wave22::factoryPresets();
		presets = static_cast<int>(list.size()) < kPresetRoom ? static_cast<int>(list.size()) : kPresetRoom;
		for (int i = 0; i < presets; i++)
			shortName(wave22::presetTitle(list[static_cast<size_t>(i)]), presetShort[i]);
		for (auto& pad : padNotes)
			for (int8_t& n : pad)
				n = -1;
		display.write(*this);
		showDisplay();
		stripRest = push::stripValue(8192);
	}

	void setSampleRate(float sr) {
		if (sr != engine.sampleRate)
			engine.setSampleRate(sr);
	}

	// --- the panel -----------------------------------------------------------------
	/// A value of the panel as the machine shows it: a whole number in its range.
	int position(int id) const {
		const wave22::ParamInfo& info = wave22::kParams[id];
		return wave22::clampi(wave22::whole(knob[id]), static_cast<int>(info.min), static_cast<int>(info.max));
	}
	bool on(int id) const { return knob[id] >= 0.5f; }
	int keyb() const { return position(wave22::P_KEYB); }
	/// How many keys the eight voices are shared among (see the top of the file).
	int keys() const { return wave22::kVoices / wave22::Engine::voicesPerKey(patch.keyb); }
	/// The panel into the engine, when one of its values moved.
	void applyPanel() {
		if (std::memcmp(knob, applied, sizeof(applied)) == 0)
			return;
		std::memcpy(applied, knob, sizeof(applied));
		wave22::patchFromParams(knob, patch);
	}
	/// The modulation wheel does something: a switch sends the LFO somewhere
	/// (the tremolo, ML, does not listen to the wheel).
	bool wheelActs() const {
		return on(wave22::P_MO) || on(wave22::P_MS) || on(wave22::P_MW) || on(wave22::P_MF);
	}

	// --- the sounds: the factory presets, then the hundred programs --------------------
	int factoryCount() const { return presets; }
	int soundCount() const { return presets + kPrograms; }
	/// The place of a sound as the list writes it: "F3" a factory preset, "P07"
	/// a program of the memory (the number the display shows after PROG).
	void soundId(int n, char* buf, size_t size) const {
		if (n < presets)
			std::snprintf(buf, size, "F%d", n + 1);
		else
			std::snprintf(buf, size, "P%02d", n - presets);
	}
	/// Its name in the eight characters of a column. A program has no name on
	/// the machine: a stored one is named after its wavetable, the others "empty".
	void soundName(int n, char* buf, size_t size) const {
		if (!size)
			return;
		buf[0] = 0;
		if (n >= 0 && n < presets)
			std::snprintf(buf, size, "%s", presetShort[n]);
		else if (n >= presets && n < soundCount()) {
			int p = n - presets;
			if (!memory.used[p] || !core::deviceStepName(kTableSteps, memory.data[p][wave22::P_WAVETABLE], buf, size))
				std::snprintf(buf, size, "%s", memory.used[p] ? "stored" : "empty");
		}
	}
	/// Its name in full, for the first line of the display.
	void soundTitle(int n, char* buf, size_t size) const {
		if (n >= 0 && n < presets)
			std::snprintf(buf, size, "%s", wave22::presetTitle(wave22::factoryPresets()[static_cast<size_t>(n)]));
		else if (n >= presets && n < soundCount())
			std::snprintf(buf, size, "PROG %02d", n - presets);
		else if (genLabel >= 0)  // (lot 0812D repliques)
			std::snprintf(buf, size, "GEN %s", genppg::kStyleNames[genLabel]);
		else
			std::snprintf(buf, size, "blank panel");
	}
	/// What the eight sounds of a page of the list are.
	void pageName(int page, char* buf, size_t size) const {
		int first = page * push::kRowButtons, last = first + push::kRowButtons - 1, f = presets;
		if (last >= soundCount())
			last = soundCount() - 1;
		if (last < f)
			std::snprintf(buf, size, "factory %d-%d", first + 1, last + 1);
		else if (first >= f)
			std::snprintf(buf, size, "programs %02d-%02d", first - f, last - f);
		else
			std::snprintf(buf, size, "F%d-%d + P00-%02d", first + 1, f, last - f);
	}

	/// What is about to be replaced, for Undo.
	void keep(const char* fmt, ...) {
		std::memcpy(undo.knob, knob, sizeof(undo.knob));
		undo.sound = sound;
		undo.genLabel = genLabel;
		undo.program = programBefore >= 0 ? programBefore : display.program;
		undo.memory = memory;
		undo.armed = true;
		undo.undone = false;
		undo.serial++;
		va_list ap;
		va_start(ap, fmt);
		std::vsnprintf(undo.what, sizeof(undo.what), fmt, ap);
		va_end(ap);
	}
	// --- (lot 0812D repliques) GEN / MUTATE of the sound (machines/SoundGen.hpp)
	sgen::Keys genKeys = [] {
		sgen::Keys k;
		k.styles = genppg::ST_COUNT;
		return k;
	}();
	float anchorKnob[kPanelParams] = {};
	bool anchorSet = false;
	int genLabel = -1;         // the role of the GEN heard (its name), -1 = none
	bool genChanged = false;   // the module writes the params back (Wave.cpp)
	void genSoundNow() {
		keep("GEN %s", genppg::kStyleNames[genKeys.style]);
		sgen::Dice d(genKeys.nextSeed());
		genppg::genSound(genKeys.style, d, knob);
		sound = -1;
		genLabel = genKeys.style;
		std::memcpy(anchorKnob, knob, sizeof(anchorKnob));
		anchorSet = true;
		guide.say("GEN %s", genppg::kStyleNames[genKeys.style]);
	}
	void mutateSoundNow() {
		if (!anchorSet) {
			std::memcpy(anchorKnob, knob, sizeof(anchorKnob));
			anchorSet = true;
		}
		keep("MUTATE");
		std::memcpy(knob, anchorKnob, sizeof(anchorKnob));
		sgen::Dice d(genKeys.nextSeed());
		genppg::mutateSound(genKeys.style, d, knob);
		guide.say("MUTATE %s  Del+New=back", genppg::kStyleNames[genKeys.style]);
	}
	void anchorSoundNow() {
		if (!anchorSet) {
			guide.say("ANCHOR: none (GEN makes one)");
			return;
		}
		keep("ANCHOR");
		std::memcpy(knob, anchorKnob, sizeof(anchorKnob));
		guide.say("ANCHOR: the sound back");
	}
	void genAct(sgen::Act a) {
		if (a != sgen::ACT_NONE)
			genChanged = true;
		if (a == sgen::ACT_GEN)
			genSoundNow();
		else if (a == sgen::ACT_MUTATE)
			mutateSoundNow();
		else if (a == sgen::ACT_ANCHOR)
			anchorSoundNow();
	}

	void undoPress() {
		if (genKeys.bar.cancel()) {  // (lot 0812D repliques) what waits for the bar
			guide.say("GEN / MUTATE cancelled");
			return;
		}
		if (!undo.armed) {
			guide.say("UNDO: nothing to undo");
			return;
		}
		for (int i = 0; i < kPanelParams; i++)
			std::swap(knob[i], undo.knob[i]);
		std::swap(sound, undo.sound);
		std::swap(genLabel, undo.genLabel);
		std::swap(display.program, undo.program);
		std::swap(memory, undo.memory);
		undo.undone = !undo.undone;
		guide.say("%s: %s", undo.undone ? "UNDO" : "REDO", undo.what);
	}

	/// A sound of the list onto the panel (a scene button, the Browse list, PROG
	/// nn on the keypad, the module's menu). Every value of the panel goes where
	/// the sound has it, MASTER VOLUME and BASIS included (a factory preset
	/// carries its own level, so a program does too: it comes back as it was
	/// heard when it was stored; an empty program is the panel as the module
	/// opens). TTUNE and the contrast of the display belong to no sound and
	/// stay. Undo brings back the panel it replaces, retouches included.
	void callSound(int n) {
		if (n < 0 || n >= soundCount())
			return;
		char id[8];
		soundId(n, id, sizeof(id));
		float tune = knob[wave22::P_TTUNE], contrast = knob[wave22::P_INTENSITY];
		if (n < presets) {
			const wave22::PresetDef& p = wave22::factoryPresets()[static_cast<size_t>(n)];
			keep("%s called", wave22::presetTitle(p));
			wave22::presetParams(p, knob);
			guide.say("%s %s", id, wave22::presetTitle(p));
		}
		else {
			int prog = n - presets;
			keep("%s called", id);
			wave22::defaultParams(knob);
			knob[wave22::P_MASTER] = kOpeningMaster;
			memory.recall(prog, knob);
			if (memory.used[prog])
				for (int i : {static_cast<int>(wave22::P_BASIS), static_cast<int>(wave22::P_MASTER)})
					knob[i] = wave22::kParams[i].min + static_cast<float>(memory.data[prog][i]);
			display.program = prog;
			if (memory.used[prog])
				guide.say("%s called", id);
			else
				guide.say("%s: empty, the blank panel", id);
		}
		knob[wave22::P_TTUNE] = tune;
		knob[wave22::P_INTENSITY] = contrast;
		sound = n;
		genLabel = -1;
	}
	/// The panel into program `prog` (DTF 9 then PROG nn on the keypad, or the
	/// Duplicate button). Undo gives the place back what it held.
	void storeProgram(int prog) {
		if (prog < 0 || prog >= kPrograms)
			return;
		keep("P%02d stored", prog);
		memory.store(prog, knob);
		display.program = prog;
		sound = presets + prog;
		genLabel = -1;
		guide.say("STORED: P%02d (Browse lists it)", prog);
	}
	/// Duplicate: the first empty program takes the panel. `over`: the program
	/// called last takes it instead, when the sound on the panel is one.
	void storePress(bool over) {
		if (over && sound >= presets) {
			storeProgram(sound - presets);
			return;
		}
		for (int p = 0; p < kPrograms; p++)
			if (!memory.used[p]) {
				storeProgram(p);
				return;
			}
		guide.say("STORE: the 100 programs are full");
	}

	// --- what the digital panel asks its host (wave22::DisplayHost) ---------------------
	float get(int param) override { return param >= 0 && param < kPanelParams ? knob[param] : 0.f; }
	void set(int param, float value) override {
		if (param < 0 || param >= kPanelParams)
			return;
		knob[param] = value;
		panelMoved = true;
	}
	void recall(int program) override {
		callSound(presets + program);
		panelMoved = true;
	}
	void store(int program) override { storeProgram(program); }

	/// The two lines of the display and its cursor, for the façade.
	void showDisplay() {
		for (int l = 0; l < 2; l++)
			for (int i = 0; i < wave22::Display::kColumns; i++)
				lcd[l][i].store(display.lcd[l][i], std::memory_order_relaxed);
		cursorRow.store(display.cursorRow, std::memory_order_relaxed);
		cursorCol.store(display.cursorCol, std::memory_order_relaxed);
		secondPanel.store(display.secondPanel, std::memory_order_relaxed);
	}
	/// The digital panel of the machine, read as the replica's module reads it
	/// (every 256 samples): `keys` are its B_COUNT keys. Returns true when the
	/// pass changed the panel (a number typed, a program recalled): the module
	/// then moves its params.
	bool panelPass(const bool* keys) {
		panelMoved = false;
		// PROG nn: the display has the new number before it asks for the program;
		// Undo brings back the one that was there.
		programBefore = display.program;
		display.update(keys, *this);
		programBefore = -1;
		showDisplay();
		return panelMoved;
	}

	// --- the keys of the cable -------------------------------------------------------
	int find(uint8_t source, int id) const {
		for (int k = 0; k < wave22::kChannels; k++)
			if (key[k].down && key[k].source == source && key[k].id == id)
				return k;
		return -1;
	}
	/// The key at `k` loses its channel (it was taken, or the keyboard mode has
	/// fewer keys).
	void drop(int k) {
		Key& x = key[k];
		if (x.source == K_PAD) {
			refs[x.id] = 0;
			latchedNote[x.id] = false;
		}
		x.down = false;
		x.source = K_FREE;
		x.stamp = ++stamp;
	}
	void strike(uint8_t source, int id, float volts, float velocity) {
		int n = keys();
		int k = find(source, id);
		if (k >= n) {  // on a channel the keyboard mode has no more: it takes another
			key[k].down = false;
			key[k].source = K_FREE;
			key[k].stamp = ++stamp;
			k = -1;
		}
		if (k < 0) {
			// The key let go the longest ago; with none free, the oldest one held.
			for (int i = 0; i < n; i++)
				if (!key[i].down && (k < 0 || key[i].stamp < key[k].stamp))
					k = i;
			if (k < 0) {
				for (int i = 0; i < n; i++)
					if (k < 0 || key[i].stamp < key[k].stamp)
						k = i;
				drop(k);
			}
		}
		Key& x = key[k];
		x.source = source;
		x.id = id;
		x.down = true;
		x.volts = volts;
		x.velocity = velocity;
		x.stamp = ++stamp;
		// The engine still sees a key there (the one that had the channel, or
		// this very key struck again): one sample low and the note starts again.
		x.retrig = engine.held[k];
		// Rolling: a key that comes within the first tick of a step is in time
		// for it (a hand a hair late, a chord of the module next door that
		// changes on the beat); later, it waits for the next step.
		x.joined = roll && rollGate && rollSince == 0 && source != K_CABLE;
	}
	void lift(uint8_t source, int id) {
		int k = find(source, id);
		if (k < 0)
			return;
		key[k].down = false;
		key[k].source = K_FREE;
		key[k].stamp = ++stamp;
	}

	// --- notes of the pads -------------------------------------------------------------
	static float noteVolts(int note) { return static_cast<float>(note - 60) / 12.f; }
	void noteOn(int note, float velocity) {
		if (note < 0 || note > 127)
			return;
		if (latchedNote[note]) {  // struck again under the latch: it is the pad's now
			latchedNote[note] = false;
			refs[note]--;
		}
		// A key that sounds already is struck again, with the new velocity.
		refs[note]++;
		strike(K_PAD, note, noteVolts(note), velocity);
	}
	void noteOff(int note) {
		if (note < 0 || note > 127 || refs[note] == 0)
			return;
		if (--refs[note] == 0)
			lift(K_PAD, note);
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
	/// The TOUCH sensor, 0..1: the pad pressed hardest.
	float pressure() const {
		int most = 0;
		for (int i = 0; i < push::kPadCount; i++)
			if (padDown[i] && padPressure[i] > most)
				most = padPressure[i];
		float p = static_cast<float>(most) / 127.f;
		return p > channelPressure ? p : channelPressure;
	}
	/// The note of a keyboard pad, -1 when the pad is a chord or off the range.
	int keyNote(int row, int col, const Context& c) const {
		if (row >= kKeyRows)
			return -1;
		int note = theory::degreePitch(*c.scale, c.root, col + kRowDegrees * row, octave - 1) + 60;
		return note >= 0 && note <= 127 ? note : -1;
	}

	void padPress(int row, int col, int velocity, const Context& c) {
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
			// As many notes as the keyboard mode has keys, from the root up.
			int room = keys();
			for (int i = 0; i < chord.size && i < kChordNotes && i < room; i++) {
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
		padPressure[index] = 0;
		if (accent)
			velocity = 127;
		float volts = 10.f * static_cast<float>(velocity < 1 ? 1 : (velocity > 127 ? 127 : velocity)) / 127.f;
		for (int i = 0; i < kChordNotes; i++)
			if (notes[i] >= 0)
				noteOn(notes[i], volts);
	}

	void padRelease(int row, int col) {
		int index = row * push::kPadCols + col;
		if (!padDown[index])
			return;
		padDown[index] = false;
		padPressure[index] = 0;
		if (!anyPadDown())
			channelPressure = 0.f;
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
			case T::PadDown: {
				sgen::Act a;
				if (genKeys.pad(e.row, e.col, c.shift, c.running, a))  // (lot 0812D) Shift + New + a role
					genAct(a);
				else
					padPress(e.row, e.col, e.value, c);
				break;
			}
			case T::PadUp: padRelease(e.row, e.col); break;
			case T::PadPressure: {
				int index = e.row * push::kPadCols + e.col;
				if (padDown[index])
					padPressure[index] = e.value;
				break;
			}
			case T::ChannelPressure:
				channelPressure = anyPadDown() ? static_cast<float>(e.value) / 127.f : 0.f;
				break;
			case T::StripTouch:
				stripTouched = e.down;
				stripWheel = e.down && c.shift;
				if (!e.down)
					bend = 0.f;  // the bender springs back, the modulation wheel stays
				else if (stripWheel && !wheelActs())
					guide.say("WHEEL: switch a MOD> on (the row)");
				break;
			case T::Strip:
				if (stripWheel)  // Shift + strip: the modulation wheel, from the bottom up
					knob[wave22::P_MOD_WHEEL] = std::round(63.f * (e.strip < 0.f ? 0.f : (e.strip > 1.f ? 1.f : e.strip)));
				else  // the bender, around the rest position of the strip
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
				if (i >= push::kEncoders)
					break;
				int id = kEncoderParam[i];
				const wave22::ParamInfo& info = wave22::kParams[id];
				int v = position(id);
				if (id == wave22::P_WAVETABLE) {
					// A choice: one table per turn event, and its whole name.
					v = machine::nudgeStepped(v, e.delta, static_cast<int>(info.min), static_cast<int>(info.max));
					if (v == wave22::kUserTable && !engine.user.loaded)
						guide.say("WAVETABLE %d: no file (table 0)", v);
					else
						guide.say("WAVETABLE %d: %s", v, wave22::kTableNames[v]);
				}
				else {
					// The numbers of the display, 0 to 63: one per click, a fast turn
					// counts more (the delta is accelerated), Shift goes one at a time.
					v += c.shift ? (e.delta > 0 ? 1 : e.delta < 0 ? -1 : 0) : e.delta;
					v = wave22::clampi(v, static_cast<int>(info.min), static_cast<int>(info.max));
				}
				knob[id] = static_cast<float>(v);
				break;
			}
			case T::Button: {
				sgen::Act a;
				if (genKeys.button(e.button, e.down, c.shift, c.running, a)) {  // (lot 0812D) New
					genAct(a);
					break;
				}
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
				else if (e.button == push::Button::Accent)
					accent = !accent;
				else if (e.button == push::Button::Duplicate)
					storePress(c.shift);
				break;
			}
			default:
				break;
		}
	}

	void lowerDown(int index, bool shift) {
		using namespace wave22;
		auto flip = [&](int id) { knob[id] = on(id) ? 0.f : 1.f; };
		auto cycle = [&](int id, int count) { knob[id] = static_cast<float>((position(id) + 1) % count); };
		// A switch that sends the LFO somewhere does nothing while the modulation
		// wheel is at the bottom: the display says where the wheel is.
		auto wheelHint = [&](int id, const char* name) {
			if (on(id) && position(P_MOD_WHEEL) == 0 && wheelIn <= 0.f)
				guide.say("%s on: wheel 0 (Shift+strip)", name);
		};
		if (index < 0 || index >= push::kRowButtons)
			return;
		if (shift) {
			int id = kShiftParam[index];
			flip(id);
			if (id == P_MO || id == P_MS || id == P_MF)  // not ML: the tremolo does not listen to the wheel
				wheelHint(id, kShiftNames[index]);
			return;
		}
		switch (index) {
			case L_LATCH:
				latch = !latch;
				if (!latch)
					releaseLatched();
				break;
			case L_KEYB: cycle(P_KEYB, 4); break;
			case L_PHASE: flip(P_PHASE_RESET); break;
			case L_SUB: cycle(P_SW, 4); break;
			case L_UPPER: flip(P_UW); break;
			case L_TW: flip(P_TW); break;
			case L_MW:
				flip(P_MW);
				wheelHint(P_MW, "MOD>WAVE");
				break;
			default: flip(P_VL); break;
		}
	}

	void sceneDown(int index, bool shift) {
		if (repeatHeld) {  // the rate of the roll, as on Keys
			rollRate = index;
			return;
		}
		int n = index + (shift ? push::kSceneButtons : 0);
		if (n < kSceneSounds)
			callSound(n);
	}

	// --- clock --------------------------------------------------------------------
	int rollTicks() const { return core::kRepeatRateTicks[rollRate < 0 ? 0 : (rollRate >= push::kSceneButtons ? push::kSceneButtons - 1 : rollRate)]; }
	void clearRoll() {
		rollGate = false;
		rollSince = 0;
		for (Key& x : key)
			x.joined = false;
	}
	/// A step starts: the keys held are struck.
	void joinStep() {
		for (int k = 0; k < wave22::kChannels; k++) {
			Key& x = key[k];
			x.joined = x.down && x.source != K_CABLE;
			if (x.joined && engine.held[k])
				x.retrig = true;  // still up from the step before: struck again all the same
		}
	}
	/// One 24 ppqn tick of Push Core: a step of the roll when it is due, and the
	/// gate down half a step later.
	void onTick(int64_t tick, const Context& c) {
		genAct(genKeys.land(tick));  // (lot 0812D repliques) on the bar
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

	/// The module was reset: silence, nothing held, the memory empty, the
	/// digital panel as it opens. The params go back to their defaults (the
	/// blank panel) by themselves.
	void reset() {
		engine.reset();
		for (Key& x : key)
			x = Key();
		for (int n = 0; n < 128; n++) {
			refs[n] = 0;
			latchedNote[n] = false;
		}
		for (bool& d : padDown)
			d = false;
		for (uint8_t& p : padPressure)
			p = 0;
		for (bool& d : cableDown)
			d = false;
		for (bool& d : linkDown)
			d = false;
		latch = accent = false;
		lastChord = theory::Chord();
		litRow = litCol = -1;
		bend = channelPressure = 0.f;
		stripTouched = stripWheel = false;
		roll = repeatHeld = false;
		clearRoll();
		memory.clear();
		display = wave22::Display();
		sound = -1;
		genLabel = -1;
		undo.armed = false;
	}

	/// The Push went to another instrument: the pads are released, what the
	/// latch keeps stays, and so does a roll that was left on.
	void releaseAll() {
		for (int row = 0; row < push::kPadRows; row++)
			for (int col = 0; col < push::kPadCols; col++)
				padRelease(row, col);
		bend = 0.f;
		channelPressure = 0.f;
		stripTouched = stripWheel = false;
		if (repeatHeld) {
			repeatHeld = false;
			roll = false;
		}
		genKeys.release();
		guide.release();
	}

	// --- audio --------------------------------------------------------------------
	/// The cable in GATE and the Chords next door: their notes are keys beside
	/// the pads'. A key is down from 1 V up, as the engine reads its cable;
	/// while it is held its pitch follows.
	void outside(const In& in) {
		int cable = in.channels < 0 ? 0 : (in.channels > wave22::kChannels ? wave22::kChannels : in.channels);
		for (int ch = 0; ch < wave22::kChannels; ch++) {
			bool now = ch < cable && wave22::sane(in.gate[ch]) >= 1.f;
			if (now && !cableDown[ch])
				strike(K_CABLE, ch, in.pitch[ch], in.velocityOn ? in.velocity[ch] : 10.f);
			else if (!now && cableDown[ch])
				lift(K_CABLE, ch);
			else if (now) {
				int k = find(K_CABLE, ch);
				if (k >= 0)
					key[k].volts = in.pitch[ch];
			}
			cableDown[ch] = now;
		}
		// The chord, a key per voice, with the velocity its pads were hit with.
		// With fewer keys than the chord has notes (KEYB 1 and 2) its lowest
		// notes are played; with one key (KEYB 3) the bass: the lowest note an
		// octave down, as the BASS jack of Chords and the mono synths have it.
		int n = keys();
		int channels = in.linked ? (in.link.channels > core::kLinkVoices ? core::kLinkVoices : in.link.channels) : 0;
		bool want[core::kLinkVoices] = {};
		int gated = 0;
		for (int ch = 0; ch < channels; ch++)
			if (in.link.gate[ch] >= 1.f) {
				want[ch] = true;
				gated++;
			}
		while (gated > n) {
			int high = -1;
			for (int ch = 0; ch < channels; ch++)
				if (want[ch] && (high < 0 || in.link.pitch[ch] > in.link.pitch[high]))
					high = ch;
			want[high] = false;
			gated--;
		}
		for (int ch = 0; ch < core::kLinkVoices; ch++) {
			bool now = want[ch];
			float volts = now ? in.link.pitch[ch] - (n == 1 ? 1.f : 0.f) : 0.f;
			if (now && !linkDown[ch])
				strike(K_LINK, ch, volts, 10.f * in.link.vel[ch]);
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

	Out process(const In& in, const Context& c, bool voiceOn = true) {
		Out out;
		genAct(genKeys.stopped(c.running));  // (lot 0812D) the clock stopped: what waits, now
		guide.advance(1.f / engine.sampleRate);
		applyPanel();
		if (!voiceOn)
			return out;
		// Fewer keys than before (more voices per key): those beyond are let go.
		int n = keys();
		for (int k = n; k < wave22::kChannels; k++)
			if (key[k].down)
				drop(k);
		outside(in);

		// As the replica's module hands its jacks over (Wave22.cpp), the keys of
		// the surface in the place of the cable.
		wave22::Inputs ei;
		ei.channels = n;
		ei.velocityOn = true;
		bool rolling = roll && c.running;
		for (int k = 0; k < n; k++) {
			Key& x = key[k];
			bool up = x.down && !x.retrig;
			// Rolling: up from the start of a step to its middle, for the keys
			// that were down when it started. A cable keeps its own gates.
			if (up && rolling && x.source != K_CABLE)
				up = x.joined && rollGate;
			x.retrig = false;
			ei.gate[k] = up ? 10.f : 0.f;
			ei.pitch[k] = x.volts;
			ei.velocity[k] = x.velocity;
		}
		// The pressure of the pads is the TOUCH sensor, the strip the bender:
		// the jacks add to them.
		ei.touch = wave22::clampf(wave22::sane(in.touch) + 10.f * pressure(), 0.f, 10.f);
		ei.wheel = in.wheel;
		wheelIn = wave22::sane(in.wheel);
		ei.bend = wave22::clampf(wave22::sane(in.bend) + 5.f * bend, -5.f, 5.f);
		ei.waves = in.waves;
		ei.vcf = in.vcf;
		wave22::Outputs eo;
		// (2026-11-05, son) Core's "Analog character": the filters at twice the rate.
		engine.shared.filter2x = core::analogOn();
		engine.process(patch, ei, eo);
		float g = level.step(sound, kSoundLevels, [this](int n, char* buf, size_t size) {
			if (n < 0 || n >= factoryCount())
				return false;
			soundName(n, buf, size);
			return true;
		});  // (lot 0812B)
		out.left = eo.left * g;
		out.right = eo.right * g;
		out.lfo = eo.lfo;
		return out;
	}

	int soundingVoices() const {
		int n = 0;
		for (const wave22::Voice& v : engine.voices)
			n += v.active ? 1 : 0;
		return n;
	}

	// --- Push view ----------------------------------------------------------------
	void render(core::Canvas& cv, const Context& c) const {
		using push::PushColor;
		using push::Led;
		using push::ButtonColor;
		using namespace wave22;
		bool held[128] = {};
		for (const Key& x : key)
			if (x.down && x.source == K_PAD)
				held[x.id] = true;
		for (int row = 0; row < kKeyRows; row++)
			for (int col = 0; col < push::kPadCols; col++) {
				int degree = theory::floorMod(col + kRowDegrees * row, c.scale->size);
				int note = keyNote(row, col, c);
				cv.setPad(row, col, note < 0 ? PushColor::Off : held[note] ? PushColor::White : degree == 0 ? kHue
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

		// One position per press: green, yellow, red, amber.
		static const ButtonColor kFour[4] = {ButtonColor::Green, ButtonColor::Yellow, ButtonColor::Red, ButtonColor::Amber};
		auto sw = [&](int i, bool lit) { cv.setLower(i, lit ? ButtonColor::Green : ButtonColor::Amber, lit ? Led::Full : Led::Dim); };
		if (c.shift) {
			for (int i = 0; i < push::kRowButtons; i++)
				sw(i, on(kShiftParam[i]));
		}
		else {
			sw(L_LATCH, latch);
			cv.setLower(L_KEYB, kFour[keyb() & 3], Led::Full);
			sw(L_PHASE, on(P_PHASE_RESET));
			int sub = position(P_SW);
			cv.setLower(L_SUB, sub == SUB_OFF ? ButtonColor::Amber : kFour[sub & 3], sub == SUB_OFF ? Led::Dim : Led::Full);
			sw(L_UPPER, on(P_UW));
			sw(L_TW, on(P_TW));
			sw(L_MW, on(P_MW));
			sw(L_VL, on(P_VL));
		}
		for (int i = 0; i < push::kSceneButtons; i++) {
			if (repeatHeld) {  // the eight rates of the roll
				cv.setScene(i, i == rollRate ? ButtonColor::Green : ButtonColor::Amber, i == rollRate ? Led::Full : Led::Dim);
				continue;
			}
			// Sounds: the eight shown are those Shift would call. A program that
			// holds nothing is dark (a press there is the blank panel).
			int n = i + (c.shift ? push::kSceneButtons : 0);
			if (n >= soundCount() || n >= kSceneSounds)
				cv.setScene(i, ButtonColor::Off, Led::Off);
			else if (n == sound)
				cv.setScene(i, ButtonColor::Green, Led::Full);
			else if (n >= presets && !memory.used[n - presets])
				cv.setScene(i, ButtonColor::Off, Led::Off);
			else
				cv.setScene(i, ButtonColor::Amber, Led::Dim);
		}
		machine::drawHeld(cv, push::Button::Shift, c.shift);
		machine::drawHeld(cv, push::Button::OctaveDown, octave < 0);
		machine::drawHeld(cv, push::Button::OctaveUp, octave > 0);
		machine::drawHeld(cv, push::Button::Repeat, roll);
		machine::drawHeld(cv, push::Button::Accent, accent);
		cv.setButton(push::Button::Duplicate, Led::Dim);
		cv.setButton(push::Button::Undo, undo.armed ? Led::Dim : Led::Off);
		genKeys.draw(cv, c.shift);  // (lot 0812D repliques)

		char buf[40];
		cv.setBlock(0, 0, "PPG Wave 2.2");
		soundTitle(sound, buf, push::kDisplayBlockWidth);
		cv.setBlock(0, 1, buf);
		std::snprintf(buf, sizeof(buf), "%s%s", kKeybNames[keyb() & 3], latch ? " latch" : "");
		cv.setBlock(0, 2, buf);
		if (roll)
			std::snprintf(buf, sizeof(buf), "oct %+d roll %s", octave, core::kRepeatRateNames[rollRate & 7]);
		else
			std::snprintf(buf, sizeof(buf), "oct %+d  %d voices", octave, soundingVoices());
		cv.setBlock(0, 3, buf);
		// The values are those the displays of the machine show: 0 to 63, and the
		// wavetable by its number and its name.
		for (int i = 0; i < push::kEncoders; i++) {
			int id = kEncoderParam[i];
			cv.setColumn(1, i, kEncoderLabels[i]);
			if (id != P_WAVETABLE || !core::deviceStepName(kTableSteps, position(id), buf, kNameLen + 1))
				std::snprintf(buf, sizeof(buf), "%d", position(id));
			cv.setColumn(2, i, buf);
		}
		guide.apply(cv, c.shift, [&](core::Legend& l, bool shiftLayer) { legend(l, shiftLayer); });
	}

	/// The names of the buttons (Select held, Shift held: core/Guide.hpp).
	void legend(core::Legend& l, bool shiftLayer) const {
		using namespace wave22;
		char text[16], value[16];
		int first = shiftLayer ? push::kSceneButtons : 0;
		for (int i = 0; i < push::kSceneButtons; i++) {
			int n = i + first;
			if (repeatHeld)
				l.setScene(i, "ROLL", core::kRepeatRateNames[i]);
			else if (n < presets)
				l.setScene(i, presetShort[n], n == sound ? "on" : "");
			else if (n < soundCount() && n < kSceneSounds) {
				soundId(n, text, sizeof(text));
				soundName(n, value, sizeof(value));
				l.setScene(i, text, n == sound ? "on" : value);
			}
		}
		if (shiftLayer) {
			for (int i = 0; i < push::kRowButtons; i++)
				l.setLower(i, kShiftNames[i], on(kShiftParam[i]) ? "on" : "off");
			l.sceneCompact = !repeatHeld;
			l.setHint("SHIFT + scene = sounds 9-16  + strip = mod wheel  + Duplicate = save");
			l.setHint2("Shift+New = GEN %s  held + pad 1-5 = role  New = MUTATE", genppg::kStyleNames[genKeys.style]);
			return;
		}
		l.setLower(L_LATCH, "LATCH", latch ? "on" : "off");
		l.setLower(L_KEYB, "KEYB", kKeybNames[keyb() & 3]);
		l.setLower(L_PHASE, "PH RESET", on(P_PHASE_RESET) ? "on" : "off");
		l.setLower(L_SUB, "SUB OSC", kSubNames[position(P_SW) & 3]);
		l.setLower(L_UPPER, "UPPER WT", on(P_UW) ? "on" : "off");
		l.setLower(L_TW, "TCH>WAVE", on(P_TW) ? "on" : "off");
		l.setLower(L_MW, "MOD>WAVE", on(P_MW) ? "on" : "off");
		l.setLower(L_VL, "VEL>LOUD", on(P_VL) ? "on" : "off");
	}

	void status(char* buf, size_t size) const {
		char title[24];
		soundTitle(sound, title, sizeof(title));
		std::snprintf(buf, size, "%s  %s  %d voices%s%s", title, kKeybNames[keyb() & 3], soundingVoices(), latch ? "  latch" : "",
		              roll ? "  roll" : "");
	}
};


// --- the Device button: the pages of controls after the first one ---------------
// Plain data (core/Device.hpp): for each encoder of a page, the Rack param of
// the module it turns, a name of eight characters at most and how the value
// reads. The first page is the one above. The others are the replica's own
// pages of eight (the order of its params, wave22::kParams, which was made for
// it): every value of the panel is on one of them, once. The numbers are those
// the displays of the machine show, 0 to 63 for the 21 knobs of the analog
// panel, the digits of the DIGITAL and TUNING displays, or the name of the
// position; the two potentiometers a program does not hold (BASIS, MASTER
// VOLUME) and the contrast read 0.0 to 10.0, as their dials do.
namespace device {

using namespace core;
using namespace wave22;
constexpr int kRackParams = wave22::PARAMS_TOTAL;  // the module's params are the replica's list (Wave.cpp)
constexpr const char* kOnOff = "OFF|ON";

constexpr DevicePage kPages[] = {
	{"WAVES+VCF", {
		{P_WAVES_OSC, "WavesOsc", DEV_NUMBER, nullptr}, {P_WAVES_SUB, "WaveSub", DEV_NUMBER, nullptr},
		{P_ENV1_WAVES, "Env>Wav", DEV_NUMBER, nullptr}, {P_CUTOFF, "Cutoff", DEV_NUMBER, nullptr},
		{P_EMPHASIS, "Emphasis", DEV_NUMBER, nullptr}, {P_ENV1_VCF, "Env>VCF", DEV_NUMBER, nullptr},
		{P_ENV2_LOUD, "Loudness", DEV_NUMBER, nullptr}, {P_WAVETABLE, "Wavetabl", DEV_SWITCH, kTableSteps}}},
	{"ENVELOPES", {
		{P_A1, "Attack 1", DEV_NUMBER, nullptr}, {P_D1, "Decay 1", DEV_NUMBER, nullptr},
		{P_S1, "Sustain1", DEV_NUMBER, nullptr}, {P_R1, "Rel 1", DEV_NUMBER, nullptr},
		{P_A2, "Attack 2", DEV_NUMBER, nullptr}, {P_D2, "Decay 2", DEV_NUMBER, nullptr},
		{P_S2, "Sustain2", DEV_NUMBER, nullptr}, {P_R2, "Rel 2", DEV_NUMBER, nullptr}}},
	{"LFO+ENV 3", {
		{P_LFO_DELAY, "LFO Dely", DEV_NUMBER, nullptr}, {P_LFO_SHAPE, "LFOWave", DEV_NUMBER, nullptr},
		{P_LFO_RATE, "LFO Rate", DEV_NUMBER, nullptr}, {P_ATTACK3, "Atk 3", DEV_NUMBER, nullptr},
		{P_DECAY3, "Decay 3", DEV_NUMBER, nullptr}, {P_ENV3_ATT, "Env3Atk", DEV_NUMBER, nullptr},
		{P_MOD_WHEEL, "ModWheel", DEV_NUMBER, nullptr}, {P_SW, "Sub Mode", DEV_SWITCH, "PARALLEL|FIXED|ENV 3|OFF"}}},
	{"KEYB+MOD", {
		{P_UW, "Upper WT", DEV_SWITCH, "TABLE|UPPER"}, {P_KW, "Kbd>Wav", DEV_NUMBER, nullptr},
		{P_KF, "Kbd>VCF", DEV_NUMBER, nullptr}, {P_KL, "Kbd>Ld", DEV_NUMBER, nullptr},
		{P_MW, "Mod>Wave", DEV_SWITCH, kOnOff}, {P_MF, "Mod>VCF", DEV_SWITCH, kOnOff},
		{P_ML, "Mod>Loud", DEV_SWITCH, kOnOff},
		{P_DETU, "Detune", DEV_SWITCH, "OFF|BEAT 1|BEAT 2|BEAT 3|BEAT 4|FIFTH|OCTAVE|2 OCT"}}},
	{"PITCH+KEYS", {
		{P_MO, "Mod>Osc", DEV_SWITCH, kOnOff}, {P_MS, "Mod>Sub", DEV_SWITCH, kOnOff},
		{P_EO, "Env3>Osc", DEV_SWITCH, kOnOff}, {P_ES, "Env3>Sb", DEV_SWITCH, kOnOff},
		{P_BD, "Bend To", DEV_SWITCH, "OFF|PITCH|FILTER|WAVES|SUB PTCH|PTCH+FLT|PTCH+WAV|FLT+WAV"},
		{P_BI, "BendInt", DEV_SWITCH, "2ND|3RD|5TH|OCTAVE"},
		{P_KEYB, "Keyb", DEV_SWITCH, "POLY 8x1|QUAD 4x2|DUO 2x4|MONO 1x8"}, {P_PHASE_RESET, "PhaseRst", DEV_SWITCH, kOnOff}}},
	{"TOUCH+VEL", {
		{P_TW, "Tch>Wave", DEV_SWITCH, kOnOff}, {P_TF, "Tch>VCF", DEV_SWITCH, kOnOff},
		{P_TL, "Tch>Loud", DEV_SWITCH, kOnOff}, {P_TM, "Tch>Mod", DEV_SWITCH, kOnOff},
		{P_VF, "Vel>VCF", DEV_SWITCH, kOnOff}, {P_VL, "Vel>Ld", DEV_SWITCH, kOnOff},
		{P_BASIS, "Basis", DEV_DIAL, nullptr}, {P_MASTER, "Master", DEV_DIAL, nullptr}}},
	{"SEMIT", {
		{P_SEMIT1, "Semit 1", DEV_NUMBER, nullptr}, {P_SEMIT2, "Semit 2", DEV_NUMBER, nullptr},
		{P_SEMIT3, "Semit 3", DEV_NUMBER, nullptr}, {P_SEMIT4, "Semit 4", DEV_NUMBER, nullptr},
		{P_SEMIT5, "Semit 5", DEV_NUMBER, nullptr}, {P_SEMIT6, "Semit 6", DEV_NUMBER, nullptr},
		{P_SEMIT7, "Semit 7", DEV_NUMBER, nullptr}, {P_SEMIT8, "Semit 8", DEV_NUMBER, nullptr}}},
	{"TUNE+LCD", {
		{P_TTUNE, "Tune", DEV_NUMBER, nullptr}, {P_INTENSITY, "Contrast", DEV_DIAL, nullptr},
		kDeviceNone, kDeviceNone, kDeviceNone, kDeviceNone, kDeviceNone, kDeviceNone}},
};
constexpr DeviceMap kMap = {kPages, sizeof(kPages) / sizeof(kPages[0])};

}  // namespace device

}  // namespace pushwave
