#pragma once
// Push Jupiter-8 — the Roland Jupiter-8 played from the Push: pads first, then
// its arpeggiator and the unison basses. Pure C++17, no Rack dependency:
// tests/test_jupiter8.cpp drives it with the host compiler.
//
// The sound is the engine of the Jupiter 8 replica. Voice.hpp, Jupiter.hpp and
// Panel.hpp in this folder are copies of
// "Desktop\machines vcv\JUPITER8\src\dsp\", unchanged, and must be kept in
// sync with it (see ../README.txt, `make machines-check`); presets.hpp is its
// tools\presets.hpp, unchanged too: the eleven factory presets; Layout.hpp is
// its src\Layout.hpp, for the façade. jupiter8::Engine runs whole: eight voices
// at twice the rate of Rack, the key assigner (SOLO, UNISON, POLY 1, POLY 2),
// HOLD, the arpeggiator, the LFO and its delay, the bender section. The panel
// becomes a sound through jupiter8::readPanel(), as in the replica's module.
//
// One view, split like Chords above Keys (row 0 = bottom):
//   rows 7-4  chords of the mood: column = degree I..VII then I above, row =
//             flavour (plain, wide, seventh, ninth, from the bottom), voice
//             led from the previous chord (theory::buildChord / voiceLead,
//             as Chords, the Juno, the Polysix and the Nord Lead do)
//   rows 3-0  a keyboard in the mood, laid out like Keys (pad = degree col +
//             3 * row, roots lit); the keys that count for the engine (held,
//             latched, kept by HOLD or by the pedal, a cable's) are white
//   lower row    latch | ASSIGN MODE (solo, unison, poly 1, poly 2) | HOLD |
//                PHASE RESET | ARPEGGIO on / off | its mode (up, down, up & down,
//                random) | its range (1 to 4 octaves) | VCF SLOPE
//     + Shift    1 = PORTAMENTO on / off, 2 = VCO-2 SYNC, 3 = the pressure of
//                the pads on the LFO MODULATION pad, 4 = LFO waveform, 5 = which
//                envelope opens the VCF, 6 = PWM mode, 7 = OUTPUT whole / spread,
//                8 = TUNE (while held)
//   scene        the factory presets 1-8
//     + Shift    1-3 = presets 9-11, 5 = the blank panel, 6-8 = the step of
//                the arpeggio under Core's clock: 1/8, 1/16, 1/32
//   encoders     VCF cutoff, Resonance, VCF env mod, ENV-1 decay, ENV-2 attack,
//                ENV-2 decay, ENV-2 release, Voice spread
//   touch strip  the BENDER (springs back); Shift + strip = the LFO MODULATION
//                pad, held while the finger is on the strip, the higher the
//                deeper
//   velocity     nothing: the machine has none
//   pressure     nothing, as on the instrument (its keyboard has no
//                aftertouch); Shift + lower 3 makes it the LFO MODULATION pad
//   Octave -/+   keyboard and chords by octaves, three each way
//
// One voice. In SOLO the engine plays the lowest key held (the machine's own
// priority). A chord has only one note to give there, and the surface takes
// its lowest (the root, which the voice leading keeps at the bottom): a chord
// pad, or a Chords next door, is then a bass line. In UNISON the chord goes in
// whole and the engine shares its eight voices among the keys, as the machine
// does. With the arpeggio running the whole chord is handed over: the arpeggio
// plays it one note at a time.
//
// The notes go in where the replica takes them: the sixteen channels of its
// polyphonic GATE / V/OCT cable (jupiter8::Inputs). The channels of a real
// cable come first, untouched; each note of the pads, and each voice of a
// Chords next door, takes one of the channels after them. For the engine a
// channel is a key of the keyboard, with a voice it takes back when struck
// again and a place in the order the arpeggio plays: so a note has the channel
// it had last, another note the channel that has rested longest, and the keys
// struck together reach the engine in the order they were struck (takeKey(),
// orderFresh()). The keys of the front panel are the engine's own 61
// (`panelKeys`).
//
// The arpeggiator is the engine's, untouched. While Core's transport runs the
// surface puts the engine on its external clock (what the ARP CLOCK switch on
// EXT does) and feeds its ARPEGGIO CLOCK path (jupiter8::Inputs::clock) one
// short pulse per step of Core's 24 ppqn ticks: an eighth, a sixteenth or a
// thirty-second (`kArpDiv`), on the swung grid of sixteenths. A cable in the
// module's own ARPEGGIO CLOCK, with the switch on EXT, wins over Core; with
// the transport stopped the switch decides, as on the replica: INT is the RATE
// slider, EXT the jack.
//
// `knob` is the whole panel, in the order of the replica's Rack params
// (jupiter8::ParamId, Panel.hpp), plus the step of the arpeggio: the module
// binds one Rack param to each entry. The params are the sound: a Push encoder,
// a lower button, a factory preset called and a slider of the façade move the
// same values. The panel is drawn and clicked from the UI thread: what it
// shares with the audio thread are atomics (`panelKeys`, `shownKeys`).
#include "../Machine.hpp"
#include "../../core/Device.hpp"
#include "../../core/Guide.hpp"
#include "../../core/NoteLink.hpp"
#include "presets.hpp"

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace pushjupiter8 {

using machine::Context;

// Every control of the panel as one list: the replica's params under their own
// numbers (jupiter8::P_VCO1_RANGE ... jupiter8::P_TUNE), then what the Push adds.
constexpr int kArpDiv = jupiter8::P_COUNT;  // added: the step of the arpeggio under Core's clock
constexpr int kParams = jupiter8::P_COUNT + 1;

enum Division { DIV_8, DIV_16, DIV_32 };
constexpr const char* kDivisionNames[3] = {"1/8", "1/16", "1/32"};

/// True on the tick where a step of the arpeggio starts (the same rule as the
/// Polysix's and the Nord Lead's arpeggiators). The grid is the sixteenths of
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

/// A MIDI note as the engine's pitch: 1 V/oct, 0 V = C4 (the centre C of the
/// keyboard, with VCO-1 on 8').
inline float noteVolts(int note) {
	return static_cast<float>(note - 60) / 12.f;
}

/// VOLUME as the instrument opens. The replica opens at 7, where one voice
/// gives +/-2.5 V: a triad of the blank panel (a raw sawtooth, the filter open)
/// then peaks at 7.6 V and the five notes of a ninth pad go into the soft knee
/// of the output (10.4 V). At 5.5 the triad is at 4.7 V, where the Juno's is,
/// and the ninth at 6.9 V. A factory preset has its own VOLUME (the replica's 7).
constexpr float kOpenVolume = 0.55f;

/// The panel as the instrument opens: the replica's blank sound, VOLUME lower.
inline void openingValues(float* knob) {
	jupiter8::initialValues(knob);
	knob[jupiter8::P_VOLUME] = kOpenVolume;
}

constexpr int kEncoderParam[push::kEncoders] = {
	jupiter8::P_CUTOFF, jupiter8::P_RESONANCE, jupiter8::P_VCF_ENV, jupiter8::P_D1,
	jupiter8::P_A2, jupiter8::P_D2, jupiter8::P_R2, jupiter8::P_VOICE_SPREAD,
};
constexpr const char* kEncoderLabels[push::kEncoders] = {"Cutoff", "Reso", "VCF Env", "Decay 1", "Attack 2", "Decay 2", "Rel 2", "Spread"};
enum Lower { L_LATCH, L_ASSIGN, L_HOLD, L_RESET, L_ARP, L_ARPMODE, L_RANGE, L_SLOPE };
// With Shift.
constexpr int kLowerPorta = 0, kLowerSync = 1, kLowerPressure = 2, kLowerLfoWave = 3, kLowerEnvSel = 4, kLowerPwm = 5,
              kLowerOutput = 6, kLowerTune = 7;
constexpr int kSceneSounds = push::kSceneButtons;  // scene 1-8: the presets 1-8
constexpr int kSceneMore = 4;                      // Shift + scene 1-4: the presets after the eighth
constexpr int kSceneInit = 4;                      // Shift + scene 5: the blank panel
constexpr int kSceneDivision = 5;                  // Shift + scene 6-8

constexpr int kKeyRows = 4;         // rows 0-3: the keyboard
constexpr int kRowDegrees = 3;      // degrees between two keyboard rows, as in Keys
constexpr int kChordNotes = theory::kMaxChordSize;
constexpr int kMaxOctave = 3;       // the low E of a bass line is two octaves down
constexpr int kLowestNote = 0, kHighestNote = 127;
constexpr push::PushColor kHue = push::PushColor::Sky;
// Chord rows, from row 4 up.
constexpr theory::ChordFlavor kFlavors[4] = {
	theory::ChordFlavor::Basic, theory::ChordFlavor::Wide, theory::ChordFlavor::Seventh, theory::ChordFlavor::Ninth,
};
// The panel is read once every eight samples, as the replica's module reads its
// params (Jupiter8.cpp, panelDivider); a move made from the Push is read at once.
constexpr int kPanelDivision = 8;
// The pressure of the pads: nothing below a fifth of the way, so that a pad
// simply struck does not press the LFO MODULATION pad.
constexpr float kPressureFloor = 0.2f;
// Shift + strip: the LFO MODULATION pad is pressed at least this far while the
// finger is on the strip (the engine takes it as pressed from a tenth up).
constexpr float kStripPadFloor = 0.1f;
// The keys of the front panel: 61 from C2, the engine's own (jupiter8::kPanelKeys).
constexpr int kPanelKeys = jupiter8::kPanelKeys;
constexpr int kLowestPanelNote = 36;

// The factory presets: a name of eight characters for the display, by the file
// name the replica gives each (presets.hpp). A preset the table does not know
// takes the first eight characters of its own name.
constexpr int kMaxSounds = 16;  // two pages of scene buttons
struct SoundName {
	const char* file;
	const char* name;
};
constexpr SoundName kSoundNames[] = {
	{"01_Rolling bass 1", "RollBas1"}, {"02_Rolling bass 2", "RollBas2"}, {"03_Deep long bass", "DeepBass"},
	{"04_Warm pad", "Warm Pad"}, {"05_Thin strings", "ThinStrg"}, {"06_PWM pad", "PWM Pad"},
	{"07_Sweep pad", "SweepPad"}, {"08_Brass", "Brass"}, {"09_Cross mod bell", "XModBell"},
	{"10_Sync lead", "SyncLead"}, {"11_Arpeggio", "Arpeggio"},
};

struct In {
	// The rear strip, as the replica's module hands it to the engine: the
	// polyphonic cable, BEND, LFO MOD, ARPEGGIO CLOCK, VCF, VCA and the two
	// pedals. `keys` is left alone: the surface holds the keys of the panel.
	jupiter8::Inputs jacks;
	bool clockOn = false;  // a cable is in ARPEGGIO CLOCK
	// A Chords next door (core/NoteLink.hpp), where no cable is in GATE.
	core::NoteFrame link;
	bool linked = false;
};

struct Out {
	float left = 0.f, right = 0.f;  // UPPER and LOWER, volts
	float mix = 0.f;                // MIX
	float cv = 0.f, gate = 0.f;     // HIGHEST NOTE
	int voices = 0;                 // voices in use
	bool arpStep = false;           // the arpeggio played a note at this sample
};

struct Surface {
	jupiter8::Engine engine;
	jupiter8::Patch patch;        // the panel as the engine's sound, read every kPanelDivision samples
	jupiter8::Controls controls;
	float knob[kParams];
	int panelCount = 0;           // samples until the panel is read again

	// The factory presets, copied once from the replica's table: the audio
	// thread reads these arrays only.
	int sounds = 0;
	float soundValue[kMaxSounds][jupiter8::P_COUNT];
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
	float bend = 0.f;             // the strip, added to the BENDER of the panel
	bool stripTouched = false, stripPad = false;
	float stripLevel = 0.f;       // Shift + strip: how far the LFO MODULATION pad is pressed
	float stripRest;
	float pressure = 0.f;         // 0..1, the hardest of the pads held
	bool pressureOn = false;      // the pressure presses the LFO MODULATION pad (Shift + lower 3)
	// The mode the arpeggio comes back in (jupiter8::ARP_UP ... ARP_RANDOM): on
	// the machine the four MODE buttons switch it on, here one button does.
	int arpKept = jupiter8::ARP_UP;
	bool tuneHeld = false;        // Shift + lower 8 is down

	// The notes the surface holds, as channels of the engine's cable: a note of
	// the pads or a voice of the driver next door has one each, after those of
	// a real cable. A key struck and let go between two samples is still seen
	// down for one (TAPPED); a key let go is seen up for one before its channel
	// serves again (LIFTED).
	struct Key {
		enum State : uint8_t { FREE, DOWN, TAPPED, LIFTED };
		uint8_t state = FREE;
		bool seen = false;   // the engine has had it down
		bool fresh = false;  // struck since the last sample
		float pitch = 0.f;   // volts
		uint32_t used = 0;   // when it last went down (`keyStamp`), 0 = never
	};
	Key key[jupiter8::kCables];
	uint32_t keyStamp = 0;
	int freshKeys = 0;                  // keys struck since the last sample
	int8_t noteKey[128];                // the key of each note the pads hold, -1 = none
	int8_t linkKey[core::kLinkVoices];  // the key of each voice of the driver
	bool linkBass = false;              // the driver's chord was cut down to its bass
	int cable = 0;                      // channels the real cable has

	// Core's clock on the arpeggio.
	int pulse = 0;            // samples the clock stays high
	int sinceStep = -1;       // samples since Core's last step, -1 = none since it started
	float stepLength = 0.f;   // Core's last whole step, in samples; 0 = none measured yet
	bool coreClock = false;   // Core had the clock of the arpeggio at the last sample
	bool cableClock = false;  // a cable in ARPEGGIO CLOCK had it (the switch on EXT)

	// The front panel (UI thread on the other side).
	std::atomic<uint64_t> panelKeys{0};  // keys held with the mouse, bit 0 = C2
	std::atomic<uint64_t> shownKeys{0};  // keys that count, whoever holds them

	// What Select and Shift show, and the two-second messages (core/Guide.hpp).
	core::Guide guide;

	// One level of undo: the panel as it was before a preset was called over it
	// (the retouches a call discards). A second Undo puts the preset back.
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
		guide.say("%s: %s", undo.undone ? "UNDO" : "REDO", undo.what);
	}

	Surface() {
		// The panel opens blank, as the replica's module does: VCO-1 alone, a
		// sawtooth at 8', both filters open, an organ envelope. VOLUME alone is
		// lower (kOpenVolume).
		openingValues(knob);
		knob[kArpDiv] = static_cast<float>(DIV_16);
		jupiter8::readPanel(knob, patch, controls);
		// The replica's table allocates (a vector): read here, once, on the
		// thread that builds the module.
		for (const jupiter8::Preset& p : jupiter8::factoryPresets()) {
			if (sounds >= kMaxSounds)
				break;
			jupiter8::presetValues(p, soundValue[sounds]);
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
		return static_cast<int>(jupiter8::paramValue(id, knob[id]));
	}
	int division() const { return position(kArpDiv); }
	int assign() const { return position(jupiter8::P_ASSIGN); }
	bool arpOn() const { return position(jupiter8::P_ARP_MODE) != jupiter8::ARP_OFF; }
	/// One voice and nothing to arpeggiate: of a chord, only one note can sound.
	bool bassOnly() const { return assign() == jupiter8::SOLO && !arpOn(); }

	/// A factory preset onto the panel: every param of the replica where the
	/// preset has it (what its Rack preset does, VOLUME included), with one
	/// Undo for the panel it replaces. The step of the arpeggio under Core's
	/// clock stays.
	void callSound(int n) {
		if (n < 0 || n >= sounds)
			return;
		keepPanel();
		std::snprintf(undo.what, sizeof(undo.what), "preset %d %s", n + 1, soundName[n]);
		for (int i = 0; i < jupiter8::P_COUNT; i++)
			knob[i] = soundValue[n][i];
		sound = n;
		tuneHeld = false;
		panelCount = 0;
	}
	/// The blank panel, as the module opens.
	void callInit() {
		keepPanel();
		std::snprintf(undo.what, sizeof(undo.what), "blank panel");
		openingValues(knob);
		sound = -1;
		tuneHeld = false;
		panelCount = 0;
	}

	// --- keys ---------------------------------------------------------------------
	int pressKey(int i, float pitch) {
		key[i].state = Key::DOWN;
		key[i].seen = false;
		key[i].fresh = true;
		key[i].pitch = pitch;
		key[i].used = ++keyStamp;
		freshKeys++;
		return i;
	}
	/// The keys struck since the last sample reach the engine in the order they
	/// were struck. The engine reads the channels of one sample by their number,
	/// and that is the order its arpeggio plays the keys in ("in the order that
	/// they are played") and gives them voices in. A chord pad strikes its
	/// notes from the lowest up, and they may have found their channels in any
	/// order: the channels the new keys took are dealt again among them, the
	/// lowest number to the first struck.
	void orderFresh() {
		int count = freshKeys;
		freshKeys = 0;
		if (count == 0)
			return;
		int struck[jupiter8::kCables], slot[jupiter8::kCables], n = 0;
		for (int i = 0; i < jupiter8::kCables; i++)
			if (key[i].fresh) {
				key[i].fresh = false;
				struck[n] = slot[n] = i;
				n++;
			}
		for (int a = 1; a < n; a++) {  // `struck` by the time each went down
			int k = struck[a], b = a - 1;
			for (; b >= 0 && key[struck[b]].used > key[k].used; b--)
				struck[b + 1] = struck[b];
			struck[b + 1] = k;
		}
		bool ordered = true;
		for (int j = 0; j < n; j++)
			ordered = ordered && struck[j] == slot[j];
		if (ordered)
			return;
		Key was[jupiter8::kCables];
		int8_t to[jupiter8::kCables];
		for (int i = 0; i < jupiter8::kCables; i++)
			to[i] = static_cast<int8_t>(i);
		for (int j = 0; j < n; j++) {
			was[j] = key[struck[j]];
			to[struck[j]] = static_cast<int8_t>(slot[j]);
		}
		for (int j = 0; j < n; j++)
			key[slot[j]] = was[j];
		for (int8_t& k : noteKey)
			if (k >= 0)
				k = to[k];
		for (int8_t& k : linkKey)
			if (k >= 0)
				k = to[k];
	}
	/// A channel for one more note, -1 when the sixteen are taken. For the
	/// engine a channel is a key of the keyboard, and "a key struck again takes
	/// its own voice back" (Jupiter.hpp, polyOn()): so a note has the channel it
	/// had last, and another note has another channel, the one that has rested
	/// longest. Two notes in a row then are two keys, as on the keyboard: in
	/// POLY 1 the second takes the next voice and the first rings on through
	/// its release, instead of being cut by a note the engine would take for
	/// the same key.
	int takeKey(float pitch) {
		int room = jupiter8::kCables - cable;
		// The same note again: its own key, HOLD keeping it or not.
		for (int i = 0; i < room; i++)
			if (key[i].state == Key::FREE && key[i].used && std::fabs(key[i].pitch - pitch) < 1e-4f)
				return pressKey(i, pitch);
		// Not a channel the engine still holds (HOLD, the pedal): that note is to stay.
		int best = -1;
		for (int i = 0; i < room; i++)
			if (key[i].state == Key::FREE && !engine.held[cable + i] && (best < 0 || key[i].used < key[best].used))
				best = i;
		if (best >= 0)
			return pressKey(best, pitch);
		// Every channel is down or kept by HOLD (SOLO and UNISON never let a
		// kept key go): the key kept longest gives its channel.
		for (int i = 0; i < room; i++)
			if (key[i].state == Key::FREE && (best < 0 || engine.keyTime[cable + i] < engine.keyTime[cable + best]))
				best = i;
		return best < 0 ? -1 : pressKey(best, pitch);
	}
	void liftKey(int i) {
		if (i < 0 || i >= jupiter8::kCables || key[i].state != Key::DOWN)
			return;
		key[i].state = key[i].seen ? Key::LIFTED : Key::TAPPED;
	}

	static bool onKeyboard(int note) { return note >= kLowestNote && note <= kHighestNote; }

	void noteOn(int note) {
		if (!onKeyboard(note))
			return;
		if (latchedNote[note]) {  // struck again under the latch: it is the pad's now
			latchedNote[note] = false;
			noteOff(note);
		}
		if (refs[note]++ == 0)
			noteKey[note] = static_cast<int8_t>(takeKey(noteVolts(note)));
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
		keyStamp = 0;
		freshKeys = 0;
		for (int8_t& k : linkKey)
			k = -1;
		pressure = 0.f;
	}

	/// The note of a keyboard pad, -1 when it is off the MIDI notes.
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
			// SOLO, no arpeggio: the chord gives its lowest note, the bass.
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
		for (int i = 0; i < kChordNotes; i++)
			if (notes[i] >= 0)
				noteOn(notes[i]);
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

	/// The pressure the LFO MODULATION pad gets: the hardest of the pads held.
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
			case T::PadDown: padPress(e.row, e.col, c); break;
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
				stripPad = e.down && c.shift;
				// The lever springs back, and the pad is let go.
				stripLevel = stripPad ? kStripPadFloor : 0.f;
				if (!e.down)
					bend = 0.f;
				break;
			case T::Strip:
				if (stripPad)  // Shift + strip: the LFO MODULATION pad, the higher the deeper
					stripLevel = e.strip < kStripPadFloor ? kStripPadFloor : (e.strip > 1.f ? 1.f : e.strip);
				else  // the BENDER, around the rest position of the strip
					bend = e.strip < stripRest ? (e.strip - stripRest) / stripRest : (e.strip - stripRest) / (1.f - stripRest);
				break;
			case T::LowerButton:
				if (e.down)
					lowerDown(e.index, c.shift);
				else if (e.index == kLowerTune && tuneHeld) {  // TUNE is let go, with or without Shift
					tuneHeld = false;
					knob[jupiter8::P_TUNE] = 0.f;
					panelCount = 0;
				}
				break;
			case T::SceneButton:
				if (e.down)
					sceneDown(e.index, c.shift);
				break;
			case T::Encoder: {
				int i = static_cast<int>(e.encoder);
				if (i < push::kEncoders) {
					const jupiter8::ParamInfo& info = jupiter8::paramInfo(kEncoderParam[i]);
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

	/// A switch of the panel, one position further and round again.
	void cycle(int id) {
		const jupiter8::ParamInfo& info = jupiter8::paramInfo(id);
		int count = static_cast<int>(info.max - info.min) + 1;
		knob[id] = info.min + static_cast<float>((position(id) - static_cast<int>(info.min) + 1) % count);
		panelCount = 0;
	}

	void lowerDown(int index, bool shift) {
		if (shift) {
			switch (index) {
				case kLowerPorta:
					// OFF or ON: UPPER ONLY is ON in the WHOLE mode, the only one here.
					knob[jupiter8::P_PORTA_MODE] = static_cast<float>(position(jupiter8::P_PORTA_MODE) == jupiter8::PORTA_OFF
						? jupiter8::PORTA_ON : jupiter8::PORTA_OFF);
					break;
				case kLowerSync: cycle(jupiter8::P_SYNC); break;
				case kLowerPressure: pressureOn = !pressureOn; break;
				case kLowerLfoWave: cycle(jupiter8::P_LFO_WAVE); break;
				case kLowerEnvSel: cycle(jupiter8::P_VCF_ENV_SEL); break;
				case kLowerPwm: cycle(jupiter8::P_PWM_MODE); break;
				case kLowerOutput: cycle(jupiter8::P_OUT_SPREAD); break;
				default:
					// TUNE: a button of the machine, down for as long as this one is.
					tuneHeld = true;
					knob[jupiter8::P_TUNE] = 1.f;
					break;
			}
			panelCount = 0;
			return;
		}
		switch (index) {
			case L_LATCH:
				latch = !latch;
				if (!latch)
					releaseLatched();
				break;
			case L_ASSIGN: cycle(jupiter8::P_ASSIGN); break;
			case L_HOLD: cycle(jupiter8::P_HOLD); break;
			case L_RESET: cycle(jupiter8::P_PHASE_RESET); break;
			case L_ARP:
				// On in the mode it had, UP at first; off, the mode is kept.
				if (arpOn()) {
					arpKept = position(jupiter8::P_ARP_MODE);
					knob[jupiter8::P_ARP_MODE] = static_cast<float>(jupiter8::ARP_OFF);
				}
				else
					knob[jupiter8::P_ARP_MODE] = static_cast<float>(arpKept);
				panelCount = 0;
				break;
			case L_ARPMODE: {
				// UP, DOWN, U&D, RANDOM and round again. With the arpeggio off the
				// button only chooses the mode it will come back in.
				int mode = arpOn() ? position(jupiter8::P_ARP_MODE) : arpKept;
				arpKept = mode >= jupiter8::ARP_RANDOM ? jupiter8::ARP_UP : mode + 1;
				if (arpOn()) {
					knob[jupiter8::P_ARP_MODE] = static_cast<float>(arpKept);
					panelCount = 0;
				}
				break;
			}
			case L_RANGE: cycle(jupiter8::P_ARP_RANGE); break;
			default: cycle(jupiter8::P_SLOPE); break;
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
		// How long the step that ends here was (see process()).
		if (sinceStep > 0)
			stepLength = static_cast<float>(sinceStep);
		sinceStep = 0;
		// A millisecond: long enough for the engine's Schmitt trigger at any
		// rate, far shorter than the shortest step.
		int samples = static_cast<int>(engine.hostRate * 0.001f);
		pulse = samples < 1 ? 1 : samples;
	}

	/// Core went back to the start: the arpeggio too, on its first note. The
	/// engine has no reset input; this is the state it clears itself when every
	/// key is let go (Jupiter.hpp, process()).
	void onTransportReset() {
		pulse = 0;
		sinceStep = -1;
		engine.arpPos = -1;
	}

	// --- front panel ------------------------------------------------------------
	/// The keys of the panel let go (a reset of the module).
	void releasePanelKeys() { panelKeys.store(0, std::memory_order_relaxed); }

	/// The module was reset: nothing held, no preset called. The params go back
	/// to their defaults by themselves.
	void reset() {
		releasePanelKeys();
		engine.reset();
		forgetKeys();
		latch = false;
		lastChord = theory::Chord();
		litRow = litCol = -1;
		bend = 0.f;
		stripLevel = 0.f;
		stripTouched = stripPad = false;
		pulse = 0;
		sinceStep = -1;
		stepLength = 0.f;
		sound = -1;
		arpKept = jupiter8::ARP_UP;
		tuneHeld = false;
		panelCount = 0;
	}

	/// The Push went to another instrument: the pads are released, what the
	/// latch (or HOLD) keeps stays. TUNE is let go too: the module writes the
	/// panel back after this call.
	void releaseAll() {
		for (int row = 0; row < push::kPadRows; row++)
			for (int col = 0; col < push::kPadCols; col++)
				padRelease(row, col);
		bend = 0.f;
		stripLevel = 0.f;
		pressure = 0.f;
		stripTouched = stripPad = false;
		if (tuneHeld) {
			tuneHeld = false;
			knob[jupiter8::P_TUNE] = 0.f;
			panelCount = 0;
		}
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
				k = static_cast<int8_t>(takeKey(f.pitch[from]));
			else
				key[k].pitch = f.pitch[from];
		}
	}

	/// One sample. `voiceOn` false: UPPER, MIX and LOWER are silent; the keys,
	/// HOLD, the arpeggio and HIGHEST NOTE keep working.
	Out process(const In& in, const Context& c, bool voiceOn = true) {
		Out out;
		guide.advance(1.f / engine.hostRate);
		if (--panelCount <= 0) {
			panelCount = kPanelDivision;
			jupiter8::readPanel(knob, patch, controls);
		}
		int n = in.jacks.channels;
		n = n < 0 ? 0 : (n > jupiter8::kCables ? jupiter8::kCables : n);
		// A cable plugged, unplugged or wider: the keys of the surface move to
		// other channels. They are all up for this sample, so that each note is
		// struck again where it now is instead of sliding into its neighbour.
		bool moved = n != cable;
		cable = n;
		takeLink(in);
		orderFresh();

		jupiter8::Inputs ei = in.jacks;
		ei.channels = cable;
		for (int i = 0; i + cable < jupiter8::kCables; i++) {
			Key& k = key[i];
			int ch = cable + i;
			bool down = (k.state == Key::DOWN && !moved) || k.state == Key::TAPPED;
			ei.gate[ch] = down ? 10.f : 0.f;
			ei.pitch[ch] = k.pitch;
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
		// Shift + strip, and the pressure of the pads once it is switched on,
		// press the LFO MODULATION pad the way a voltage in LFO MOD does: how far
		// it is pressed is the depth. A cable in the jack counts as well.
		float pad = stripPad ? stripLevel : 0.f;
		if (pressureOn && pressure > pad)
			pad = pressure;
		if (pad > 0.f) {
			float volts = 10.f * pad;
			ei.lfoMod = ei.lfoModOn && jupiter8::sane(ei.lfoMod) > volts ? ei.lfoMod : volts;
			ei.lfoModOn = true;
		}
		// Core's clock is the external clock of the arpeggio while Core runs; a
		// real cable in ARPEGGIO CLOCK, with the switch on EXT, wins. It is fed
		// with the arpeggio off as well: the engine then only measures the step,
		// so that the first note has its length when the arpeggio is switched on.
		cableClock = in.clockOn && position(jupiter8::P_ARP_CLOCK) != 0;
		coreClock = c.running && !cableClock;
		// The same bytes as the panel's, so that the engine works its sound out
		// again only when something moved.
		jupiter8::Controls ctl;
		std::memcpy(&ctl, &controls, sizeof(ctl));
		if (coreClock) {
			ctl.arpExternal = true;
			ei.clock = pulse > 0 ? 10.f : 0.f;
		}
		if (pulse > 0)
			pulse--;
		if (!c.running)
			sinceStep = -1;
		else if (sinceStep >= 0)
			sinceStep++;
		// The engine learns the length of a step from two pulses, and holds the
		// key of a step half of it: the first note after its clock changed hands
		// (Play, with a pad held) would last half a period of the RATE slider.
		// Until the first pulse has come it is given the length of Core's last
		// step, when one was measured. With the transport reset, this is all the
		// surface writes into the engine.
		if (coreClock && engine.lastClock < 0 && stepLength > 0.f)
			engine.period = stepLength;
		// The strip moves the lever from where the panel holds it.
		ctl.bender = jupiter8::clampf(controls.bender + bend, -1.f, 1.f);

		jupiter8::Outputs eo;
		engine.process(patch, ctl, ei, eo);
		if (voiceOn) {
			out.left = eo.upper;
			out.right = eo.lower;
			out.mix = eo.mix;
		}
		out.cv = eo.cv;
		out.gate = eo.gate;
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
	/// HOLD, a cable, a Chords next door, the mouse), on its 61 keys.
	void showKeys() {
		uint64_t shown = 0;
		for (int i = 0; i < jupiter8::kKeys; i++) {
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
	/// engine has them, 0 to 10 over the travel elsewhere, as the sliders count.
	void valueText(int id, char* buf, size_t size) const {
		float v = jupiter8::paramValue(id, knob[id]);
		switch (id) {
			case jupiter8::P_CUTOFF: {
				float hz = jupiter8::kCutoffBottomHz * std::exp2(jupiter8::kCutoffOctaves * v);
				std::snprintf(buf, size, hz < 999.5f ? "%.0f Hz" : "%.1fkHz", static_cast<double>(hz < 999.5f ? hz : hz / 1000.f));
				break;
			}
			case jupiter8::P_A1:
			case jupiter8::P_A2:
				timeText(buf, size, jupiter8::attackSeconds(v));
				break;
			case jupiter8::P_D1:
			case jupiter8::P_R1:
			case jupiter8::P_D2:
			case jupiter8::P_R2:
				timeText(buf, size, jupiter8::decaySeconds(v));
				break;
			case jupiter8::P_VOICE_SPREAD:
				std::snprintf(buf, size, "x%.2f", static_cast<double>(v));
				break;
			default:
				std::snprintf(buf, size, "%.1f", static_cast<double>(v * 10.f));
				break;
		}
	}
	/// What steps the arpeggio right now: Core's step, a cable, the RATE slider.
	const char* stepName(const Context& c) const {
		if (cableClock)
			return "ext";
		if (c.running)
			return kDivisionNames[division()];
		return position(jupiter8::P_ARP_CLOCK) ? "ext" : "free";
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
		for (int i = 0; i < jupiter8::kKeys; i++)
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
		static const ButtonColor kFour[4] = {ButtonColor::Green, ButtonColor::Yellow, ButtonColor::Amber, ButtonColor::Red};
		// Red = solo, yellow = unison, green = poly 1, amber = poly 2.
		static const ButtonColor kAssign[4] = {ButtonColor::Red, ButtonColor::Yellow, ButtonColor::Green, ButtonColor::Amber};
		auto sw = [&](int i, bool lit, ButtonColor color) { cv.setLower(i, lit ? color : ButtonColor::Amber, lit ? Led::Full : Led::Dim); };
		bool arp = arpOn();
		int mode = arp ? position(jupiter8::P_ARP_MODE) : arpKept;
		if (c.shift) {
			sw(kLowerPorta, position(jupiter8::P_PORTA_MODE) != jupiter8::PORTA_OFF, ButtonColor::Green);
			sw(kLowerSync, position(jupiter8::P_SYNC) != 0, ButtonColor::Green);
			sw(kLowerPressure, pressureOn, ButtonColor::Green);
			cv.setLower(kLowerLfoWave, kFour[position(jupiter8::P_LFO_WAVE)], Led::Full);
			// Green = ENV-1, yellow = ENV-2.
			cv.setLower(kLowerEnvSel, kThree[position(jupiter8::P_VCF_ENV_SEL)], Led::Full);
			// Green = LFO, yellow = manual, red = ENV-1.
			cv.setLower(kLowerPwm, kThree[position(jupiter8::P_PWM_MODE)], Led::Full);
			sw(kLowerOutput, position(jupiter8::P_OUT_SPREAD) != 0, ButtonColor::Green);
			cv.setLower(kLowerTune, ButtonColor::Red, tuneHeld ? Led::Full : Led::Dim);
		}
		else {
			sw(L_LATCH, latch, ButtonColor::Green);
			cv.setLower(L_ASSIGN, kAssign[assign()], Led::Full);
			sw(L_HOLD, position(jupiter8::P_HOLD) != 0, ButtonColor::Yellow);
			sw(L_RESET, position(jupiter8::P_PHASE_RESET) != 0, ButtonColor::Green);
			sw(L_ARP, arp, ButtonColor::Green);
			// Green = up, yellow = down, amber = up & down, red = random.
			cv.setLower(L_ARPMODE, kFour[mode - 1], arp ? Led::Full : Led::Dim);
			cv.setLower(L_RANGE, kFour[position(jupiter8::P_ARP_RANGE) - 1], arp ? Led::Full : Led::Dim);
			// Green = 24 dB, yellow = 12 dB.
			cv.setLower(L_SLOPE, position(jupiter8::P_SLOPE) ? ButtonColor::Green : ButtonColor::Yellow, Led::Full);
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
		static const char* const kAssignNames[4] = {"solo", "unison", "poly 1", "poly 2"};
		static const char* const kArpModes[4] = {"up", "dn", "u/d", "rnd"};
		cv.setBlock(0, 0, "Jupiter-8");
		std::snprintf(buf, sizeof(buf), "%s%s", sound >= 0 ? soundName[sound] : "blank", latch ? "  latch" : "");
		cv.setBlock(0, 1, buf);
		std::snprintf(buf, sizeof(buf), "%s%s%s", kAssignNames[assign()],
		              position(jupiter8::P_HOLD) ? " hold" : "", position(jupiter8::P_PHASE_RESET) ? " rst" : "");
		cv.setBlock(0, 2, buf);
		if (!arp)
			std::snprintf(buf, sizeof(buf), "arp off  oct %+d", octave);
		else
			std::snprintf(buf, sizeof(buf), "arp %s %d %s %+d", kArpModes[mode - 1], position(jupiter8::P_ARP_RANGE), stepName(c), octave);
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
		static const char* const kAssignNames[4] = {"solo", "unison", "poly 1", "poly 2"};
		static const char* const kArpModes[4] = {"up", "down", "up&down", "random"};
		static const char* const kLfoWaves[4] = {"sine", "saw", "square", "random"};
		static const char* const kPwmModes[3] = {"LFO", "manual", "ENV-1"};
		char name[9];
		if (shiftLayer) {
			l.setLower(kLowerPorta, "PORTA", kOnOff[position(jupiter8::P_PORTA_MODE) != jupiter8::PORTA_OFF]);
			l.setLower(kLowerSync, "SYNC", kOnOff[position(jupiter8::P_SYNC)]);
			l.setLower(kLowerPressure, "PRESSURE", pressureOn ? "LFO mod" : "off");
			l.setLower(kLowerLfoWave, "LFO WAVE", kLfoWaves[position(jupiter8::P_LFO_WAVE)]);
			l.setLower(kLowerEnvSel, "VCF ENV", position(jupiter8::P_VCF_ENV_SEL) ? "ENV-2" : "ENV-1");
			l.setLower(kLowerPwm, "PWM MODE", kPwmModes[position(jupiter8::P_PWM_MODE)]);
			l.setLower(kLowerOutput, "OUTPUT", position(jupiter8::P_OUT_SPREAD) ? "spread" : "whole");
			l.setLower(kLowerTune, "TUNE", tuneHeld ? "tuning" : "(hold)");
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
		bool arp = arpOn();
		l.setLower(L_LATCH, "LATCH", kOnOff[latch ? 1 : 0]);
		l.setLower(L_ASSIGN, "ASSIGN", kAssignNames[assign()]);
		l.setLower(L_HOLD, "HOLD", kOnOff[position(jupiter8::P_HOLD)]);
		l.setLower(L_RESET, "PH RESET", kOnOff[position(jupiter8::P_PHASE_RESET)]);
		l.setLower(L_ARP, "ARP", kOnOff[arp ? 1 : 0]);
		l.setLower(L_ARPMODE, "ARP MODE", kArpModes[(arp ? position(jupiter8::P_ARP_MODE) : arpKept) - 1]);
		l.setLowerF(L_RANGE, "ARP RNGE", "%d oct", position(jupiter8::P_ARP_RANGE));
		l.setLower(L_SLOPE, "SLOPE", position(jupiter8::P_SLOPE) ? "-24 dB" : "-12 dB");
		for (int i = 0; i < push::kSceneButtons && i < sounds; i++)
			l.setScene(i, soundName[i], i == sound ? "on" : "");
	}

	void status(char* buf, size_t size) const {
		static const char* const kAssignNames[4] = {"solo", "unison", "poly 1", "poly 2"};
		std::snprintf(buf, size, "%s  %s%s%s  %d voices%s", sound >= 0 ? soundName[sound] : "blank", kAssignNames[assign()],
		              position(jupiter8::P_HOLD) ? " hold" : "", arpOn() ? " arp" : "", engine.soundingVoices(), latch ? "  latch" : "");
	}
};


// --- the Device button: the pages of controls after the first one ---------------
// Plain data (core/Device.hpp): for each encoder of a page, the Rack param of
// the module it turns, a name of eight characters at most and how the value
// reads. The first page is the one above. The replica's params are in the
// order of these pages (Panel.hpp): a page is eight params in a row, but for
// two places of the last one.
namespace device {

using namespace core;
constexpr int kRackParams = kParams;  // the module's params are this list (Jupiter8.cpp)
constexpr const char* kOnOff = "OFF|ON";
// VCO-2 RANGE moves in half steps, from 16' to 2': shown as semitones from the
// 8' of VCO-1, with the four footages the panel prints.
constexpr const char* kRange2 =
	"16'|-11|-10|-9|-8|-7|-6|-5|-4|-3|-2|-1|8'|+1|+2|+3|+4|+5|+6|+7|+8|+9|+10|+11|4'|+13|+14|+15|+16|+17|+18|+19|+20|+21|+22|+23|2'";

constexpr DevicePage kPages[] = {
	{"VCO", {
		{jupiter8::P_VCO1_RANGE, "Range 1", DEV_SWITCH, "16'|8'|4'|2'"}, {jupiter8::P_VCO1_WAVE, "Wave 1", DEV_SWITCH, "TRI|SAW|PULSE|SQUARE"},
		{jupiter8::P_CROSS_MOD, "CrossMod", DEV_DIAL, nullptr}, {jupiter8::P_VCO2_RANGE, "Range 2", DEV_SWITCH, kRange2},
		{jupiter8::P_VCO2_FINE, "Fine 2", DEV_BIPOLAR, nullptr}, {jupiter8::P_VCO2_WAVE, "Wave 2", DEV_SWITCH, "SINE|SAW|PULSE|NOISE"},
		{jupiter8::P_SYNC, "Sync", DEV_SWITCH, kOnOff}, {jupiter8::P_VCO2_LOW, "VCO2 Low", DEV_SWITCH, "NORMAL|LOW FREQ"}}},
	{"MOD+MIX", {
		{jupiter8::P_VCO_LFO, "VCO LFO", DEV_DIAL, nullptr}, {jupiter8::P_VCO_ENV, "VCO Env", DEV_DIAL, nullptr},
		{jupiter8::P_FREQ_MOD, "Mod To", DEV_SWITCH, "VCO-1|BOTH|VCO-2"}, {jupiter8::P_PWM, "PWM", DEV_DIAL, nullptr},
		{jupiter8::P_PWM_MODE, "PWM Mode", DEV_SWITCH, "LFO|MANUAL|ENV-1"}, {jupiter8::P_SOURCE_MIX, "Src Mix", DEV_DIAL, nullptr},
		{jupiter8::P_HPF, "HPF", DEV_DIAL, nullptr}, {jupiter8::P_VCA_LEVEL, "VCA Lvl", DEV_DIAL, nullptr}}},
	{"VCF", {
		{jupiter8::P_CUTOFF, "Cutoff", DEV_DIAL, nullptr}, {jupiter8::P_RESONANCE, "Reso", DEV_DIAL, nullptr},
		{jupiter8::P_SLOPE, "Slope", DEV_SWITCH, "-12 dB|-24 dB"}, {jupiter8::P_VCF_ENV, "VCF Env", DEV_DIAL, nullptr},
		{jupiter8::P_VCF_ENV_SEL, "Env Sel", DEV_SWITCH, "ENV-1|ENV-2"}, {jupiter8::P_VCF_LFO, "VCF LFO", DEV_DIAL, nullptr},
		{jupiter8::P_KEY_FOLLOW, "Key Flw", DEV_DIAL, nullptr}, {jupiter8::P_VCA_LFO, "VCA LFO", DEV_SWITCH, "0|1|2|3"}}},
	{"ENVELOPES", {
		{jupiter8::P_A1, "Attack 1", DEV_DIAL, nullptr}, {jupiter8::P_D1, "Decay 1", DEV_DIAL, nullptr},
		{jupiter8::P_S1, "Sustain1", DEV_DIAL, nullptr}, {jupiter8::P_R1, "Rel 1", DEV_DIAL, nullptr},
		{jupiter8::P_A2, "Attack 2", DEV_DIAL, nullptr}, {jupiter8::P_D2, "Decay 2", DEV_DIAL, nullptr},
		{jupiter8::P_S2, "Sustain2", DEV_DIAL, nullptr}, {jupiter8::P_R2, "Rel 2", DEV_DIAL, nullptr}}},
	{"ENV+LFO", {
		{jupiter8::P_ENV1_KEY, "Env1 Key", DEV_SWITCH, kOnOff}, {jupiter8::P_ENV1_POLARITY, "Env1Pol", DEV_SWITCH, "NORMAL|INVERTED"},
		{jupiter8::P_ENV2_KEY, "Env2 Key", DEV_SWITCH, kOnOff}, {jupiter8::P_LFO_RATE, "LFORate", DEV_DIAL, nullptr},
		{jupiter8::P_LFO_DELAY, "LFO Dely", DEV_DIAL, nullptr}, {jupiter8::P_LFO_WAVE, "LFOWave", DEV_SWITCH, "SINE|SAW|SQUARE|RANDOM"},
		{jupiter8::P_PORTAMENTO, "Porta", DEV_DIAL, nullptr}, {jupiter8::P_PORTA_MODE, "PortaMod", DEV_SWITCH, "UPPER|OFF|ON"}}},
	{"ASSIGN+ARP", {
		{jupiter8::P_ASSIGN, "Assign", DEV_SWITCH, "SOLO|UNISON|POLY 1|POLY 2"}, {jupiter8::P_HOLD, "Hold", DEV_SWITCH, kOnOff},
		{jupiter8::P_ARP_MODE, "Arp Mode", DEV_SWITCH, "OFF|UP|DOWN|U&D|RANDOM"},
		{jupiter8::P_ARP_RANGE, "ArpRng", DEV_SWITCH, "1 OCT|2 OCT|3 OCT|4 OCT"},
		{jupiter8::P_ARP_RATE, "Arp Rate", DEV_DIAL, nullptr}, {jupiter8::P_ARP_CLOCK, "Clk Src", DEV_SWITCH, "INT|EXT"},
		{jupiter8::P_VOLUME, "Volume", DEV_DIAL, nullptr}, {jupiter8::P_MASTER_TUNE, "Tune", DEV_BIPOLAR, nullptr}}},
	// The bender section: how far the lever and the LFO MODULATION pad go, and
	// the three switches of the lever.
	{"BENDER", {
		{jupiter8::P_BEND_VCO, "Bend VCO", DEV_DIAL, nullptr}, {jupiter8::P_BEND_VCF, "BendVCF", DEV_DIAL, nullptr},
		{jupiter8::P_PAD_VCO, "Mod VCO", DEV_DIAL, nullptr}, {jupiter8::P_PAD_VCF, "Mod VCF", DEV_DIAL, nullptr},
		{jupiter8::P_RISE_TIME, "RiseTime", DEV_DIAL, nullptr}, {jupiter8::P_BEND_VCO1_SW, "VCO1Bnd", DEV_SWITCH, kOnOff},
		{jupiter8::P_BEND_VCO2_SW, "VCO2Bnd", DEV_SWITCH, kOnOff}, {jupiter8::P_BEND_VCF_SW, "VCF Bnd", DEV_SWITCH, kOnOff}}},
	// The two switches of the pad, the pad itself left down, and what Rack adds.
	// The step of the arpeggio under Core's clock sits where the replica's
	// table has the BENDER lever, which is the touch strip here.
	{"PERF+RACK", {
		{jupiter8::P_PAD_VCO_SW, "VCO Mod", DEV_SWITCH, kOnOff}, {jupiter8::P_PAD_VCF_SW, "VCF Mod", DEV_SWITCH, kOnOff},
		{jupiter8::P_PAD, "LFO Pad", DEV_SWITCH, "UP|DOWN"}, {kArpDiv, "ArpClk", DEV_SWITCH, "1/8|1/16|1/32"},
		{jupiter8::P_BALANCE, "Balance", DEV_DIAL, nullptr}, {jupiter8::P_PHASE_RESET, "PhsRst", DEV_SWITCH, kOnOff},
		{jupiter8::P_OUT_SPREAD, "Output", DEV_SWITCH, "WHOLE|SPREAD"}, {jupiter8::P_VOICE_SPREAD, "VoiceSpr", DEV_DIAL, nullptr}}},
};
constexpr DeviceMap kMap = {kPages, sizeof(kPages) / sizeof(kPages[0])};

}  // namespace device

}  // namespace pushjupiter8
