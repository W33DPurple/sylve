#pragma once
// Push JP-8000 — the Roland JP-8000 played from the Push: big Super Saw pads
// and leads, its arpeggiator on Push Core's clock with its delay, and a mono
// bass line. Pure C++17, no Rack dependency: tests/test_jp8000.cpp drives it
// with the host compiler.
//
// The sound is the engine of the JP 8000 replica. Common.hpp, Bridge.hpp,
// Osc.hpp, SuperSaw.hpp, Filter.hpp, Effects.hpp, Voice.hpp, Jp8000.hpp and
// Panel.hpp in this folder are copies of "Desktop\machines vcv\JP8000\src\dsp\",
// unchanged, and must be kept in sync with it (see ../README.txt, `make
// machines-check`); presets.hpp is its tools\presets.hpp, unchanged too: the
// eleven factory presets; Layout.hpp is its src\Layout.hpp, for the façade.
// jp8000::Engine runs whole: eight voices, the Super Saw and the six other
// waveforms of oscillator 1, sync, ring and cross modulation, the filter, the
// two LFOs, MONO and LEGATO, the arpeggiator, tone control, chorus and delay.
// The params become a sound through jp8000::patchFromParams(), and the ribbon
// moves its destination through jp8000::applyRibbon(), as in the replica's
// module.
//
// The pads follow MONO (row 0 = bottom):
//   poly         rows 7-4 chords of the mood: column = degree I..VII then I
//                above, row = flavour (plain, wide, seventh, ninth, from the
//                bottom), voice led from the previous chord (theory::buildChord
//                / voiceLead, as Chords, the Juno, the Jupiter-8 do); rows 3-0 a
//                keyboard in the mood, laid out like Keys (pad = degree col +
//                3 * row, roots lit), from the root in octave 3
//   mono, legato the 64 pads are one keyboard in the mood, the bottom left pad
//                being the root in octave 1: a bass. The engine's own priority
//                decides (the last key; letting it go gives the note back to
//                the one still held). The Feedback Osc plays one note at a
//                time whatever MONO says: the pads follow it too.
//   lower row    latch | MONO (off, mono, legato) | ARP HOLD | PHASE RESET |
//                ARPEGGIATOR on / off | its mode (up, down, up & down, random) |
//                its range (1 to 4 octaves) | FILTER TYPE
//     + Shift    1 = PORTAMENTO, 2 = OSC 2 SYNC, 3 = the pressure of the pads
//                on the modulation lever, 4 = the waveform of oscillator 1,
//                5 = RING, 6 = VELOCITY, 7 = the filter's slope, 8 = what the
//                ribbon moves
//   scene        the factory presets 1-8
//     + Shift    1-3 = presets 9-11, 5 = the blank panel, 6-8 = the beat of
//                the arpeggiator: 1/8, 1/16, 1/32
//   encoders     Cutoff, Resonance, Filter env depth, Filter decay, the two
//                controls of oscillator 1 under the names its waveform gives
//                them (Detune and Mix on the Super Saw), Amp release, Delay
//                level
//   touch strip  the ribbon of the machine, with its own destination and
//                amount (RIBBON DEST, RIBBON AMOUNT); while the ribbon has no
//                destination the strip is the bender, over BEND RANGE. Both
//                spring back. Shift + strip = the modulation lever (LFO 2),
//                which stays where it is left
//   velocity     the machine's own, when VELOCITY is on
//   pressure     nothing, as on the instrument (its keyboard has no
//                aftertouch); Shift + lower 3 makes it the modulation lever
//   Octave -/+   the pads by octaves, two each way
//
// The notes go in where the replica takes them: the sixteen channels of its
// polyphonic GATE / V/OCT / VELO cable (jp8000::Inputs). The channels of a real
// cable come first, untouched; each note of the pads, and each voice of a
// Chords next door, takes one of the channels after them, the lowest that is
// free, so that the notes struck together reach the engine in the order they
// were struck. One voice and no arpeggio: a Chords next door gives its bass,
// the lowest note an octave down.
//
// The arpeggiator is the engine's, untouched. While Core's transport runs the
// surface is the cable in its CLOCK jack (jp8000::Inputs::clock, which makes
// TEMPO wait as a plug there does) and gives it one short pulse per step of
// Core's 24 ppqn ticks, a step being the machine's own ARP BEAT (1/4, 1/6, 1/8,
// 1/12, 1/16, 1/32), the sixteenths and thirty-seconds on the swung grid of
// every instrument. A cable in the module's own CLOCK wins over Core; with the
// transport stopped TEMPO runs the pattern, as on the replica.
//
// `knob` is the whole panel: the replica's Rack params, id for id
// (jp8000::kParams), and nothing is added to them; the module binds one Rack
// param to each entry. The params are the sound: a Push encoder, a lower
// button, a factory preset called and a knob of the façade move the same
// values.
#include "../Machine.hpp"
#include "../../core/Device.hpp"
#include "../../core/Guide.hpp"
#include "../../core/NoteLink.hpp"
#include "Panel.hpp"
#include "presets.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace pushjp8000 {

using machine::Context;

// The module's params are the replica's list, in its order: nothing is added.
constexpr int P_COUNT = jp8000::P_COUNT;

inline int position(const float* v, int i) {
	return jp8000::whole(v[i]);
}

// The beat of the arpeggiator (jp8000::ArpBeat) in ticks of Core's clock: a
// quarter note, its triplet, an eighth, its triplet, a sixteenth, a
// thirty-second.
constexpr int kBeatTicks[jp8000::ARP_BEATS] = {24, 16, 12, 8, 6, 3};
constexpr const char* kBeatNames[jp8000::ARP_BEATS] = {"1/4", "1/6", "1/8", "1/12", "1/16", "1/32"};

/// True on the tick where a step of the arpeggio starts. The sixteenths are
/// those of every instrument (machine::stepStarts: the off-beat ones delayed by
/// the global swing, up to half a step); a thirty-second is each sixteenth and
/// the middle of the way to the next one, as the arpeggiators of the Polysix
/// and of the Jupiter-8 have it. The other beats (quarters, eighths, the
/// triplets) are counted from the bar and never move.
inline bool stepDue(int64_t tick, float swing, int beat) {
	int rate = kBeatTicks[beat < 0 ? 0 : (beat >= jp8000::ARP_BEATS ? jp8000::ARP_BEATS - 1 : beat)];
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

/// A MIDI note as the engine's pitch: 1 V/oct, 0 V = C4.
inline float noteVolts(int note) {
	return static_cast<float>(note - 60) / 12.f;
}
/// The velocity of a pad (1..127) as the volts of the VELO jack, 0..10.
inline float padVelocity(int value) {
	return 10.f * static_cast<float>(value < 1 ? 1 : (value > 127 ? 127 : value)) / 127.f;
}
/// The velocity of a note that has none (a cable with nothing in VELO): the
/// machine's standard one, 80, which the engine finds again exactly.
constexpr float kStandardVolts = 10.f * jp8000::kStandardVelocity / 127.f;

/// VOLUME as the instrument opens. The replica opens at 100, where one sawtooth
/// gives +/-5 V: a triad of the blank panel (the centre sawtooth of the Super
/// Saw, the filter open) then goes far into the soft knee of the output (10.9 V
/// of the 11 it ends at). At 56 the triad is at 4.5 V, where the Juno's is, and
/// the five notes of a ninth pad at 5.1 V. A factory preset has its own VOLUME
/// (the replica's 100) and a LEVEL set for it.
constexpr float kOpenVolume = 56.f;

/// The panel as the instrument opens: the replica's blank sound, VOLUME lower.
inline void openingValues(float* knob) {
	jp8000::defaultParams(knob);
	knob[jp8000::P_VOLUME] = kOpenVolume;
}

constexpr int kEncoderParam[push::kEncoders] = {
	jp8000::P_CUTOFF, jp8000::P_RESONANCE, jp8000::P_FLT_ENV, jp8000::P_FLT_D,
	jp8000::P_OSC1_CTRL1, jp8000::P_OSC1_CTRL2, jp8000::P_AMP_R, jp8000::P_DELAY_LEVEL,
};
// The fifth and the sixth are the two controls of oscillator 1: these names are
// what a controller that does not know the waveform shows (Push Knobs next to
// the replica); the surface shows what the waveform makes of them (kCtrl1Names).
constexpr const char* kEncoderLabels[push::kEncoders] = {"Cutoff", "Reso", "Flt Env", "F Decay", "Ctrl 1", "Ctrl 2", "A Rel", "Dly Lvl"};
// What the two sliders of oscillator 1 are, by its waveform: the table printed
// on the panel [Manual p.55-56].
constexpr const char* kCtrl1Names[jp8000::W1_COUNT][2] = {
	{"Detune", "Mix"},         // Super Saw
	{"Offset", "LFO1Dep"},    // Triangle Mod
	{"NoiseCut", "NoiseRes"},  // Noise: CUTOFF FREQ, RESONANCE
	{"Harmonic", "Feedback"},  // Feedback Osc: HARMONICS, FEEDBACK AMOUNT
	{"PulseWid", "PWM Dep"},   // square: PW, PWM DEPTH
	{"Shape", "LFO1Dep"},     // sawtooth
	{"Shape", "LFO1Dep"},     // triangle
};
// And those of oscillator 2: PULSE WIDTH and PWM DEPTH on the panel, which the
// engine takes as SHAPE and LFO 1 DEPTH with the sawtooth and the triangle.
constexpr const char* kCtrl2Names[jp8000::W2_COUNT][2] = {
	{"PulseWid", "PWM Dep"}, {"Shape", "LFO1Dep"}, {"Shape", "LFO1Dep"},
};
constexpr const char* kWaveNames[jp8000::W1_COUNT] = {"SuperSaw", "Tri Mod", "Noise", "Feedback", "Square", "Saw", "Triangle"};

enum Lower { L_LATCH, L_MONO, L_HOLD, L_RESET, L_ARP, L_ARPMODE, L_RANGE, L_FILTER };
// With Shift.
constexpr int kLowerPorta = 0, kLowerSync = 1, kLowerPressure = 2, kLowerWave = 3, kLowerRing = 4, kLowerVelocity = 5,
              kLowerSlope = 6, kLowerRibbon = 7;
constexpr int kSceneSounds = push::kSceneButtons;  // scene 1-8: the presets 1-8
constexpr int kSceneMore = 4;                      // Shift + scene 1-4: the presets after the eighth
constexpr int kSceneInit = 4;                      // Shift + scene 5: the blank panel
constexpr int kSceneBeat = 5;                      // Shift + scene 6-8: the beat of the arpeggiator
constexpr int kSceneBeats[3] = {jp8000::BEAT_8, jp8000::BEAT_16, jp8000::BEAT_32};

constexpr int kKeyRows = 4;         // poly: rows 0-3 are the keyboard
constexpr int kRowDegrees = 3;      // degrees between two keyboard rows, as in Keys
constexpr int kChordNotes = theory::kMaxChordSize;
constexpr int kMaxOctave = 2;
// The octave of the bottom left pad, from C4: a bass when the machine has one
// voice (the root in octave 1), the middle of the keyboard otherwise (octave 3,
// as on the Juno and the Jupiter-8).
constexpr int kMonoOctave = -3, kPolyOctave = -1;
constexpr int kLowestNote = 0, kHighestNote = 127;
constexpr push::PushColor kHue = push::PushColor::Cyan;
// Chord rows, from row 4 up.
constexpr theory::ChordFlavor kFlavors[4] = {
	theory::ChordFlavor::Basic, theory::ChordFlavor::Wide, theory::ChordFlavor::Seventh, theory::ChordFlavor::Ninth,
};
// The pressure of the pads: nothing below a fifth of the way, so that a pad
// simply struck does not push the lever.
constexpr float kPressureFloor = 0.2f;
// What Shift + lower 8 gives RIBBON AMOUNT when it chooses a destination and
// the amount is at nothing: half the travel of a slider from the middle of the
// strip to its end, so that the button is heard.
constexpr float kRibbonAmount = 64.f;
// A new gesture under the latch: the notes that were kept are let go this many
// samples after the new ones went down. The engine starts a key one sample
// after its gate: by then it has the new note, and LEGATO has heard them tied.
constexpr int kLeaveSamples = 2;

// The factory presets: a name of eight characters for the display, by the name
// the replica gives each (presets.hpp). A preset the table does not know takes
// the first eight characters of its own name.
constexpr int kMaxSounds = 16;  // two pages of scene buttons
struct SoundName {
	const char* title;
	const char* name;
};
constexpr SoundName kSoundNames[] = {
	{"Super Saw Lead", "SSawLead"}, {"Super Saw Pad", "SSaw Pad"}, {"Feedback Lead", "FdbkLead"},
	{"Sync Lead", "SyncLead"}, {"Triangle Mod Bell", "TriMBell"}, {"X-Mod Metal", "XModMetl"},
	{"Arp Pluck Delay", "ArpPluck"}, {"Resonant Bass 24", "ResBas24"}, {"Rolling Bass 1", "RollBas1"},
	{"Rolling Bass 2", "RollBas2"}, {"Deep Long Bass", "DeepBass"},
};

struct In {
	// The jacks of the strip, as the replica's module hands them to the engine:
	// the polyphonic cable (V/OCT, GATE, VELO), BEND, MOD and CLOCK.
	jp8000::Inputs jacks;
	// RIBBON, +/-5 V: it moves the destination of the ribbon, as on the replica.
	float ribbon = 0.f;
	bool ribbonOn = false;  // a cable is in RIBBON
	// A Chords next door (core/NoteLink.hpp), where no cable is in GATE.
	core::NoteFrame link;
	bool linked = false;
};

struct Out {
	float left = 0.f, right = 0.f;  // volts
	int voices = 0;                 // sounding
	bool arpStep = false;           // the arpeggio played a note at this sample
};

struct Surface {
	jp8000::Engine engine;
	jp8000::Patch patch;   // what the params make, read every kControl samples as the replica's module does
	float knob[P_COUNT];
	int patchWait = 0;     // samples until the params are read again
	float ribbonBend = 0.f;  // what the ribbon adds to the bender, in volts (its destination on PITCH)

	// The factory presets, copied once from the replica's table: the audio
	// thread reads these arrays only.
	int sounds = 0;
	float soundValue[kMaxSounds][P_COUNT];
	char soundName[kMaxSounds][9];
	char soundTitle[kMaxSounds][28];  // the replica's own name, for the menu
	int sound = -1;                   // the one called last, -1 = none (the blank panel)

	// What each pad plays while it is down (MIDI notes, -1 = nothing).
	int8_t padNotes[push::kPadCount][kChordNotes];
	bool padDown[push::kPadCount] = {};
	float padPressure[push::kPadCount] = {};
	uint8_t refs[128] = {};       // pads (or the latch) holding each note
	bool latchedNote[128] = {};   // kept by the latch
	bool leaving[128] = {};       // kept until now: let go once the new notes are heard
	int leaveWait = 0;            // samples until they are
	bool latch = false;
	theory::Chord lastChord;      // for the voice leading
	int litRow = -1, litCol = -1; // the chord pad played last
	int octave = 0;
	float strip = 0.f;            // the strip from its rest position, -1..1: the ribbon, or the bender
	float lever = 0.f;            // Shift + strip: the modulation lever, 0..1, where it was left
	bool stripTouched = false, stripLever = false;
	float stripRest;
	float pressure = 0.f;         // 0..1, the hardest of the pads held
	bool pressureOn = false;      // the pressure pushes the modulation lever (Shift + lower 3)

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
		float velocity = 0.f;  // volts of VELO, 0..10
	};
	Key key[jp8000::kKeys];
	int8_t noteKey[128];                // the key of each note the pads hold, -1 = none
	int8_t linkKey[core::kLinkVoices];  // the key of each voice of the driver
	bool linkBass = false;              // the driver's chord was cut down to its bass
	int cable = 0;                      // channels the real cable has
	int modeSeen = 0;                   // MONO and ARPEGGIATOR as the engine had them at the last sample
	bool voiced = true;                 // the engine ran at the last sample

	// Core's clock on the arpeggiator.
	int pulse = 0;            // samples the clock stays high
	bool edge = false;        // a step of Core started since the last sample
	int sinceTick = -1;       // samples since Core's last tick, -1 = none since it started
	int sinceStep = -1;       // samples since Core's last step
	float tickLength = 0.f;   // Core's last whole tick, in samples; 0 = none measured yet
	bool coreClock = false;   // Core had the clock of the arpeggio at the last sample
	bool cableClock = false;  // a cable in CLOCK had it
	bool listened = false;    // the engine's arpeggiator was counting Core's clock at the last sample

	// What Select and Shift show, and the two-second messages (core/Guide.hpp).
	core::Guide guide;

	// One level of undo: the panel as it was before a preset was called over it
	// (the retouches a call discards). A second Undo puts the preset back.
	struct Undo {
		uint32_t serial = 0;  // one more each time something is kept (Instrument::undoStamp)
		bool armed = false, undone = false;
		float knob[P_COUNT] = {};
		int sound = -1;
		char what[24] = {};
	} undo;
	void keepPanel() {
		for (int i = 0; i < P_COUNT; i++)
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
		for (int i = 0; i < P_COUNT; i++) {
			float now = knob[i];
			knob[i] = undo.knob[i];
			undo.knob[i] = now;
		}
		int now = sound;
		sound = undo.sound;
		undo.sound = now;
		undo.undone = !undo.undone;
		patchWait = 0;
		guide.say("%s: %s", undo.undone ? "UNDO" : "REDO", undo.what);
	}

	Surface() {
		// The panel opens blank, as the replica's module does: the centre sawtooth
		// of the Super Saw alone, the filter open, an organ envelope. VOLUME alone
		// is lower (kOpenVolume).
		openingValues(knob);
		jp8000::patchFromParams(knob, patch);
		// The replica's table allocates (a vector): read here, once, on the
		// thread that builds the module.
		for (const jp8000::PresetDef& p : jp8000::factoryPresets()) {
			if (sounds >= kMaxSounds)
				break;
			jp8000::presetParams(p, soundValue[sounds]);
			std::snprintf(soundTitle[sounds], sizeof(soundTitle[sounds]), "%s", p.name);
			std::snprintf(soundName[sounds], sizeof(soundName[sounds]), "%s", p.name);
			for (const SoundName& n : kSoundNames)
				if (!std::strcmp(n.title, p.name))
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
		if (sr != engine.sampleRate)
			engine.setSampleRate(sr);
	}

	// --- the panel ----------------------------------------------------------------
	/// A switch within its range.
	int place(int id) const {
		const jp8000::ParamInfo& info = jp8000::kParams[id];
		int v = position(knob, id), lo = static_cast<int>(info.min), hi = static_cast<int>(info.max);
		return v < lo ? lo : (v > hi ? hi : v);
	}
	bool on(int id) const { return knob[id] > 0.5f; }
	int wave1() const { return place(jp8000::P_OSC1_WAVE); }
	int wave2() const { return place(jp8000::P_OSC2_WAVE); }
	int monoMode() const { return place(jp8000::P_MONO); }
	/// One note at a time: MONO or LEGATO, or the Feedback Osc, which "only one
	/// note at a time will sound" with (jp8000::Engine::isMono).
	bool mono() const { return monoMode() != jp8000::MONO_OFF || wave1() == jp8000::W1_FEEDBACK; }
	bool arpOn() const { return on(jp8000::P_ARP_ON); }
	int beat() const { return place(jp8000::P_ARP_BEAT); }
	int ribbonDest() const { return place(jp8000::P_RIBBON_DEST); }
	/// One voice and nothing to arpeggiate: of a chord, only one note can sound.
	bool bassOnly() const { return mono() && !arpOn(); }

	/// A factory preset onto the panel: every param of the replica where the
	/// preset has it (what its Rack preset does, VOLUME included), with one Undo
	/// for the panel it replaces.
	void callSound(int n) {
		if (n < 0 || n >= sounds)
			return;
		keepPanel();
		std::snprintf(undo.what, sizeof(undo.what), "preset %d %s", n + 1, soundName[n]);
		for (int i = 0; i < P_COUNT; i++)
			knob[i] = soundValue[n][i];
		sound = n;
		patchWait = 0;
	}
	/// The blank panel, as the module opens.
	void callInit() {
		keepPanel();
		std::snprintf(undo.what, sizeof(undo.what), "blank panel");
		openingValues(knob);
		sound = -1;
		patchWait = 0;
	}

	// --- keys ---------------------------------------------------------------------
	/// The arpeggiator keeps the note of this channel in its chord though the key
	/// is up (ARP HOLD).
	bool kept(int ch) const { return voiced && patch.arpOn && engine.arp.member[ch] && !engine.arp.down[ch]; }
	/// A channel for one more note, -1 when the sixteen are taken: the lowest
	/// that is free, so that the notes struck together are read by the engine in
	/// the order they were struck. Not one whose note ARP HOLD keeps while
	/// another will do: on the keyboard a new key adds to the chord, it does not
	/// take the place of a note of it.
	int takeKey(float pitch, float velocity) {
		for (int pass = 0; pass < 2; pass++)
			for (int i = 0; i + cable < jp8000::kKeys; i++) {
				if (key[i].state != Key::FREE || (pass == 0 && kept(cable + i)))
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
		if (i < 0 || i >= jp8000::kKeys || key[i].state != Key::DOWN)
			return;
		key[i].state = key[i].seen ? Key::LIFTED : Key::TAPPED;
	}

	static bool onKeyboard(int note) { return note >= kLowestNote && note <= kHighestNote; }

	void noteOn(int note, float velocity) {
		if (!onKeyboard(note))
			return;
		if (latchedNote[note] || leaving[note]) {  // struck again under the latch: it is the pad's now
			latchedNote[note] = leaving[note] = false;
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
	/// The latch lets everything go (it was switched off).
	void releaseLatched() {
		for (int n = 0; n < 128; n++)
			if (latchedNote[n] || leaving[n]) {
				latchedNote[n] = leaving[n] = false;
				noteOff(n);
			}
		leaveWait = 0;
	}
	/// A new gesture under the latch: what was kept goes, but only once the
	/// engine has the new keys beside it (process() lets it go), so that LEGATO
	/// ties the new note to the kept one and the arpeggio goes on with it.
	void leaveLatched() {
		for (int n = 0; n < 128; n++)
			if (latchedNote[n]) {
				latchedNote[n] = false;
				leaving[n] = true;
				leaveWait = kLeaveSamples;
			}
	}
	void letGo() {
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
	/// Every key of the surface up at once (a reset of the module).
	void forgetKeys() {
		for (int n = 0; n < 128; n++) {
			refs[n] = 0;
			latchedNote[n] = leaving[n] = false;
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
		leaveWait = 0;
		pressure = 0.f;
	}

	/// The note of a keyboard pad, -1 when the pad is a chord or off the MIDI notes.
	int keyNote(int row, int col, const Context& c) const {
		bool one = mono();
		if (!one && row >= kKeyRows)
			return -1;
		int note = theory::degreePitch(*c.scale, c.root, col + kRowDegrees * row, octave + (one ? kMonoOctave : kPolyOctave)) + 60;
		return onKeyboard(note) ? note : -1;
	}

	void padPress(int row, int col, int value, const Context& c) {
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
			theory::Chord chord = theory::buildChord(*c.scale, c.root, col, kFlavors[row - kKeyRows], octave);
			chord = theory::voiceLead(lastChord, chord);
			lastChord = chord;
			litRow = row;
			litCol = col;
			for (int i = 0; i < chord.size && i < kChordNotes; i++) {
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
			if (latch && !latchedNote[note] && !leaving[note] && refs[note] == 1)
				latchedNote[note] = true;  // the latch keeps it
			else
				noteOff(note);
		}
		hardest();
	}

	/// The pressure the lever gets: the hardest of the pads held.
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
				stripLever = e.down && c.shift;
				if (!e.down)
					strip = 0.f;  // the ribbon and the bender spring back, the lever stays
				break;
			case T::Strip:
				if (stripLever) {  // Shift + strip: the modulation lever, from the bottom up
					lever = e.strip < 0.f ? 0.f : (e.strip > 1.f ? 1.f : e.strip);
					// It stays where it is left, and no knob of the panel shows where.
					guide.say("LEVER: %d %%", static_cast<int>(std::lround(lever * 100.f)));
				}
				else  // the ribbon, around the rest position of the strip
					strip = e.strip < stripRest ? (e.strip - stripRest) / stripRest : (e.strip - stripRest) / (1.f - stripRest);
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
					const jp8000::ParamInfo& info = jp8000::kParams[kEncoderParam[i]];
					machine::KnobDef k{"", info.min, info.max, info.def, false};
					knob[kEncoderParam[i]] = machine::nudge(k, knob[kEncoderParam[i]], e.delta, c.shift);
					patchWait = 0;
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
		const jp8000::ParamInfo& info = jp8000::kParams[id];
		int lo = static_cast<int>(info.min), count = static_cast<int>(info.max) - lo + 1;
		knob[id] = static_cast<float>(lo + (place(id) - lo + 1) % count);
		patchWait = 0;
	}

	void lowerDown(int index, bool shift) {
		using namespace jp8000;
		if (shift) {
			switch (index) {
				case kLowerPorta: cycle(P_PORTAMENTO); break;
				case kLowerSync: cycle(P_OSC2_SYNC); break;
				case kLowerPressure: pressureOn = !pressureOn; break;
				case kLowerWave: cycle(P_OSC1_WAVE); break;
				case kLowerRing: cycle(P_RING); break;
				case kLowerVelocity: cycle(P_VELOCITY); break;
				case kLowerSlope: cycle(P_FLT_SLOPE); break;
				default:
					// The next destination of the ribbon. An amount left at nothing
					// would leave the strip dead: it is given half a slider.
					cycle(P_RIBBON_DEST);
					if (ribbonDest() != RIBBON_OFF && std::fabs(knob[P_RIBBON_AMOUNT]) < 0.5f)
						knob[P_RIBBON_AMOUNT] = kRibbonAmount;
					break;
			}
			return;
		}
		switch (index) {
			case L_LATCH:
				latch = !latch;
				if (!latch)
					releaseLatched();
				break;
			case L_MONO: cycle(P_MONO); break;
			case L_HOLD: cycle(P_ARP_HOLD); break;
			case L_RESET: cycle(P_PHASE_RESET); break;
			case L_ARP: cycle(P_ARP_ON); break;
			case L_ARPMODE: cycle(P_ARP_MODE); break;
			case L_RANGE: cycle(P_ARP_RANGE); break;
			default: cycle(P_FLT_TYPE); break;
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
		else {
			knob[jp8000::P_ARP_BEAT] = static_cast<float>(kSceneBeats[index - kSceneBeat]);
			patchWait = 0;
		}
	}

	// --- clock --------------------------------------------------------------------
	/// One 24 ppqn tick of Push Core: a step of the arpeggio when it is due.
	void onTick(int64_t tick, const Context& c) {
		// How long the tick that ends here was (see stepSeconds()).
		if (sinceTick > 0)
			tickLength = static_cast<float>(sinceTick);
		sinceTick = 0;
		if (!stepDue(tick, c.swing, beat()))
			return;
		sinceStep = 0;
		edge = true;
		// A millisecond: long enough for the engine to see it high and low again
		// at any rate, far shorter than the shortest step.
		int samples = static_cast<int>(engine.sampleRate * 0.001f);
		pulse = samples < 1 ? 1 : samples;
	}

	/// Core went back to the start: the arpeggio too, on its first note. The
	/// engine has no reset input; this is the state it has when a chord is
	/// played with the arpeggiator at rest (Jp8000.hpp, Arp::keyDown()).
	void onTransportReset() {
		pulse = 0;
		edge = false;
		sinceStep = -1;
		engine.arp.position = -1;
		engine.arp.direction = 1;
	}

	/// The length of a step of Core's clock, in seconds: the ticks of the beat
	/// at the length of Core's last tick. Before Core has given two ticks, the
	/// step TEMPO and the beat make.
	float stepSeconds() const {
		if (tickLength > 0.f)
			return tickLength * static_cast<float>(kBeatTicks[beat()]) / engine.sampleRate;
		return 60.f / (jp8000::clampf(patch.tempo, 20.f, 250.f) * jp8000::stepsPerBeat(patch.arpBeat));
	}

	/// The module was reset: nothing held, no preset called. The params go back
	/// to their defaults by themselves.
	void reset() {
		engine.reset();
		forgetKeys();
		latch = false;
		lastChord = theory::Chord();
		litRow = litCol = -1;
		strip = lever = 0.f;
		stripTouched = stripLever = false;
		pulse = 0;
		edge = false;
		sinceTick = sinceStep = -1;
		tickLength = 0.f;
		sound = -1;
		patchWait = 0;
	}

	/// The Push went to another instrument: the pads are released, what the
	/// latch (or ARP HOLD) keeps stays, and so does the lever.
	void releaseAll() {
		for (int row = 0; row < push::kPadRows; row++)
			for (int col = 0; col < push::kPadCols; col++)
				padRelease(row, col);
		strip = 0.f;
		pressure = 0.f;
		stripTouched = stripLever = false;
		guide.release();
	}

	// --- audio --------------------------------------------------------------------
	/// The voices of the driver next door as keys. A voice whose pitch moves
	/// while its gate stays up keeps its channel: the engine plays it without a
	/// new attack, as it plays the tied notes of a cable. One voice and no
	/// arpeggio: the bass, the lowest note of the chord an octave down, as the
	/// BASS jack of Chords and the mono synths have it.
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
				continue;
			}
			float pitch = f.pitch[from] - (bass ? 1.f : 0.f);
			if (k < 0)
				k = static_cast<int8_t>(takeKey(pitch, 10.f * f.vel[from]));
			else
				key[k].pitch = pitch;
		}
	}

	/// One sample. `voiceOn` false: silence, and the engine does not run.
	Out process(const In& in, const Context& c, bool voiceOn = true) {
		Out out;
		float dt = 1.f / engine.sampleRate;
		guide.advance(dt);
		int n = in.jacks.channels;
		n = n < 0 ? 0 : (n > jp8000::kKeys ? jp8000::kKeys : n);
		// A cable plugged, unplugged or wider: the keys of the surface move to
		// other channels. They are all up for this sample, so that each note is
		// struck again where it now is instead of sliding into its neighbour.
		bool moved = n != cable;
		cable = n;

		// The strip is the ribbon when the ribbon has a destination: it adds to a
		// cable in RIBBON, and moves that destination on top of where its knob is.
		// The params are read every kControl samples, as the replica's module
		// reads them; a move made from the Push is read at once.
		bool toRibbon = ribbonDest() != jp8000::RIBBON_OFF;
		if (--patchWait <= 0) {
			patchWait = jp8000::kControl;
			float v[P_COUNT];
			for (int i = 0; i < P_COUNT; i++)
				v[i] = knob[i];
			float ribbon = (in.ribbonOn ? in.ribbon : 0.f) + (toRibbon ? 5.f * strip : 0.f);
			ribbonBend = in.ribbonOn || (toRibbon && strip != 0.f) ? jp8000::applyRibbon(v, ribbon) : 0.f;
			jp8000::patchFromParams(v, patch);
		}
		// MONO or the arpeggiator changed: the engine stops every note, and the
		// keys that are down stay silent until they are struck again. Those of
		// the surface are all up for this sample: what the pads hold (or the
		// latch keeps) goes on in the new mode, and into the arpeggio.
		int mode = (jp8000::Engine::isMono(patch) ? 2 : 0) | (patch.arpOn ? 1 : 0);
		bool turned = mode != modeSeen;
		modeSeen = mode;

		if (!voiceOn) {
			// The engine does not run: it is left silent, with nothing held.
			if (voiced)
				engine.reset();
			voiced = false;
			pulse = 0;
			leaveWait = 0;
			letGo();
		}
		takeLink(in);

		jp8000::Inputs ei = in.jacks;
		ei.channels = cable;
		// Every note of the surface has a velocity of its own: those of a cable
		// with nothing in VELO have the standard one, as the engine plays them.
		if (!ei.velocityOn)
			for (int ch = 0; ch < cable; ch++)
				ei.velocity[ch] = kStandardVolts;
		ei.velocityOn = true;
		for (int i = 0; i + cable < jp8000::kKeys; i++) {
			Key& k = key[i];
			int ch = cable + i;
			bool down = (k.state == Key::DOWN && !moved && !turned) || k.state == Key::TAPPED;
			ei.gate[ch] = down ? 10.f : 0.f;
			ei.pitch[ch] = k.pitch;
			ei.velocity[ch] = k.velocity;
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
		// The strip is the bender while the ribbon has no destination. The lever
		// is where Shift + strip left it, or as far as the pads are pressed once
		// that is asked for; the jacks add to both.
		ei.bend = in.jacks.bend + ribbonBend + (toRibbon ? 0.f : 5.f * strip);
		ei.mod = in.jacks.mod + 10.f * (pressureOn && pressure > lever ? pressure : lever);

		// Core's clock is a cable in CLOCK while Core runs; a real cable there wins.
		cableClock = in.jacks.clockOn;
		coreClock = voiceOn && c.running && !cableClock;
		if (coreClock) {
			ei.clockOn = true;
			ei.clock = pulse > 0 ? 10.f : 0.f;
		}
		// The engine counts the time between two pulses only while its
		// arpeggiator is on and something is in CLOCK, and holds a note for a
		// share of that time: the first step after either would last what it had
		// counted, a sample at worst. When it starts counting Core's clock (Play,
		// ARPEGGIATOR switched on), its clock is put where a plug that had been
		// there all along would have left it: low unless a pulse is under way,
		// and as long ago as Core's last step (a whole step, on the first sample
		// of one). With the transport reset, this is all the surface writes into
		// the engine.
		bool listening = coreClock && patch.arpOn;
		if (listening && !listened) {
			engine.arp.clockHigh = pulse > 0 && !edge;
			engine.arp.sinceClock = edge || sinceStep < 0 ? stepSeconds() : static_cast<float>(sinceStep) * dt;
		}
		listened = listening;
		if (pulse > 0)
			pulse--;
		edge = false;
		if (!c.running)
			sinceTick = sinceStep = -1;
		else {
			sinceTick += sinceTick >= 0 ? 1 : 0;
			sinceStep += sinceStep >= 0 ? 1 : 0;
		}
		if (!voiceOn)
			return out;
		voiced = true;

		uint64_t arpNote = engine.heldAge[jp8000::Engine::kArpKey];
		jp8000::Outputs eo;
		engine.process(patch, ei, eo);
		out.left = eo.left;
		out.right = eo.right;
		out.voices = eo.voices;
		out.arpStep = engine.heldAge[jp8000::Engine::kArpKey] != arpNote;
		// What the latch kept until a new gesture: let go now that the engine has
		// had the new keys beside it.
		if (leaveWait > 0 && --leaveWait == 0)
			letGo();
		return out;
	}

	/// A pitch of the engine as a MIDI note.
	static int voltsNote(float volts) { return static_cast<int>(std::lround(volts * 12.f)) + 60; }
	/// The notes that count, whoever holds them: the pads and the latch, a
	/// cable, a Chords next door, and the chord ARP HOLD keeps.
	void counted(bool* held) const {
		for (int n = 0; n < 128; n++)
			held[n] = refs[n] > 0;
		for (int ch = 0; ch < jp8000::kKeys; ch++) {
			bool chord = patch.arpOn && engine.arp.member[ch];
			if (!chord && !engine.held[ch])
				continue;
			int n = voltsNote(chord ? engine.arp.pitch[ch] : engine.heldPitch[ch]);
			if (n >= 0 && n < 128)
				held[n] = true;
		}
	}
	/// The note the one voice plays (a key, or the note of the arpeggio), -1 = none.
	int soundingNote() const {
		int k = engine.monoNote;
		if (k < 0 || k >= jp8000::Engine::kNotes || !engine.held[k])
			return -1;
		return voltsNote(engine.heldPitch[k]);
	}
	int soundingVoices() const {
		int n = 0;
		for (const jp8000::Voice& v : engine.voices)
			n += v.active() ? 1 : 0;
		return n;
	}

	// --- Push view ----------------------------------------------------------------
	/// What an encoder of the first page is called: the two controls of
	/// oscillator 1 by what its waveform makes of them.
	const char* encoderLabel(int i) const {
		int id = kEncoderParam[i];
		if (id == jp8000::P_OSC1_CTRL1 || id == jp8000::P_OSC1_CTRL2)
			return kCtrl1Names[wave1()][id - jp8000::P_OSC1_CTRL1];
		return kEncoderLabels[i];
	}
	/// What the ribbon moves, in the eight characters of a column: `bender`
	/// while it has no destination (the strip is then the bender).
	const char* ribbonName() const {
		static const char* const kNames[jp8000::RIBBON_DESTS] = {
			"bender", "pitch", "Cutoff", "Reso", "", "", "Balance", "X-Mod", "Fine 2", "Flt Env", "LFO1Rate", "Level", "Chorus", "Delay",
		};
		int dest = ribbonDest();
		if (dest == jp8000::RIBBON_OSC1_CTRL1 || dest == jp8000::RIBBON_OSC1_CTRL2)
			return kCtrl1Names[wave1()][dest - jp8000::RIBBON_OSC1_CTRL1];
		return kNames[dest];
	}
	/// What steps the arpeggio right now: Core's beat, a cable, TEMPO.
	const char* stepName(const Context& c) const {
		if (cableClock)
			return "ext";
		return c.running ? kBeatNames[beat()] : "free";
	}
	const char* modeName() const {
		static const char* const kNames[jp8000::MONO_MODES] = {"poly", "mono", "legato"};
		// The Feedback Osc has one voice whatever MONO says.
		return monoMode() == jp8000::MONO_OFF && mono() ? "mono fdbk" : kNames[monoMode()];
	}

	void render(core::Canvas& cv, const Context& c) const {
		using push::PushColor;
		using push::Led;
		using push::ButtonColor;
		using namespace jp8000;
		bool one = mono();
		bool held[128];
		counted(held);
		int sounding = one ? soundingNote() : -1;
		int rows = one ? push::kPadRows : kKeyRows;
		for (int row = 0; row < rows; row++)
			for (int col = 0; col < push::kPadCols; col++) {
				int degree = theory::floorMod(col + kRowDegrees * row, c.scale->size);
				int note = keyNote(row, col, c);
				PushColor pc = note < 0 ? PushColor::Off                                       // off the MIDI notes
				             : note == sounding || (!one && held[note]) ? PushColor::White    // a note that counts, the one that sounds
				             : held[note] ? PushColor::Grey                                   // one voice: held under it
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

		static const ButtonColor kFour[4] = {ButtonColor::Green, ButtonColor::Yellow, ButtonColor::Amber, ButtonColor::Red};
		// Green = poly, red = mono, yellow = legato.
		static const ButtonColor kMono[MONO_MODES] = {ButtonColor::Green, ButtonColor::Red, ButtonColor::Yellow};
		// Yellow = high pass, red = band pass, green = low pass.
		static const ButtonColor kFilter[FILTER_TYPES] = {ButtonColor::Yellow, ButtonColor::Red, ButtonColor::Green};
		auto sw = [&](int i, bool lit, ButtonColor color) { cv.setLower(i, lit ? color : ButtonColor::Amber, lit ? Led::Full : Led::Dim); };
		bool arp = arpOn();
		if (c.shift) {
			sw(kLowerPorta, on(P_PORTAMENTO), ButtonColor::Green);
			sw(kLowerSync, on(P_OSC2_SYNC), ButtonColor::Green);
			sw(kLowerPressure, pressureOn, ButtonColor::Green);
			// Seven waveforms on four colours: the display names it at each press.
			cv.setLower(kLowerWave, kFour[wave1() & 3], Led::Full);
			sw(kLowerRing, on(P_RING), ButtonColor::Green);
			sw(kLowerVelocity, on(P_VELOCITY), ButtonColor::Green);
			// Green = 24 dB, yellow = 12 dB.
			cv.setLower(kLowerSlope, on(P_FLT_SLOPE) ? ButtonColor::Green : ButtonColor::Yellow, Led::Full);
			// Dim = the bender, green = the pitch, yellow = a slider or a knob.
			sw(kLowerRibbon, ribbonDest() != RIBBON_OFF, ribbonDest() == RIBBON_PITCH ? ButtonColor::Green : ButtonColor::Yellow);
		}
		else {
			sw(L_LATCH, latch, ButtonColor::Green);
			cv.setLower(L_MONO, kMono[monoMode()], Led::Full);
			sw(L_HOLD, on(P_ARP_HOLD), ButtonColor::Yellow);
			sw(L_RESET, on(P_PHASE_RESET), ButtonColor::Green);
			sw(L_ARP, arp, ButtonColor::Green);
			// Green = up, yellow = down, amber = up & down, red = random.
			cv.setLower(L_ARPMODE, kFour[place(P_ARP_MODE)], arp ? Led::Full : Led::Dim);
			cv.setLower(L_RANGE, kFour[place(P_ARP_RANGE)], arp ? Led::Full : Led::Dim);
			cv.setLower(L_FILTER, kFilter[place(P_FLT_TYPE)], Led::Full);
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
					bool lit = kSceneBeats[i - kSceneBeat] == beat();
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
		static const char* const kArpModes[ARP_MODES] = {"up", "dn", "u/d", "rnd"};
		cv.setBlock(0, 0, "JP-8000");
		std::snprintf(buf, sizeof(buf), "%s%s", sound >= 0 ? soundName[sound] : "blank", latch ? "  latch" : "");
		cv.setBlock(0, 1, buf);
		std::snprintf(buf, sizeof(buf), "%s%s%s", modeName(), on(P_ARP_HOLD) ? " hold" : "", on(P_PHASE_RESET) ? " rst" : "");
		cv.setBlock(0, 2, buf);
		if (!arp)
			std::snprintf(buf, sizeof(buf), "arp off  oct %+d", octave);
		else
			std::snprintf(buf, sizeof(buf), "arp %s %d %s %+d", kArpModes[place(P_ARP_MODE)], place(P_ARP_RANGE) + 1, stepName(c), octave);
		cv.setBlock(0, 3, buf);
		// The values are those the machine shows: 0 to 127, or -64 to +63.
		for (int i = 0; i < push::kEncoders; i++) {
			int id = kEncoderParam[i];
			cv.setColumn(1, i, encoderLabel(i));
			std::snprintf(buf, sizeof(buf), kParams[id].min < 0.f ? "%+d" : "%d", position(knob, id));
			cv.setColumn(2, i, buf);
		}
		guide.apply(cv, c.shift, [&](core::Legend& l, bool shiftLayer) { legend(l, shiftLayer, c); });
	}

	/// The names of the buttons (Select held, Shift held: core/Guide.hpp).
	void legend(core::Legend& l, bool shiftLayer, const Context&) const {
		using namespace jp8000;
		static const char* const kOnOff[2] = {"off", "on"};
		static const char* const kMono[MONO_MODES] = {"off", "on", "legato"};
		static const char* const kArpModes[ARP_MODES] = {"up", "down", "up&down", "random"};
		static const char* const kFilter[FILTER_TYPES] = {"HPF", "BPF", "LPF"};
		char name[9];
		if (shiftLayer) {
			l.setLower(kLowerPorta, "PORTA", kOnOff[on(P_PORTAMENTO)]);
			l.setLower(kLowerSync, "SYNC", kOnOff[on(P_OSC2_SYNC)]);
			l.setLower(kLowerPressure, "PRESSURE", pressureOn ? "lever" : "off");
			l.setLower(kLowerWave, "OSC1WAVE", kWaveNames[wave1()]);
			l.setLower(kLowerRing, "RING", kOnOff[on(P_RING)]);
			l.setLower(kLowerVelocity, "VELOCITY", kOnOff[on(P_VELOCITY)]);
			l.setLower(kLowerSlope, "SLOPE", on(P_FLT_SLOPE) ? "-24 dB" : "-12 dB");
			l.setLower(kLowerRibbon, "RIBBON", ribbonName());
			for (int i = 0; i < kSceneMore; i++)
				if (kSceneSounds + i < sounds)
					l.setScene(i, soundName[kSceneSounds + i], kSceneSounds + i == sound ? "on" : "");
			l.setScene(kSceneInit, "BLANK", "");
			for (int b = 0; b < 3; b++) {
				std::snprintf(name, sizeof(name), "BEAT%s", kBeatNames[kSceneBeats[b]]);
				l.setScene(kSceneBeat + b, name, kSceneBeats[b] == beat() ? "on" : "");
			}
			return;
		}
		l.setLower(L_LATCH, "LATCH", kOnOff[latch ? 1 : 0]);
		l.setLower(L_MONO, "MONO", kMono[monoMode()]);
		l.setLower(L_HOLD, "ARP HOLD", kOnOff[on(P_ARP_HOLD)]);
		l.setLower(L_RESET, "PH RESET", kOnOff[on(P_PHASE_RESET)]);
		l.setLower(L_ARP, "ARP", kOnOff[arpOn() ? 1 : 0]);
		l.setLower(L_ARPMODE, "ARP MODE", kArpModes[place(P_ARP_MODE)]);
		l.setLowerF(L_RANGE, "ARP RNGE", "%d oct", place(P_ARP_RANGE) + 1);
		l.setLower(L_FILTER, "FILTER", kFilter[place(P_FLT_TYPE)]);
		for (int i = 0; i < push::kSceneButtons && i < sounds; i++)
			l.setScene(i, soundName[i], i == sound ? "on" : "");
	}

	void status(char* buf, size_t size) const {
		std::snprintf(buf, size, "%s  %s%s%s  %d voices%s", sound >= 0 ? soundName[sound] : "blank", modeName(),
		              on(jp8000::P_ARP_HOLD) ? " hold" : "", arpOn() ? " arp" : "", soundingVoices(), latch ? "  latch" : "");
	}
};


// --- the Device button: the pages of controls after the first one ---------------
// Plain data (core/Device.hpp): for each encoder of a page, the Rack param of
// the module it turns, a name of eight characters at most and how the value
// reads. The first page is the one above. The replica's params are in the
// order of these pages (Panel.hpp): a page is eight params in a row.
//
// The two controls of each oscillator change meaning with its waveform, and
// their names follow: there is one set of pages per pair of waveforms (twenty-
// one in all, the same params at the same places under other names), and the
// module shows the set of the waveforms the panel is on (mapFor()). `kMap` is
// the set of the blank panel.
namespace device {

using namespace core;
using namespace jp8000;
constexpr int kRackParams = pushjp8000::P_COUNT;  // the module's params are this list (JP8000.cpp)
constexpr int kPageCount = 9;
constexpr const char* kOnOff = "OFF|ON";
// OSC 2 RANGE moves in semitones, with a WIDE at each end where FINE/WIDE sets
// the interval over four octaves.
constexpr const char* kRange2 =
	"-WIDE|-24|-23|-22|-21|-20|-19|-18|-17|-16|-15|-14|-13|-12|-11|-10|-9|-8|-7|-6|-5|-4|-3|-2|-1|0"
	"|+1|+2|+3|+4|+5|+6|+7|+8|+9|+10|+11|+12|+13|+14|+15|+16|+17|+18|+19|+20|+21|+22|+23|+24|+WIDE";

// A knob or a slider of the machine reads 0.0 to 10.0 over its travel here, one
// with a centre -5.0 to +5.0 (the law of every page); a switch names its
// positions, and a bend range is the number of semitones the machine shows.
struct Pages {
	DevicePage page[kPageCount];
};
constexpr Pages pagesFor(int wave1, int wave2) {
	return {{
		{"OSC 1+MIX", {
			{P_OSC1_WAVE, "Wave 1", DEV_SWITCH, "SUPERSAW|TRI MOD|NOISE|FEEDBACK|SQUARE|SAW|TRIANGLE"},
			{P_OSC1_CTRL1, kCtrl1Names[wave1][0], DEV_DIAL, nullptr}, {P_OSC1_CTRL2, kCtrl1Names[wave1][1], DEV_DIAL, nullptr},
			{P_OSC_BALANCE, "Balance", DEV_BIPOLAR, nullptr}, {P_XMOD, "X-Mod", DEV_DIAL, nullptr},
			{P_RING, "Ring", DEV_SWITCH, kOnOff}, {P_OSC2_WAVE, "Wave 2", DEV_SWITCH, "SQUARE|SAW|TRIANGLE"},
			{P_OSC2_SYNC, "Sync", DEV_SWITCH, kOnOff}}},
		{"OSC2+PITCH", {
			{P_OSC2_RANGE, "Range 2", DEV_SWITCH, kRange2}, {P_OSC2_FINE, "Fine 2", DEV_BIPOLAR, nullptr},
			{P_OSC2_CTRL1, kCtrl2Names[wave2][0], DEV_DIAL, nullptr}, {P_OSC2_CTRL2, kCtrl2Names[wave2][1], DEV_DIAL, nullptr},
			{P_OSC_LFO1, "Osc LFO1", DEV_BIPOLAR, nullptr}, {P_OSC_ENV, "Osc Env", DEV_BIPOLAR, nullptr},
			{P_OSC_ENV_A, "OEnv Atk", DEV_DIAL, nullptr}, {P_OSC_ENV_D, "OEnv Dec", DEV_DIAL, nullptr}}},
		{"FILTER", {
			{P_CUTOFF, "Cutoff", DEV_DIAL, nullptr}, {P_RESONANCE, "Reso", DEV_DIAL, nullptr},
			{P_KEY_FOLLOW, "Key Flw", DEV_BIPOLAR, nullptr}, {P_FLT_ENV, "Flt Env", DEV_BIPOLAR, nullptr},
			{P_FLT_LFO1, "Flt LFO1", DEV_BIPOLAR, nullptr}, {P_FLT_TYPE, "Type", DEV_SWITCH, "HPF|BPF|LPF"},
			{P_FLT_SLOPE, "Slope", DEV_SWITCH, "-12 dB|-24 dB"}, {P_MOD_DEST, "Mod Dest", DEV_SWITCH, "OSC 1+2|OSC 2|X-MOD"}}},
		{"ENVELOPES", {
			{P_FLT_A, "F Attack", DEV_DIAL, nullptr}, {P_FLT_D, "F Decay", DEV_DIAL, nullptr},
			{P_FLT_S, "F Sustn", DEV_DIAL, nullptr}, {P_FLT_R, "F Rel", DEV_DIAL, nullptr},
			{P_AMP_A, "A Attack", DEV_DIAL, nullptr}, {P_AMP_D, "A Decay", DEV_DIAL, nullptr},
			{P_AMP_S, "A Sustn", DEV_DIAL, nullptr}, {P_AMP_R, "A Rel", DEV_DIAL, nullptr}}},
		// The amplifier, LFO 1, and the rate of LFO 2 with the switch that says
		// which of its three depths the DEPTH knob of the panel shows.
		{"AMP+LFO 1", {
			{P_AMP_LEVEL, "Level", DEV_DIAL, nullptr}, {P_AMP_LFO1, "LFO1Pan", DEV_BIPOLAR, nullptr},
			{P_PAN_MODE, "Pan Mode", DEV_SWITCH, "OFF|AUTO|MANUAL"}, {P_LFO1_WAVE, "LFO1Wav", DEV_SWITCH, "TRIANGLE|SAW|SQUARE|S&H"},
			{P_LFO1_RATE, "LFO1Rate", DEV_DIAL, nullptr}, {P_LFO1_FADE, "LFO1Fad", DEV_DIAL, nullptr},
			{P_LFO2_RATE, "LFO2Rate", DEV_DIAL, nullptr}, {P_LFO2_SELECT, "LFO2 Sel", DEV_SWITCH, "PITCH|FILTER|AMP"}}},
		// The three depths of LFO 2 (the modulation lever: Shift + strip), and the
		// keyboard.
		{"LFO 2+KEYS", {
			{P_LFO2_PITCH, "LFO2Ptch", DEV_BIPOLAR, nullptr}, {P_LFO2_FILTER, "LFO2Flt", DEV_BIPOLAR, nullptr},
			{P_LFO2_AMP, "LFO2 Amp", DEV_BIPOLAR, nullptr}, {P_PORTA_TIME, "PortTim", DEV_DIAL, nullptr},
			{P_PORTAMENTO, "Porta", DEV_SWITCH, kOnOff}, {P_MONO, "Mono", DEV_SWITCH, "OFF|MONO|LEGATO"},
			{P_OSC_SHIFT, "OscShift", DEV_SWITCH, "-2|-1|0|+1|+2"}, {P_VELOCITY, "Velocity", DEV_SWITCH, kOnOff}}},
		{"EFFECTS", {
			{P_BASS, "Bass", DEV_BIPOLAR, nullptr}, {P_TREBLE, "Treble", DEV_BIPOLAR, nullptr},
			{P_CHORUS_LEVEL, "Chorus", DEV_DIAL, nullptr},
			{P_CHORUS_TYPE, "ChoType", DEV_SWITCH,
				"CHO SLOW|CHO MID|CHO FAST|CHO CLR|FLG SLOW|FLG DEEP|FLG FAST|DEEP PHS|JET PHS|TWISTING|FREEZE 1|FREEZE 2"},
			{P_DELAY_TIME, "Dly Time", DEV_DIAL, nullptr}, {P_DELAY_FEEDBACK, "DlyFdbk", DEV_DIAL, nullptr},
			{P_DELAY_LEVEL, "Dly Lvl", DEV_DIAL, nullptr},
			{P_DELAY_TYPE, "Dly Type", DEV_SWITCH, "PAN L>R|PAN R>L|PAN SHRT|MONOSHRT|MONOLONG"}}},
		{"ARP+VOLUME", {
			{P_ARP_ON, "Arp", DEV_SWITCH, kOnOff}, {P_ARP_MODE, "ArpMode", DEV_SWITCH, "UP|DOWN|UP&DOWN|RANDOM"},
			{P_ARP_RANGE, "ArpRange", DEV_SWITCH, "1 OCT|2 OCT|3 OCT|4 OCT"}, {P_ARP_HOLD, "ArpHold", DEV_SWITCH, kOnOff},
			{P_TEMPO, "Tempo", DEV_DIAL, nullptr}, {P_ARP_BEAT, "Beat", DEV_SWITCH, "1/4|1/6|1/8|1/12|1/16|1/32"},
			{P_ARP_GATE, "Arp Gate", DEV_DIAL, nullptr}, {P_VOLUME, "Volume", DEV_DIAL, nullptr}}},
		// The CONTROLLER block of the machine: the bend ranges, the three widths
		// of velocity, the ribbon (the touch strip), and what Rack adds.
		{"CONTROLLER", {
			{P_BEND_UP, "Bend Up", DEV_NUMBER, nullptr}, {P_BEND_DOWN, "Bend Dn", DEV_NUMBER, nullptr},
			{P_VEL_LEVEL, "Vel>Lvl", DEV_BIPOLAR, nullptr}, {P_VEL_CUTOFF, "Vel>Cut", DEV_BIPOLAR, nullptr},
			{P_VEL_ENV, "Vel>FEnv", DEV_BIPOLAR, nullptr},
			{P_RIBBON_DEST, "RibDest", DEV_SWITCH,
				"OFF|PITCH|CUTOFF|RESO|OSC1 C1|OSC1 C2|BALANCE|X-MOD|OSC2FINE|FLT ENV|LFO1RATE|LEVEL|CHORUS|DELAY"},
			{P_RIBBON_AMOUNT, "Rib Amt", DEV_BIPOLAR, nullptr}, {P_PHASE_RESET, "PhaseRst", DEV_SWITCH, kOnOff}}},
	}};
}

struct Table {
	Pages of[W1_COUNT][W2_COUNT];
};
constexpr Table makeTable() {
	Table t{};
	for (int a = 0; a < W1_COUNT; a++)
		for (int b = 0; b < W2_COUNT; b++)
			t.of[a][b] = pagesFor(a, b);
	return t;
}
constexpr Table kTable = makeTable();

struct Maps {
	DeviceMap of[W1_COUNT][W2_COUNT];
};
constexpr Maps makeMaps() {
	Maps m{};
	for (int a = 0; a < W1_COUNT; a++)
		for (int b = 0; b < W2_COUNT; b++)
			m.of[a][b] = DeviceMap{kTable.of[a][b].page, kPageCount};
	return m;
}
constexpr Maps kMaps = makeMaps();

/// The pages under the names the two waveforms give the controls of their
/// oscillators.
inline const DeviceMap& mapFor(int wave1, int wave2) {
	wave1 = wave1 < 0 ? 0 : (wave1 >= W1_COUNT ? W1_COUNT - 1 : wave1);
	wave2 = wave2 < 0 ? 0 : (wave2 >= W2_COUNT ? W2_COUNT - 1 : wave2);
	return kMaps.of[wave1][wave2];
}
// The blank panel: the Super Saw on oscillator 1, a sawtooth on oscillator 2.
constexpr DeviceMap kMap = {kTable.of[W1_SUPER_SAW][W2_SAW].page, kPageCount};

}  // namespace device

}  // namespace pushjp8000
