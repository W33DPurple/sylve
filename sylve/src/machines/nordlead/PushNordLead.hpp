#pragma once
// Push Nord Lead — the Clavia Nord Lead 2 played from the Push: bass lines,
// leads, chords and its arpeggiator. Pure C++17, no Rack dependency:
// tests/test_nordlead.cpp drives it with the host compiler.
//
// The sound is the engine of the Nord Lead 2 replica ("Lead 2"). Voice.hpp,
// Lead.hpp and Panel.hpp in this folder are copies of
// "Desktop\machines vcv\NORDLEAD\src\dsp\", unchanged, and must be kept in
// sync with it (see ../README.txt, `make machines-check`); presets.hpp is its
// tools\presets.hpp, unchanged too: the twelve factory sounds. lead2::Engine
// runs whole: sixteen voices, the key assigner (POLY, LEGATO, MONO, UNISON),
// the arpeggiator and its echo, the two LFOs, the velocity / wheel morph. The
// panel becomes a sound through lead2::readPanel(), as in the replica's module.
//
// One view, split like Chords above Keys (row 0 = bottom):
//   rows 7-4  chords of the mood: column = degree I..VII then I above, row =
//             flavour (plain, wide, seventh, ninth, from the bottom), voice
//             led from the previous chord (theory::buildChord / voiceLead,
//             as Chords, the Juno and the Polysix do)
//   rows 3-0  a keyboard in the mood, laid out like Keys (pad = degree col +
//             3 * row, roots lit); the keys that count for the engine (held,
//             latched, kept by HOLD or by the pedal, a cable's) are white
//   lower row    latch | VOICE MODE (poly, legato, mono) | UNISON | PHASE RESET |
//                ARP (off, on, hold) | arpeggio mode | DISTORTION | FILTER TYPE
//     + Shift    1 = what the wheel does, 2 = portamento AUTO, 3 = the pressure
//                of the pads on the wheel, 6 = the range of the arpeggio,
//                7 = filter VELOCITY, 8 = KBD TRACK
//   scene        the factory sounds 1-8
//     + Shift    1-4 = sounds 9-12, 5 = the blank panel, 6-8 = the step of
//                the arpeggio under Core's clock: 1/8, 1/16, 1/32
//   encoders     Frequency, Resonance, Envelope amount, Filter decay, Amp decay,
//                Amp release, Portamento, FM amount
//   touch strip  the pitch stick (springs back); Shift + strip = the modulation
//                wheel (stays where it is left, as the wheel does)
//   velocity     the machine's own: it morphs the knobs by their morph ranges,
//                and scales the filter envelope when VELOCITY is on
//   pressure     nothing, as on the instrument (its keyboard has no
//                aftertouch); Shift + lower 3 makes it the control pedal of
//                the machine, which doubles the wheel
//   Octave -/+   keyboard and chords by octaves, three each way
//
// A monophonic line is played as on the instrument: in LEGATO and MONO the
// engine gives the voice to the last key and back to the one still held. A
// chord has only one note to give there, and the surface takes its lowest (the
// root, which the voice leading keeps at the bottom): a chord pad, or a Chords
// next door, is then a bass line. With the arpeggio running the whole chord is
// handed over: the arpeggio plays it one note at a time.
//
// The notes go in where the replica takes them: the sixteen channels of its
// polyphonic GATE / V/OCT / VELOCITY cable (lead2::Inputs). The channels of a
// real cable come first, untouched; each note of the pads, and each voice of a
// Chords next door, takes one of the channels after them. The keys of the
// front panel are the engine's own 49 (`panelKeys`).
//
// The arpeggiator is the engine's, untouched. While Core's transport runs and
// ARP is on, the surface feeds the engine's ARP CLOCK path (lead2::Inputs::
// clock, which makes the RATE knob wait exactly as a plug in that jack does)
// one short pulse per step of Core's 24 ppqn ticks: an eighth, a sixteenth or
// a thirty-second (`kArpDiv`), on the swung grid of sixteenths. With ARP off
// nothing is fed: a pulse there would restart LFO 2 at every step. A cable in
// the module's own ARP CLOCK wins over Core; with the transport stopped the
// RATE knob runs the pattern, as on the replica.
//
// `knob` is the whole panel, in the order of the replica's Rack params
// (lead2::ParamId, Panel.hpp), plus the step of the arpeggio: the module binds
// one Rack param to each entry. The params are the sound: a Push encoder, a
// lower button, a factory sound called and a knob of the façade move the same
// values. The panel is drawn and clicked from the UI thread: what it shares
// with the audio thread are atomics (`panelKeys`, `panelVelocity`, `shownKeys`).
#include "../Machine.hpp"
#include "../../core/Device.hpp"
#include "../../core/Guide.hpp"
#include "../../core/NoteLink.hpp"
#include "presets.hpp"

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace pushnordlead {

using machine::Context;

// Every control of the panel as one list: the replica's params under their own
// numbers (lead2::P_OSC1_WAVE ... lead2::P_MORPH_LAST), then what the Push adds.
constexpr int kArpDiv = lead2::P_COUNT;  // added: the step of the arpeggio under Core's clock
constexpr int kParams = lead2::P_COUNT + 1;

enum Division { DIV_8, DIV_16, DIV_32 };
constexpr const char* kDivisionNames[3] = {"1/8", "1/16", "1/32"};

/// True on the tick where a step of the arpeggio starts (the same rule as the
/// Polysix's arpeggiator, pushp6::stepDue). The grid is the sixteenths of
/// every instrument (machine::stepStarts: the off-beat ones delayed by the
/// global swing, up to half a step). An eighth is every other sixteenth, the
/// ones that never move; a thirty-second is each sixteenth and the middle of
/// the way to the next one.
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

/// A MIDI note as the engine's pitch: 1 V/oct, 0 V = C4.
inline float noteVolts(int note) {
	return static_cast<float>(note - 60) / 12.f;
}
/// The velocity of a pad (1..127) as the engine's, 0..1.
inline float padVelocity(int value) {
	return static_cast<float>(value < 0 ? 0 : (value > 127 ? 127 : value)) / 127.f;
}

constexpr int kEncoderParam[push::kEncoders] = {
	lead2::P_FREQUENCY, lead2::P_RESONANCE, lead2::P_ENV_AMOUNT, lead2::P_F_DECAY,
	lead2::P_A_DECAY, lead2::P_A_RELEASE, lead2::P_PORTAMENTO, lead2::P_FM_AMOUNT,
};
constexpr const char* kEncoderLabels[push::kEncoders] = {"Freq", "Reso", "Env Amt", "F Decay", "A Decay", "A Rel", "Porta", "FM Amt"};
enum Lower { L_LATCH, L_MODE, L_UNISON, L_RESET, L_ARP, L_ARPMODE, L_DIST, L_FILTER };
// With Shift.
constexpr int kLowerWheel = 0, kLowerAuto = 1, kLowerPressure = 2, kLowerRange = 5, kLowerVelocity = 6, kLowerTrack = 7;
// The Amt / Arp range knob on the mark of one octave (lead2::arpRange: the
// marks are a fifth of the travel apart).
constexpr float kRangeStep = 0.2f;
constexpr int kSceneSounds = push::kSceneButtons;  // scene 1-8: the sounds 1-8
constexpr int kSceneMore = 4;                      // Shift + scene 1-4: the sounds 9-12
constexpr int kSceneInit = 4;                      // Shift + scene 5: the blank panel
constexpr int kSceneDivision = 5;                  // Shift + scene 6-8

constexpr int kKeyRows = 4;         // rows 0-3: the keyboard
constexpr int kRowDegrees = 3;      // degrees between two keyboard rows, as in Keys
constexpr int kChordNotes = theory::kMaxChordSize;
constexpr int kMaxOctave = 3;       // the low E of a bass line is two octaves down
constexpr int kLowestNote = 0, kHighestNote = 127;
constexpr push::PushColor kHue = push::PushColor::Red;
// Chord rows, from row 4 up.
constexpr theory::ChordFlavor kFlavors[4] = {
	theory::ChordFlavor::Basic, theory::ChordFlavor::Wide, theory::ChordFlavor::Seventh, theory::ChordFlavor::Ninth,
};
// The panel is read once every eight samples, as the replica's module reads its
// params (Lead2.cpp, panelDivider); a move made from the Push is read at once.
constexpr int kPanelDivision = 8;
// The pressure of the pads: nothing below a fifth of the way, so that a pad
// simply struck does not move the wheel.
constexpr float kPressureFloor = 0.2f;
// The keys of the front panel: 49 from C2, the engine's own (lead2::kPanelKeys).
constexpr int kPanelKeys = lead2::kPanelKeys;
constexpr int kLowestPanelNote = 36;

// The factory sounds: a name of eight characters for the display, by the file
// name the replica gives each (presets.hpp). A sound the table does not know
// takes the first eight characters of its own name.
constexpr int kMaxSounds = 16;  // two pages of scene buttons
struct SoundName {
	const char* file;
	const char* name;
};
constexpr SoundName kSoundNames[] = {
	{"01_Rolling bass 1", "RollBas1"}, {"02_Rolling bass 2", "RollBas2"}, {"03_Rolling bass 3 FM", "RollB3FM"},
	{"04_Deep long bass", "DeepBass"}, {"05_Acid line", "AcidLine"}, {"06_Sync lead", "SyncLead"},
	{"07_Unison lead", "UnisLead"}, {"08_Soft pad", "Soft Pad"}, {"09_PWM strings", "PWM Strg"},
	{"10_FM bell", "FM Bell"}, {"11_Arp pluck", "ArpPluck"}, {"12_Noise sweep", "NoiseSwp"},
};

// The lamps of the panel, in the order the replica's module has them (Lead2.cpp,
// enum Led): one per light, a switch with more positions than lights showing
// two together.
enum Lamp {
	LAMP_LFO1_WAVE,                        // 3: soft random, triangle, random
	LAMP_LFO1_DEST = LAMP_LFO1_WAVE + 3,   // 3: FM, OSC 2, PW
	LAMP_ARP = LAMP_LFO1_DEST + 3,
	LAMP_LFO2,                             // 3: ECHO / OSC 1+2, UP / AMP, DWN / FILTER
	LAMP_MENV = LAMP_LFO2 + 3,             // 2: FM, OSC 2
	LAMP_OSC1 = LAMP_MENV + 2,             // 4: sine, triangle, sawtooth, pulse
	LAMP_OSC2 = LAMP_OSC1 + 4,             // 4: triangle, sawtooth, pulse, noise
	LAMP_OCT = LAMP_OSC2 + 4,
	LAMP_OSC2_KBD,
	LAMP_RING,
	LAMP_SYNC,
	LAMP_FILTER,                           // 3: HP 24, LP 24, LP 12
	LAMP_VELOCITY = LAMP_FILTER + 3,
	LAMP_KBD,                              // 2: 2/3, 1/3
	LAMP_DISTORTION = LAMP_KBD + 2,
	LAMP_UNISON,
	LAMP_MODE,                             // 3: POLY, LEGATO, MONO
	LAMP_AUTO = LAMP_MODE + 3,
	LAMP_OCT_SHIFT,                        // 5
	LAMP_WHEEL = LAMP_OCT_SHIFT + 5,       // 3: MORPH, OSC 2, FILTER
	LAMP_COUNT = LAMP_WHEEL + 3
};

struct In {
	// The rear strip, as the replica's module hands it to the engine: the
	// polyphonic cable, WHEEL, BEND, ARP CLOCK and the two pedals. `keys` and
	// `keyVelocity` are left alone: the surface holds the keys of the panel.
	lead2::Inputs jacks;
	// A Chords next door (core/NoteLink.hpp), where no cable is in GATE.
	core::NoteFrame link;
	bool linked = false;
};

struct Out {
	float left = 0.f, right = 0.f;  // OUT A and OUT B, volts
	int voices = 0;                 // voices in use
	bool arpStep = false;           // the arpeggio played a note at this sample
};

struct Surface {
	lead2::Engine engine;
	lead2::Patch patch;        // the panel as the engine's sound, read every kPanelDivision samples
	lead2::Controls controls;
	float knob[kParams];
	int panelCount = 0;        // samples until the panel is read again

	// The factory sounds, copied once from the replica's table: the audio thread
	// reads these arrays only.
	int sounds = 0;
	float soundValue[kMaxSounds][lead2::P_COUNT];
	char soundName[kMaxSounds][9];
	char soundTitle[kMaxSounds][28];  // the replica's own name, for the menu
	int sound = -1;                   // the one called last, -1 = none (the blank panel)

	// What each pad plays while it is down (MIDI notes, -1 = nothing).
	int8_t padNotes[push::kPadCount][kChordNotes];
	bool padDown[push::kPadCount] = {};
	float padPressure[push::kPadCount] = {};
	uint8_t refs[128] = {};       // pads (or the latch) holding each note
	bool latchedNote[128] = {};   // kept by the latch
	bool latch = false;
	theory::Chord lastChord;      // for the voice leading
	int litRow = -1, litCol = -1; // the chord pad played last
	int octave = 0;
	float bend = 0.f;             // the strip, added to the stick of the panel
	bool stripTouched = false, stripWheel = false;
	float stripRest;
	float pressure = 0.f;         // 0..1, the hardest of the pads held
	bool pressureOn = false;      // the pressure moves the wheel (Shift + lower 3)
	// The two lives of the Amt / Arp range knob (see arpKnob()): what it was as
	// the depth of LFO 2 and as the range of the arpeggio, -1 = not known.
	float lfo2Depth = -1.f, arpRangeKept = -1.f;

	// The notes the surface holds, as channels of the engine's cable: a note of
	// the pads or a voice of the driver next door has one each, after those of
	// a real cable. A key struck and let go between two samples is still seen
	// down for one (TAPPED); a key let go is seen up for one before its channel
	// serves again (LIFTED).
	struct Key {
		enum State : uint8_t { FREE, DOWN, TAPPED, LIFTED };
		uint8_t state = FREE;
		bool seen = false;     // the engine has had it down
		float pitch = 0.f;     // volts
		float velocity = 0.f;  // 0..1
	};
	Key key[lead2::kCables];
	int8_t noteKey[128];                // the key of each note the pads hold, -1 = none
	int8_t linkKey[core::kLinkVoices];  // the key of each voice of the driver
	bool linkBass = false;              // the driver's chord was cut down to its bass
	int cable = 0;                      // channels the real cable has

	// Core's clock on the arpeggio.
	int pulse = 0;            // samples the clock stays high
	bool coreClock = false;   // Core stepped the arpeggio at the last sample
	bool voiced = true;       // the engine ran at the last sample

	// The front panel (UI thread on the other side).
	std::atomic<uint64_t> panelKeys{0};        // keys held with the mouse, bit 0 = C2
	std::atomic<float> panelVelocity{1.f};     // of the keys that go down now
	std::atomic<uint64_t> shownKeys{0};        // keys that count, whoever holds them
	float blink = 0.f;                         // the ARP lamp under HOLD

	// What Select and Shift show, and the two-second messages (core/Guide.hpp).
	core::Guide guide;

	// One level of undo: the panel as it was before a sound was called over it
	// (the retouches a call discards). A second Undo puts the sound back.
	struct Undo {
		uint32_t serial = 0;  // one more each time something is kept (Instrument::undoStamp)
		bool armed = false, undone = false;
		float knob[kParams] = {};
		int sound = -1;
		char what[24] = {};
	} undo;
	void keepPanel() {
		for (int i = 0; i < kParams; i++)
			undo.knob[i] = knob[i];
		undo.sound = sound;
		undo.armed = true;
		undo.serial++;
		undo.undone = false;
	}
	void undoPress() {
		if (!undo.armed) {
			guide.say("UNDO: nothing to undo");
			return;
		}
		for (int i = 0; i < kParams; i++) {
			float now = knob[i];
			knob[i] = undo.knob[i];
			undo.knob[i] = now;
		}
		int now = sound;
		sound = undo.sound;
		undo.sound = now;
		undo.undone = !undo.undone;
		panelCount = 0;
		lfo2Depth = arpRangeKept = -1.f;
		guide.say("%s: %s", undo.undone ? "UNDO" : "REDO", undo.what);
	}

	Surface() {
		// The panel opens blank, as the replica's module does: one sawtooth, the
		// filter open, an organ envelope.
		lead2::initialValues(knob);
		knob[kArpDiv] = static_cast<float>(DIV_16);
		lead2::readPanel(knob, patch, controls);
		// The replica's table allocates (a vector): read here, once, on the
		// thread that builds the module.
		for (const lead2::Preset& p : lead2::factoryPresets()) {
			if (sounds >= kMaxSounds)
				break;
			lead2::presetValues(p, soundValue[sounds]);
			// "01_Rolling bass 1": the number is only there to sort the files.
			const char* title = p.file;
			while (*title >= '0' && *title <= '9')
				title++;
			if (*title == '_')
				title++;
			std::snprintf(soundTitle[sounds], sizeof(soundTitle[sounds]), "%s", title);
			std::snprintf(soundName[sounds], sizeof(soundName[sounds]), "%s", title);
			for (const SoundName& n : kSoundNames)
				if (!std::strcmp(n.file, p.file))
					std::snprintf(soundName[sounds], sizeof(soundName[sounds]), "%s", n.name);
			sounds++;
		}
		for (auto& pad : padNotes)
			for (int8_t& n : pad)
				n = -1;
		for (int8_t& k : noteKey)
			k = -1;
		for (int8_t& k : linkKey)
			k = -1;
		stripRest = push::stripValue(8192);
	}

	void setSampleRate(float sr) {
		// The engine starts again with every key up; the keys the surface holds
		// go down again at the next sample.
		if (sr != engine.hostRate)
			engine.setSampleRate(sr);
	}

	// --- the panel ----------------------------------------------------------------
	/// The position of a switch, within its range.
	int position(int id) const {
		if (id == kArpDiv) {
			int d = static_cast<int>(std::lround(knob[id]));
			return d < DIV_8 ? DIV_8 : (d > DIV_32 ? DIV_32 : d);
		}
		return static_cast<int>(lead2::paramValue(id, knob[id]));
	}
	int division() const { return position(kArpDiv); }
	bool mono() const { return position(lead2::P_VOICE_MODE) != lead2::POLY; }
	bool arpOn() const { return position(lead2::P_ARP) != lead2::ARP_OFF; }
	/// The arpeggio plays the keys itself (not ECHO, and a range above OFF), as
	/// the engine decides it (Lead.hpp, process()).
	bool arpRuns() const {
		return arpOn() && position(lead2::P_ARP_MODE) != lead2::ARP_ECHO && lead2::arpRange(knob[lead2::P_LFO2_AMOUNT]) > 0;
	}
	/// One voice and nothing to arpeggiate: of a chord, only one note can sound.
	bool bassOnly() const { return mono() && !arpRuns(); }

	/// A factory sound onto the panel: every param of the replica where the
	/// sound has it (what its Rack preset does), with one Undo for the panel it
	/// replaces. The step of the arpeggio under Core's clock stays.
	void callSound(int n) {
		if (n < 0 || n >= sounds)
			return;
		keepPanel();
		std::snprintf(undo.what, sizeof(undo.what), "sound %d %s", n + 1, soundName[n]);
		for (int i = 0; i < lead2::P_COUNT; i++)
			knob[i] = soundValue[n][i];
		sound = n;
		panelCount = 0;
		lfo2Depth = arpRangeKept = -1.f;
	}
	/// The blank panel, as the module opens.
	void callInit() {
		keepPanel();
		std::snprintf(undo.what, sizeof(undo.what), "blank panel");
		lead2::initialValues(knob);
		sound = -1;
		panelCount = 0;
		lfo2Depth = arpRangeKept = -1.f;
	}

	// --- keys ---------------------------------------------------------------------
	/// A channel for one more note, -1 when the sixteen are taken. Not one the
	/// engine still holds (HOLD, the sustain pedal): that note is to stay.
	int takeKey(float pitch, float velocity) {
		for (int i = 0; i + cable < lead2::kCables; i++) {
			if (key[i].state != Key::FREE || (voiced && engine.held[cable + i]))
				continue;
			key[i].state = Key::DOWN;
			key[i].seen = false;
			key[i].pitch = pitch;
			key[i].velocity = velocity;
			return i;
		}
		return -1;
	}
	void liftKey(int i) {
		if (i < 0 || i >= lead2::kCables || key[i].state != Key::DOWN)
			return;
		key[i].state = key[i].seen ? Key::LIFTED : Key::TAPPED;
	}

	static bool onKeyboard(int note) { return note >= kLowestNote && note <= kHighestNote; }

	void noteOn(int note, float velocity) {
		if (!onKeyboard(note))
			return;
		if (latchedNote[note]) {  // struck again under the latch: it is the pad's now
			latchedNote[note] = false;
			noteOff(note);
		}
		if (refs[note]++ == 0)
			noteKey[note] = static_cast<int8_t>(takeKey(noteVolts(note), velocity));
	}
	void noteOff(int note) {
		if (!onKeyboard(note) || refs[note] == 0)
			return;
		if (--refs[note] == 0) {
			liftKey(noteKey[note]);
			noteKey[note] = -1;
		}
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
	/// Every key of the surface up at once (a reset of the module).
	void forgetKeys() {
		for (int n = 0; n < 128; n++) {
			refs[n] = 0;
			latchedNote[n] = false;
			noteKey[n] = -1;
		}
		for (bool& d : padDown)
			d = false;
		for (float& p : padPressure)
			p = 0.f;
		for (Key& k : key)
			k = Key();
		for (int8_t& k : linkKey)
			k = -1;
		pressure = 0.f;
	}

	/// The note of a keyboard pad, -1 when it is off the MIDI notes.
	int keyNote(int row, int col, const Context& c) const {
		int note = theory::degreePitch(*c.scale, c.root, col + kRowDegrees * row, octave - 1) + 60;
		return onKeyboard(note) ? note : -1;
	}

	void padPress(int row, int col, int value, const Context& c) {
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
			// One voice, no arpeggio: the chord gives its lowest note, the bass.
			int size = bassOnly() && chord.size > 1 ? 1 : chord.size;
			for (int i = 0; i < size && i < kChordNotes; i++) {
				// A note of a chord that falls off the keyboard comes back by octaves.
				int note = chord.pitches[i] + 60;
				while (note < kLowestNote)
					note += 12;
				while (note > kHighestNote)
					note -= 12;
				notes[i] = static_cast<int8_t>(note);
			}
		}
		padDown[index] = true;
		padPressure[index] = 0.f;
		float velocity = padVelocity(value);
		for (int i = 0; i < kChordNotes; i++)
			if (notes[i] >= 0)
				noteOn(notes[i], velocity);
	}

	void padRelease(int row, int col) {
		int index = row * push::kPadCols + col;
		if (!padDown[index])
			return;
		padDown[index] = false;
		padPressure[index] = 0.f;
		for (int i = 0; i < kChordNotes; i++) {
			int note = padNotes[index][i];
			if (note < 0)
				continue;
			if (latch && !latchedNote[note] && refs[note] == 1)
				latchedNote[note] = true;  // the latch keeps it
			else
				noteOff(note);
		}
		hardest();
	}

	/// The pressure the wheel gets: the hardest of the pads held.
	void hardest() {
		pressure = 0.f;
		for (int i = 0; i < push::kPadCount; i++)
			if (padDown[i] && padPressure[i] > pressure)
				pressure = padPressure[i];
	}
	static float pressed(int value) {
		float p = static_cast<float>(value) / 127.f;
		return p <= kPressureFloor ? 0.f : (p >= 1.f ? 1.f : (p - kPressureFloor) / (1.f - kPressureFloor));
	}

	// --- events -------------------------------------------------------------------
	void onEvent(const push::PushEvent& e, const Context& c) {
		using T = push::PushEvent::Type;
		guide.onEvent(e, c.shift);
		switch (e.type) {
			case T::PadDown: padPress(e.row, e.col, e.value, c); break;
			case T::PadUp: padRelease(e.row, e.col); break;
			case T::PadPressure: {
				int index = e.row * push::kPadCols + e.col;
				if (index < push::kPadCount && padDown[index]) {
					padPressure[index] = pressed(e.value);
					hardest();
				}
				break;
			}
			case T::ChannelPressure:
				// One value for the whole Push: every pad held has it.
				for (int i = 0; i < push::kPadCount; i++)
					padPressure[i] = padDown[i] ? pressed(e.value) : 0.f;
				hardest();
				break;
			case T::StripTouch:
				stripTouched = e.down;
				stripWheel = e.down && c.shift;
				if (!e.down)
					bend = 0.f;  // the stick springs back, the wheel stays
				break;
			case T::Strip:
				if (stripWheel)  // Shift + strip: the modulation wheel, from the bottom up
					knob[lead2::P_WHEEL] = e.strip < 0.f ? 0.f : (e.strip > 1.f ? 1.f : e.strip);
				else  // the pitch stick, around the rest position of the strip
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
					const lead2::ParamInfo& info = lead2::paramInfo(kEncoderParam[i]);
					machine::KnobDef k{"", info.min, info.max, info.initial, false};
					knob[kEncoderParam[i]] = machine::nudge(k, knob[kEncoderParam[i]], e.delta, c.shift);
					panelCount = 0;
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

	/// A switch of the panel, one position further and round again: what a
	/// press on its button does on the machine.
	void cycle(int id) {
		const lead2::ParamInfo& info = lead2::paramInfo(id);
		int count = static_cast<int>(info.max - info.min) + 1;
		knob[id] = info.min + static_cast<float>((position(id) - static_cast<int>(info.min) + 1) % count);
		panelCount = 0;
	}

	/// The Amt / Arp range knob has two jobs on the machine: the depth of LFO 2,
	/// and the range of the arpeggio while ARP is lit [Manual p.49]. The ARP
	/// button of the Push gives each job its own setting. Switching the
	/// arpeggio on puts the depth aside and brings the range back: the one it
	/// had, or one octave when that is OFF, so that the button is heard.
	/// Switching it off brings the depth back, so that a range is not left
	/// behind as a vibrato. `was`: the arpeggio was on before the press.
	void arpKnob(bool was) {
		bool now = arpOn();
		float& k = knob[lead2::P_LFO2_AMOUNT];
		if (now && !was) {
			lfo2Depth = k;
			if (arpRangeKept >= 0.f)
				k = arpRangeKept;
			if (lead2::arpRange(k) == 0)
				k = kRangeStep;
		}
		else if (!now && was) {
			arpRangeKept = k;
			k = lfo2Depth >= 0.f ? lfo2Depth : 0.f;
		}
	}

	void lowerDown(int index, bool shift) {
		if (shift) {
			switch (index) {
				case kLowerWheel: cycle(lead2::P_WHEEL_DEST); break;
				case kLowerAuto: cycle(lead2::P_AUTO); break;
				case kLowerPressure: pressureOn = !pressureOn; break;
				case kLowerRange:
					// The knob on its next mark: 1, 2, 3, 4 octaves, OFF (with
					// ECHO: 2, 3, 5, 6 repeats, none). It is the depth of LFO 2
					// while ARP is off: left alone then.
					if (arpOn()) {
						knob[lead2::P_LFO2_AMOUNT] = kRangeStep * static_cast<float>((lead2::arpRange(knob[lead2::P_LFO2_AMOUNT]) + 1) % 5);
						panelCount = 0;
					}
					else
						guide.say("ARP RANGE: ARP is off");
					break;
				case kLowerVelocity: cycle(lead2::P_VELOCITY); break;
				case kLowerTrack: cycle(lead2::P_KBD_TRACK); break;
				default: break;
			}
			return;
		}
		switch (index) {
			case L_LATCH:
				latch = !latch;
				if (!latch)
					releaseLatched();
				break;
			case L_MODE: cycle(lead2::P_VOICE_MODE); break;
			case L_UNISON: cycle(lead2::P_UNISON); break;
			case L_RESET: cycle(lead2::P_PHASE_RESET); break;
			case L_ARP: {
				bool was = arpOn();
				cycle(lead2::P_ARP);
				arpKnob(was);
				break;
			}
			case L_ARPMODE: cycle(lead2::P_ARP_MODE); break;
			case L_DIST: cycle(lead2::P_DISTORTION); break;
			default: cycle(lead2::P_FILTER_TYPE); break;
		}
	}

	void sceneDown(int index, bool shift) {
		if (!shift) {
			if (index < sounds)
				callSound(index);
		}
		else if (index < kSceneMore) {
			if (kSceneSounds + index < sounds)
				callSound(kSceneSounds + index);
		}
		else if (index == kSceneInit)
			callInit();
		else
			knob[kArpDiv] = static_cast<float>(index - kSceneDivision);
	}

	// --- clock --------------------------------------------------------------------
	/// One 24 ppqn tick of Push Core: a step of the arpeggio when it is due.
	void onTick(int64_t tick, const Context& c) {
		if (!stepDue(tick, c.swing, division()))
			return;
		// A millisecond: long enough for the engine's Schmitt trigger at any
		// rate, far shorter than the shortest step.
		int samples = static_cast<int>(engine.hostRate * 0.001f);
		pulse = samples < 1 ? 1 : samples;
	}

	/// Core went back to the start: the arpeggio too, on its first note. The
	/// engine has no reset input; this is the state it clears itself when every
	/// key is let go (Lead.hpp, process()).
	void onTransportReset() {
		pulse = 0;
		engine.arpPos = -1;
		engine.arpDirection = 1;
	}

	// --- front panel ------------------------------------------------------------
	/// The lamps of the panel, as the replica's module lights them (Lead2.cpp,
	/// updateLights): one light per position, or two together for the positions
	/// printed between two lights. `seconds`: the time since the last call.
	void lamps(float seconds, bool* lamp) {
		blink += seconds;
		if (blink >= 0.4f)
			blink -= 0.4f;
		auto light = [&](int first, int count, int bits) {
			for (int i = 0; i < count; i++)
				lamp[first + i] = (bits >> i) & 1;
		};
		// Three lights for five positions: top, top two, middle, bottom two, bottom.
		static const int five[5] = {1, 3, 2, 6, 4};
		light(LAMP_LFO1_WAVE, 3, five[position(lead2::P_LFO1_WAVE)]);
		light(LAMP_LFO1_DEST, 3, five[position(lead2::P_LFO1_DEST)]);
		int arp = position(lead2::P_ARP);
		// "The indicator over the button blinks to indicate that Arpeggio Hold is
		// activated" [Manual p.50].
		light(LAMP_ARP, 1, arp == lead2::ARP_ON || (arp == lead2::ARP_HOLD && blink < 0.2f));
		if (arp == lead2::ARP_OFF) {
			static const int dest[4] = {1, 2, 4, 0};
			light(LAMP_LFO2, 3, dest[position(lead2::P_LFO2_DEST)]);
		}
		else {
			// UP, DOWN, both; RND is the two upper lights, ECHO the top one.
			static const int mode[5] = {2, 4, 6, 3, 1};
			light(LAMP_LFO2, 3, mode[position(lead2::P_ARP_MODE)]);
		}
		static const int envelope[4] = {0, 1, 3, 2};
		light(LAMP_MENV, 2, envelope[position(lead2::P_M_DEST)]);
		light(LAMP_OSC1, 4, 1 << position(lead2::P_OSC1_WAVE));
		light(LAMP_OSC2, 4, 1 << position(lead2::P_OSC2_WAVE));
		// "The LED above the knob lights up when the tuning is in perfect octaves"
		// [Manual p.38].
		light(LAMP_OCT, 1, position(lead2::P_SEMITONES) % 12 == 0);
		light(LAMP_OSC2_KBD, 1, position(lead2::P_OSC2_KBD));
		light(LAMP_SYNC, 1, position(lead2::P_SYNC) & 1);
		light(LAMP_RING, 1, position(lead2::P_SYNC) >> 1);
		// HP 24, LP 24, LP 12 from the top; BP and NOTCH + LP are pairs.
		static const int type[5] = {4, 2, 1, 3, 6};
		light(LAMP_FILTER, 3, type[position(lead2::P_FILTER_TYPE)]);
		light(LAMP_VELOCITY, 1, position(lead2::P_VELOCITY));
		// 2/3 above 1/3; FULL is both.
		static const int track[4] = {0, 2, 1, 3};
		light(LAMP_KBD, 2, track[position(lead2::P_KBD_TRACK)]);
		light(LAMP_DISTORTION, 1, position(lead2::P_DISTORTION));
		light(LAMP_UNISON, 1, position(lead2::P_UNISON));
		light(LAMP_MODE, 3, 1 << position(lead2::P_VOICE_MODE));
		light(LAMP_AUTO, 1, position(lead2::P_AUTO));
		light(LAMP_OCT_SHIFT, 5, 1 << (position(lead2::P_OCT_SHIFT) + 2));
		light(LAMP_WHEEL, 3, five[position(lead2::P_WHEEL_DEST)]);
	}

	/// The keys of the panel let go (a reset of the module).
	void releasePanelKeys() { panelKeys.store(0, std::memory_order_relaxed); }

	/// The module was reset: nothing held, no sound called. The params go back
	/// to their defaults by themselves.
	void reset() {
		releasePanelKeys();
		engine.reset();
		forgetKeys();
		latch = false;
		lastChord = theory::Chord();
		litRow = litCol = -1;
		bend = 0.f;
		pulse = 0;
		sound = -1;
		panelCount = 0;
		lfo2Depth = arpRangeKept = -1.f;
	}

	/// The Push went to another instrument: the pads are released, what the
	/// latch (or HOLD) keeps stays.
	void releaseAll() {
		for (int row = 0; row < push::kPadRows; row++)
			for (int col = 0; col < push::kPadCols; col++)
				padRelease(row, col);
		bend = 0.f;
		pressure = 0.f;
		stripTouched = stripWheel = false;
		guide.release();
	}

	// --- audio --------------------------------------------------------------------
	/// The voices of the driver next door as keys. A voice whose pitch moves
	/// while its gate stays up keeps its channel: the engine plays it legato,
	/// as it plays the tied notes of a cable.
	void takeLink(const In& in) {
		bool driven = in.linked;
		bool bass = driven && bassOnly();
		if (bass != linkBass) {  // the chord and its bass do not share their keys
			linkBass = bass;
			for (int8_t& k : linkKey) {
				liftKey(k);
				k = -1;
			}
		}
		const core::NoteFrame& f = in.link;
		int channels = f.channels < 0 ? 0 : (f.channels > core::kLinkVoices ? core::kLinkVoices : f.channels);
		// The lowest voice that is up, when only one note can sound.
		int low = -1;
		if (bass)
			for (int v = 0; v < channels; v++)
				if (f.gate[v] >= 1.f && (low < 0 || f.pitch[v] < f.pitch[low]))
					low = v;
		for (int v = 0; v < core::kLinkVoices; v++) {
			int from = bass ? (v == 0 ? low : -1) : v;
			bool gate = driven && from >= 0 && from < channels && f.gate[from] >= 1.f;
			int8_t& k = linkKey[v];
			if (!gate) {
				liftKey(k);
				k = -1;
			}
			else if (k < 0)
				k = static_cast<int8_t>(takeKey(f.pitch[from], f.vel[from]));
			else
				key[k].pitch = f.pitch[from];
		}
	}

	Out process(const In& in, const Context& c, bool voiceOn = true) {
		Out out;
		guide.advance(1.f / engine.hostRate);
		if (--panelCount <= 0) {
			panelCount = kPanelDivision;
			lead2::readPanel(knob, patch, controls);
		}
		if (!voiceOn) {
			// The engine does not run: it is left silent, with nothing held.
			if (voiced) {
				engine.reset();
				shownKeys.store(0, std::memory_order_relaxed);
			}
			voiced = false;
			pulse = 0;
			coreClock = false;
		}
		int n = in.jacks.channels;
		n = n < 0 ? 0 : (n > lead2::kCables ? lead2::kCables : n);
		// A cable plugged, unplugged or wider: the keys of the surface move to
		// other channels. They are all up for this sample, so that each note is
		// struck again where it now is instead of sliding into its neighbour.
		bool moved = n != cable;
		cable = n;
		takeLink(in);

		lead2::Inputs ei = in.jacks;
		ei.channels = cable;
		// Every note of the surface has a velocity of its own: those of a cable
		// without a VELOCITY cable are full, as the engine plays them.
		if (!ei.velocityOn)
			for (int ch = 0; ch < cable; ch++)
				ei.velocity[ch] = 10.f;
		ei.velocityOn = true;
		for (int i = 0; i + cable < lead2::kCables; i++) {
			Key& k = key[i];
			int ch = cable + i;
			bool down = (k.state == Key::DOWN && !moved) || k.state == Key::TAPPED;
			ei.gate[ch] = down ? 10.f : 0.f;
			ei.pitch[ch] = k.pitch;
			ei.velocity[ch] = 10.f * k.velocity;
			if (down) {
				k.seen = true;
				ei.channels = ch + 1;
			}
			// The engine sees a key up for one sample before its channel is free.
			if (k.state == Key::LIFTED)
				k.state = Key::FREE;
			else if (k.state == Key::TAPPED)
				k.state = Key::LIFTED;
		}
		ei.keys = panelKeys.load(std::memory_order_relaxed);
		ei.keyVelocity = panelVelocity.load(std::memory_order_relaxed);
		// The pressure of the pads is the control pedal, which doubles the wheel.
		if (pressureOn)
			ei.pedal = lead2::sane(ei.pedal) + 10.f * pressure;
		// Core's clock is a plug in ARP CLOCK while the arpeggio is on; a real
		// cable there wins.
		coreClock = voiceOn && c.running && !ei.clockOn && arpOn();
		if (coreClock) {
			ei.clockOn = true;
			ei.clock = pulse > 0 ? 10.f : 0.f;
		}
		if (pulse > 0)
			pulse--;
		if (!voiceOn)
			return out;
		voiced = true;

		// The strip moves the stick from where the panel holds it.
		lead2::Controls ctl = controls;
		ctl.bend = lead2::clampf(controls.bend + bend, -1.f, 1.f);
		lead2::Outputs eo;
		engine.process(patch, ctl, ei, eo);
		out.left = eo.left;
		out.right = eo.right;
		out.voices = eo.sounding;
		out.arpStep = eo.arpStep;
		if (panelCount == kPanelDivision)
			showKeys();
		return out;
	}

	/// The note of a key the engine holds, as a MIDI number.
	int heldNote(int i) const {
		return static_cast<int>(std::lround(engine.keyPitch[i] * 12.f)) + 60;
	}
	/// For the panel: the keys that count, whoever holds them (pads, the latch,
	/// HOLD, a cable, a Chords next door, the mouse), on its 49 keys.
	void showKeys() {
		uint64_t shown = 0;
		for (int i = 0; i < lead2::kKeys; i++) {
			if (!engine.held[i])
				continue;
			int k = heldNote(i) - kLowestPanelNote;
			if (k >= 0 && k < kPanelKeys)
				shown |= uint64_t(1) << k;
		}
		shownKeys.store(shown, std::memory_order_relaxed);
	}

	// --- Push view ----------------------------------------------------------------
	/// A time of the engine in the eight characters of a column.
	static void timeText(char* buf, size_t size, float seconds) {
		if (seconds < 0.00995f)
			std::snprintf(buf, size, "%.1f ms", static_cast<double>(seconds * 1000.f));
		else if (seconds < 0.9995f)
			std::snprintf(buf, size, "%.0f ms", static_cast<double>(seconds * 1000.f));
		else
			std::snprintf(buf, size, "%.1f s", static_cast<double>(seconds));
	}
	/// What an encoder of the first page reads: hertz and seconds where the
	/// engine has them, 0 to 10 over the travel elsewhere.
	void valueText(int id, char* buf, size_t size) const {
		float v = lead2::paramValue(id, knob[id]);
		switch (id) {
			case lead2::P_FREQUENCY: {
				float hz = lead2::cutoffHz(v * lead2::kCutoffSteps);
				std::snprintf(buf, size, hz < 999.5f ? "%.0f Hz" : "%.1fkHz", static_cast<double>(hz < 999.5f ? hz : hz / 1000.f));
				break;
			}
			case lead2::P_F_DECAY:
			case lead2::P_A_DECAY:
			case lead2::P_A_RELEASE:
				timeText(buf, size, lead2::envSeconds(v));
				break;
			case lead2::P_PORTAMENTO:
				if (v > 0.f)
					timeText(buf, size, lead2::glideSeconds(v));
				else
					std::snprintf(buf, size, "off");
				break;
			default:
				std::snprintf(buf, size, "%.1f", static_cast<double>(v * 10.f));
				break;
		}
	}

	void render(core::Canvas& cv, const Context& c) const {
		using push::PushColor;
		using push::Led;
		using push::ButtonColor;
		// The notes that count: what the pads hold now, and every key the engine
		// has down or keeps.
		bool on[128] = {};
		for (int n = 0; n < 128; n++)
			on[n] = refs[n] > 0;
		for (int i = 0; i < lead2::kKeys; i++)
			if (engine.held[i]) {
				int n = heldNote(i);
				if (n >= 0 && n < 128)
					on[n] = true;
			}
		for (int row = 0; row < kKeyRows; row++)
			for (int col = 0; col < push::kPadCols; col++) {
				int degree = theory::floorMod(col + kRowDegrees * row, c.scale->size);
				int note = keyNote(row, col, c);
				if (note < 0) {  // off the MIDI notes
					cv.setPad(row, col, PushColor::Off);
					continue;
				}
				cv.setPad(row, col, on[note] ? PushColor::White : degree == 0 ? kHue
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
		// Five positions on four colours: the display says which, at each press.
		static const ButtonColor kFive[5] = {ButtonColor::Green, ButtonColor::Yellow, ButtonColor::Amber, ButtonColor::Red, ButtonColor::Red};
		static const ButtonColor kFilter[5] = {ButtonColor::Green, ButtonColor::Yellow, ButtonColor::Red, ButtonColor::Amber, ButtonColor::Amber};
		auto sw = [&](int i, bool lit, ButtonColor color) { cv.setLower(i, lit ? color : ButtonColor::Amber, lit ? Led::Full : Led::Dim); };
		int arp = position(lead2::P_ARP);
		if (c.shift) {
			for (int i = 0; i < push::kRowButtons; i++)
				cv.setLower(i, ButtonColor::Off, Led::Dim);
			cv.setLower(kLowerWheel, kFive[position(lead2::P_WHEEL_DEST)], Led::Full);
			sw(kLowerAuto, position(lead2::P_AUTO) != 0, ButtonColor::Green);
			sw(kLowerPressure, pressureOn, ButtonColor::Green);
			if (arp != lead2::ARP_OFF)
				sw(kLowerRange, lead2::arpRange(knob[lead2::P_LFO2_AMOUNT]) > 0, ButtonColor::Green);
			sw(kLowerVelocity, position(lead2::P_VELOCITY) != 0, ButtonColor::Green);
			int track = position(lead2::P_KBD_TRACK);
			sw(kLowerTrack, track != 0, kThree[(track + 2) % 3]);
		}
		else {
			sw(L_LATCH, latch, ButtonColor::Green);
			// Green = poly, yellow = legato, red = mono.
			cv.setLower(L_MODE, kThree[position(lead2::P_VOICE_MODE)], Led::Full);
			sw(L_UNISON, position(lead2::P_UNISON) != 0, ButtonColor::Green);
			sw(L_RESET, position(lead2::P_PHASE_RESET) != 0, ButtonColor::Green);
			// Green = on, yellow = hold.
			sw(L_ARP, arp != lead2::ARP_OFF, arp == lead2::ARP_HOLD ? ButtonColor::Yellow : ButtonColor::Green);
			cv.setLower(L_ARPMODE, kFive[position(lead2::P_ARP_MODE)], arp != lead2::ARP_OFF ? Led::Full : Led::Dim);
			sw(L_DIST, position(lead2::P_DISTORTION) != 0, ButtonColor::Red);
			cv.setLower(L_FILTER, kFilter[position(lead2::P_FILTER_TYPE)], Led::Full);
		}
		if (c.shift) {
			for (int i = 0; i < push::kSceneButtons; i++) {
				if (i < kSceneMore) {
					int n = kSceneSounds + i;
					if (n >= sounds)
						cv.setScene(i, ButtonColor::Off, Led::Dim);
					else
						cv.setScene(i, n == sound ? ButtonColor::Green : ButtonColor::Amber, n == sound ? Led::Full : Led::Dim);
				}
				else if (i == kSceneInit)
					cv.setScene(i, ButtonColor::Red, Led::Dim);
				else {
					bool lit = i - kSceneDivision == division();
					cv.setScene(i, lit ? ButtonColor::Yellow : ButtonColor::Amber, lit ? Led::Full : Led::Dim);
				}
			}
		}
		else {
			for (int i = 0; i < push::kSceneButtons; i++) {
				if (i >= sounds)
					cv.setScene(i, ButtonColor::Off, Led::Dim);
				else
					cv.setScene(i, i == sound ? ButtonColor::Green : ButtonColor::Amber, i == sound ? Led::Full : Led::Dim);
			}
		}
		machine::drawHeld(cv, push::Button::Shift, c.shift);
		machine::drawHeld(cv, push::Button::OctaveDown, octave < 0);
		machine::drawHeld(cv, push::Button::OctaveUp, octave > 0);
		cv.setButton(push::Button::Undo, undo.armed ? Led::Dim : Led::Off);

		char buf[40];
		static const char* const kModeNames[3] = {"poly", "legato", "mono"};
		static const char* const kArpModes[5] = {"up", "dn", "u/d", "rnd", "echo"};
		cv.setBlock(0, 0, "Nord Lead 2");
		std::snprintf(buf, sizeof(buf), "%s%s", sound >= 0 ? soundName[sound] : "blank", latch ? "  latch" : "");
		cv.setBlock(0, 1, buf);
		std::snprintf(buf, sizeof(buf), "%s%s%s", kModeNames[position(lead2::P_VOICE_MODE)],
		              position(lead2::P_UNISON) ? " uni" : "", position(lead2::P_PHASE_RESET) ? " reset" : "");
		cv.setBlock(0, 2, buf);
		const char* step = c.running ? kDivisionNames[division()] : "free";
		int mode = position(lead2::P_ARP_MODE);
		if (arp == lead2::ARP_OFF)
			std::snprintf(buf, sizeof(buf), "arp off  oct %+d", octave);
		else if (mode == lead2::ARP_ECHO)
			std::snprintf(buf, sizeof(buf), "echo x%d %s %+d", lead2::echoRepeats(knob[lead2::P_LFO2_AMOUNT]), step, octave);
		else
			std::snprintf(buf, sizeof(buf), "%s %s %d %s %+d", arp == lead2::ARP_HOLD ? "hold" : "arp", kArpModes[mode],
			              lead2::arpRange(knob[lead2::P_LFO2_AMOUNT]), step, octave);
		cv.setBlock(0, 3, buf);
		for (int i = 0; i < push::kEncoders; i++) {
			cv.setColumn(1, i, kEncoderLabels[i]);
			valueText(kEncoderParam[i], buf, push::kDisplayColumnWidth + 1);
			cv.setColumn(2, i, buf);
		}
		guide.apply(cv, c.shift, [&](core::Legend& l, bool shiftLayer) { legend(l, shiftLayer, c); });
	}

	/// The names of the buttons (Select held, Shift held: core/Guide.hpp).
	void legend(core::Legend& l, bool shiftLayer, const Context& c) const {
		static const char* const kOnOff[2] = {"off", "on"};
		static const char* const kModes[3] = {"poly", "legato", "mono"};
		static const char* const kArp[3] = {"off", "on", "hold"};
		static const char* const kArpModes[5] = {"up", "down", "up/down", "random", "echo"};
		static const char* const kFilters[5] = {"LP 12", "LP 24", "HP 24", "BP", "NOTCH+LP"};
		static const char* const kWheel[5] = {"morph", "LFO 1", "osc 2", "FM", "filter"};
		static const char* const kTrack[4] = {"off", "1/3", "2/3", "full"};
		char name[9];
		if (shiftLayer) {
			l.setLower(kLowerWheel, "WHEEL TO", kWheel[position(lead2::P_WHEEL_DEST)]);
			l.setLower(kLowerAuto, "AUTO", kOnOff[position(lead2::P_AUTO)]);
			l.setLower(kLowerPressure, "PRESSURE", pressureOn ? "wheel" : "off");
			if (!arpOn())
				l.setLower(kLowerRange, "ARP RNGE", "(no arp)");
			else if (position(lead2::P_ARP_MODE) == lead2::ARP_ECHO)
				l.setLowerF(kLowerRange, "ARP RNGE", "x%d", lead2::echoRepeats(knob[lead2::P_LFO2_AMOUNT]));
			else if (lead2::arpRange(knob[lead2::P_LFO2_AMOUNT]) > 0)
				l.setLowerF(kLowerRange, "ARP RNGE", "%d oct", lead2::arpRange(knob[lead2::P_LFO2_AMOUNT]));
			else
				l.setLower(kLowerRange, "ARP RNGE", "off");
			l.setLower(kLowerVelocity, "VELOCITY", kOnOff[position(lead2::P_VELOCITY)]);
			l.setLower(kLowerTrack, "KBD TRK", kTrack[position(lead2::P_KBD_TRACK)]);
			for (int i = 0; i < kSceneMore; i++)
				if (kSceneSounds + i < sounds)
					l.setScene(i, soundName[kSceneSounds + i], kSceneSounds + i == sound ? "on" : "");
			l.setScene(kSceneInit, "BLANK", "");
			for (int d = 0; d < 3; d++) {
				std::snprintf(name, sizeof(name), "ARP %s", kDivisionNames[d]);
				l.setScene(kSceneDivision + d, name, d == division() ? (c.running ? "on" : "(stop)") : "");
			}
			return;
		}
		l.setLower(L_LATCH, "LATCH", kOnOff[latch ? 1 : 0]);
		l.setLower(L_MODE, "MODE", kModes[position(lead2::P_VOICE_MODE)]);
		l.setLower(L_UNISON, "UNISON", kOnOff[position(lead2::P_UNISON)]);
		l.setLower(L_RESET, "PH RESET", kOnOff[position(lead2::P_PHASE_RESET)]);
		l.setLower(L_ARP, "ARP", kArp[position(lead2::P_ARP)]);
		l.setLower(L_ARPMODE, "ARP MODE", kArpModes[position(lead2::P_ARP_MODE)]);
		l.setLower(L_DIST, "DISTORT", kOnOff[position(lead2::P_DISTORTION)]);
		l.setLower(L_FILTER, "FILTER", kFilters[position(lead2::P_FILTER_TYPE)]);
		for (int i = 0; i < push::kSceneButtons && i < sounds; i++)
			l.setScene(i, soundName[i], i == sound ? "on" : "");
	}

	void status(char* buf, size_t size) const {
		static const char* const kModeNames[3] = {"poly", "legato", "mono"};
		std::snprintf(buf, size, "%s  %s%s%s  %d voices%s", sound >= 0 ? soundName[sound] : "blank",
		              kModeNames[position(lead2::P_VOICE_MODE)], position(lead2::P_UNISON) ? " uni" : "", arpOn() ? " arp" : "",
		              engine.sounding(), latch ? "  latch" : "");
	}
};


// --- the Device button: the pages of controls after the first one ---------------
// Plain data (core/Device.hpp): for each encoder of a page, the Rack param of
// the module it turns, a name of eight characters at most and how the value
// reads. The first page is the one above. The replica's params are in the
// order of these pages (Panel.hpp): a page is eight params in a row, but for
// the last ones.
namespace device {

using namespace core;
constexpr int kRackParams = kParams;  // the module's params are this list (NordLead.cpp)
constexpr int M = lead2::P_MORPH;     // the morph range of each knob, in lead2::Knob order
constexpr const char* kOnOff = "OFF|ON";

constexpr DevicePage kPages[] = {
	{"OSC", {
		{lead2::P_OSC1_WAVE, "Osc1Wav", DEV_SWITCH, "SINE|TRI|SAW|PULSE"}, {lead2::P_OSC2_WAVE, "Osc2Wav", DEV_SWITCH, "TRI|SAW|PULSE|NOISE"},
		{lead2::P_SEMITONES, "Semitone", DEV_NUMBER, nullptr}, {lead2::P_FINE_TUNE, "Fine", DEV_BIPOLAR, nullptr},
		{lead2::P_FM_AMOUNT, "FM Amt", DEV_DIAL, nullptr}, {lead2::P_PULSE_WIDTH, "PulseW", DEV_DIAL, nullptr},
		{lead2::P_MIX, "Mix", DEV_DIAL, nullptr}, {lead2::P_SYNC, "Sync", DEV_SWITCH, "OFF|SYNC|RING|SYNC+RNG"}}},
	{"FILTER", {
		{lead2::P_FILTER_TYPE, "Type", DEV_SWITCH, "LP 12|LP 24|HP 24|BP|NOTCH+LP"}, {lead2::P_FREQUENCY, "Freq", DEV_DIAL, nullptr},
		{lead2::P_RESONANCE, "Reso", DEV_DIAL, nullptr}, {lead2::P_ENV_AMOUNT, "Env Amt", DEV_DIAL, nullptr},
		{lead2::P_KBD_TRACK, "Kbd Trk", DEV_SWITCH, "OFF|1/3|2/3|FULL"}, {lead2::P_VELOCITY, "Veloc", DEV_SWITCH, kOnOff},
		{lead2::P_DISTORTION, "Distort", DEV_SWITCH, kOnOff}, {lead2::P_OSC2_KBD, "Osc2 Kbd", DEV_SWITCH, kOnOff}}},
	{"ENVELOPES", {
		{lead2::P_F_ATTACK, "F Attack", DEV_DIAL, nullptr}, {lead2::P_F_DECAY, "F Decay", DEV_DIAL, nullptr},
		{lead2::P_F_SUSTAIN, "F Sustn", DEV_DIAL, nullptr}, {lead2::P_F_RELEASE, "F Rel", DEV_DIAL, nullptr},
		{lead2::P_A_ATTACK, "A Attack", DEV_DIAL, nullptr}, {lead2::P_A_DECAY, "A Decay", DEV_DIAL, nullptr},
		{lead2::P_A_SUSTAIN, "A Sustn", DEV_DIAL, nullptr}, {lead2::P_A_RELEASE, "A Rel", DEV_DIAL, nullptr}}},
	{"MODENV+LFO", {
		{lead2::P_M_ATTACK, "M Attack", DEV_DIAL, nullptr}, {lead2::P_M_DECAY, "M Decay", DEV_DIAL, nullptr},
		{lead2::P_M_AMOUNT, "M Amount", DEV_BIPOLAR, nullptr}, {lead2::P_M_DEST, "M Dest", DEV_SWITCH, "OFF|FM|PW|OSC 2"},
		{lead2::P_LFO1_RATE, "LFO1Rate", DEV_DIAL, nullptr}, {lead2::P_LFO1_AMOUNT, "LFO1Amt", DEV_DIAL, nullptr},
		{lead2::P_LFO1_WAVE, "LFO1Wave", DEV_SWITCH, "SOFT RND|SQUARE|TRIANGLE|SAW|RANDOM"},
		{lead2::P_LFO1_DEST, "LFO1Dest", DEV_SWITCH, "FM|OSC 1+2|OSC 2|FILTER|PW"}}},
	{"LFO2+VOICE", {
		{lead2::P_LFO2_RATE, "L2/ArpRt", DEV_DIAL, nullptr}, {lead2::P_LFO2_AMOUNT, "L2Range", DEV_DIAL, nullptr},
		{lead2::P_LFO2_DEST, "LFO2Dest", DEV_SWITCH, "OSC 1+2|AMP|FILTER|OFF"}, {lead2::P_ARP, "Arp", DEV_SWITCH, "OFF|ON|HOLD"},
		{lead2::P_ARP_MODE, "Arp Mode", DEV_SWITCH, "UP|DOWN|UP/DOWN|RANDOM|ECHO"},
		{lead2::P_VOICE_MODE, "VoiceMd", DEV_SWITCH, "POLY|LEGATO|MONO"},
		{lead2::P_UNISON, "Unison", DEV_SWITCH, kOnOff}, {lead2::P_PORTAMENTO, "Porta", DEV_DIAL, nullptr}}},
	{"PERFORM", {
		{lead2::P_AUTO, "PortAuto", DEV_SWITCH, "ALWAYS|LEGATO"}, {lead2::P_OCT_SHIFT, "OctShft", DEV_SWITCH, "-2|-1|0|+1|+2"},
		{lead2::P_WHEEL_DEST, "Wheel To", DEV_SWITCH, "MORPH|LFO 1|OSC 2|FM|FILTER"}, {lead2::P_GAIN, "Gain", DEV_DIAL, nullptr},
		{lead2::P_MASTER, "Master", DEV_DIAL, nullptr}, {lead2::P_WHEEL, "Wheel", DEV_DIAL, nullptr},
		{kArpDiv, "ArpClock", DEV_SWITCH, "1/8|1/16|1/32"}, {lead2::P_PHASE_RESET, "PhaseRst", DEV_SWITCH, kOnOff}}},
	// Velocity / morph: how far each knob moves at full velocity, or with the
	// wheel at the top when the wheel is on MORPH.
	{"MORPH OSC", {
		{M + lead2::K_SEMI, "M Semi", DEV_BIPOLAR, nullptr}, {M + lead2::K_FINE, "M Fine", DEV_BIPOLAR, nullptr},
		{M + lead2::K_MIX, "M Mix", DEV_BIPOLAR, nullptr}, {M + lead2::K_CUTOFF, "M Freq", DEV_BIPOLAR, nullptr},
		{M + lead2::K_RES, "M Reso", DEV_BIPOLAR, nullptr}, {M + lead2::K_ENV_AMT, "MEnvAmt", DEV_BIPOLAR, nullptr},
		{M + lead2::K_PW, "M PW", DEV_BIPOLAR, nullptr}, {M + lead2::K_FM, "M FM", DEV_BIPOLAR, nullptr}}},
	{"MORPH ENV", {
		{M + lead2::K_F_ATTACK, "M F Att", DEV_BIPOLAR, nullptr}, {M + lead2::K_F_DECAY, "M F Dec", DEV_BIPOLAR, nullptr},
		{M + lead2::K_F_SUSTAIN, "M F Sus", DEV_BIPOLAR, nullptr}, {M + lead2::K_F_RELEASE, "M F Rel", DEV_BIPOLAR, nullptr},
		{M + lead2::K_A_ATTACK, "M A Att", DEV_BIPOLAR, nullptr}, {M + lead2::K_A_DECAY, "M A Dec", DEV_BIPOLAR, nullptr},
		{M + lead2::K_A_SUSTAIN, "M A Sus", DEV_BIPOLAR, nullptr}, {M + lead2::K_A_RELEASE, "M A Rel", DEV_BIPOLAR, nullptr}}},
	{"MORPH MOD", {
		{M + lead2::K_PORTAMENTO, "M Porta", DEV_BIPOLAR, nullptr}, {M + lead2::K_GAIN, "M Gain", DEV_BIPOLAR, nullptr},
		{M + lead2::K_M_ATTACK, "M M Att", DEV_BIPOLAR, nullptr}, {M + lead2::K_M_DECAY, "M M Dec", DEV_BIPOLAR, nullptr},
		{M + lead2::K_M_AMOUNT, "M M Amt", DEV_BIPOLAR, nullptr}, {M + lead2::K_L1_RATE, "ML1Rate", DEV_BIPOLAR, nullptr},
		{M + lead2::K_L1_AMOUNT, "M L1 Amt", DEV_BIPOLAR, nullptr}, {M + lead2::K_L2_RATE, "ML2Rate", DEV_BIPOLAR, nullptr}}},
	// The System menu of the machine, and the twenty-fifth morph range.
	{"SYSTEM", {
		{lead2::P_UNISON_DETUNE, "UniDetun", DEV_NUMBER, nullptr},
		{lead2::P_BEND_RANGE, "BendRng", DEV_SWITCH, "1|2|3|4|7|10|12|24|48"},
		{lead2::P_TUNE, "Tune", DEV_NUMBER, nullptr}, {lead2::P_OUT_MODE, "OutMode", DEV_SWITCH, "AUTO|MONO|STEREO"},
		{M + lead2::K_L2_AMOUNT, "M L2 Amt", DEV_BIPOLAR, nullptr}, kDeviceNone, kDeviceNone, kDeviceNone}},
};
constexpr DeviceMap kMap = {kPages, sizeof(kPages) / sizeof(kPages[0])};

}  // namespace device

}  // namespace pushnordlead
