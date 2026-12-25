#pragma once
// Push PS-3100 — the Korg PS-3100 played from the Push: pads and chords on its
// 48 keys, every one of them sounding at once, the twelve TEMPERAMENT ADJUST
// knobs under the encoders, and a roll for the basses. Pure C++17, no Rack
// dependency: tests/test_ps3100.cpp drives it with the host compiler.
//
// The sound is the engine of the PS-3100 replica ("PS 3100"). Common.hpp,
// Tones.hpp, Key.hpp, Mod.hpp, Total.hpp, Synth.hpp and Panel.hpp in this
// folder are copies of "Desktop\machines vcv\PS3100\src\dsp\", unchanged, and
// must be kept in sync with it (see ../README.txt, `make machines-check`).
// ps3100::Engine runs whole: the twelve oscillators and their dividers, a
// filter, an envelope and an amplifier per key, the three RESONATORS, the
// amplitude modulator, the ENSEMBLE, the two VCAs, MG1, MG2, the sample and
// hold, the general envelope generator, the two voltage processors and the
// built-in patch that a cable in a jack breaks. There is no voice to assign:
// a key that is down sounds, and the surface imposes no limit.
//
// The pads press the keys themselves (ps3100::Engine::pressKey / releaseKey,
// what the engine does with a channel of its cable one sample after the gate
// rises): 48 fixed keys, F2 to E6 on 8'. The replica's own V/OCT and GATE
// cable (sixteen channels, each one more key) is handed to the engine as the
// replica hands it, and a Push Chords next door plays through those channels
// when no cable is in GATE. A key that a pad and a channel hold is one key.
//
// One view, split like Chords above Keys (row 0 = bottom):
//   rows 7-4  chords of the mood: column = degree I..VII then I above, row =
//             flavour (plain, wide, seventh, ninth, from the bottom), voice
//             led from the previous chord (theory::buildChord / voiceLead,
//             as Chords, Juno, Polysix and Solina do); a note that falls off
//             the 48 keys comes back by octaves
//   rows 3-0  a polyphonic keyboard in the mood, laid out like Keys
//             (pad = degree col + 3 * row, roots lit); white = a key that is
//             down, grey = a key HOLD keeps; a pad off the 48 keys is dark
//   lower row    latch | HOLD | WAVE FORM | SCALE | RELEASE | ENSEMBLE | the
//                resonators by MG2 | TEMPER (the encoders on the twelve knobs)
//     + Shift    PHASE RESET | FM | FcM | AM (the three ON switches) | MG1
//                wave form | S/H or MG1 | what Push Core hears (FINAL OUT,
//                DIRECT OUT) | the momentary switch, while held
//   scene        the factory presets 1-8 (Presets.hpp, the replica's files)
//     + Shift    1-4 = presets 9-12, 5 = the blank panel, 6-8 = TEMPERAMENT
//                ADJUST on equal temperament, on just intonation and on the
//                mean tone scale, those two built on the root of the mood
//     + Repeat   held: the rate of the roll, 1/4 to 1/32t (as on Keys)
//   encoders     Cutoff, Peak, Expand, Attack, Decay, Resonance Intensity, MG2
//                Frequency, and the volume of the output Push Core hears
//     TEMPER     C to G, then G# to B and DRIFT: a cent a click (Shift: a
//                tenth of a cent)
//   touch strip  the control wheel: it has no spring and stays where the
//                finger leaves it (near the centre it falls into its detent)
//   Repeat       held: ROLL, the keys held are struck again on every step of
//                Push Core's clock, the gate half a step long. Let go with
//                Shift down, the roll stays on (Repeat again stops it).
//   Delete       every note the latch or HOLD keeps is let go
//   Octave -/+   keyboard and chords by octaves, within the 48 keys
// No velocity and no pressure: the instrument has neither. As on the machine
// the wheel and the momentary switch are wired to nothing but their jacks.
//
// The roll is the surface's: the PS-3100 has no arpeggiator. It only presses
// and lets go the keys, on the swung sixteenths of every instrument
// (machine::stepStarts); a key pressed between two steps waits for the next
// one (up to a tick late it is still in time), so the line stays on the grid.
// With PHASE RESET a rolled key restarts the oscillators at every step: no
// other key is down when it is struck. A cable keeps its own gates.
//
// The latch is the surface's, as in Juno, Polysix and Solina: what is kept is
// replaced by the next gesture. HOLD is the machine's (it needs ATTACK at 7).
//
// `knob` is the whole panel: the replica's Rack params, id for id
// (ps3100::ParamId); the module binds one Rack param to each entry. A factory
// preset (Presets.hpp, written from the replica's own preset files) moves the
// knobs and switches that make a sound, FINAL VOLUME among them, and leaves
// the others: the PHONE and DIRECT volumes, the wheel, the momentary switch.
// The panel draws its momentary switch from what process() publishes
// (`shownMomentary`): an atomic, the panel is drawn from the UI thread.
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

namespace pushps3100 {

using machine::Context;
namespace ps = ps3100;

// The module's params are the replica's list, under its ids: nothing is added.
constexpr int P_COUNT = ps::PARAMS_LEN;
// The keyboard: 48 keys from F2 (at 8').
constexpr int kKeys = ps::kKeys;
constexpr int kLowestKey = ps::kLowestMidi;
constexpr int kHighestKey = ps::kLowestMidi + ps::kKeys - 1;

inline bool isOn(const float* v, int id) {
	return v[id] > 0.5f;
}
/// Where a switch or a selector stands, from 0.
inline int position(const float* v, int id) {
	const ps::ParamInfo& info = ps::kPanel[id];
	return static_cast<int>(std::lround(ps::clampf(v[id], info.min, info.max) - info.min));
}

// The module opens with FINAL VOLUME (and DIRECT VOLUME) at 1.5, where the
// replica's normal setting has them at 5. Every key that is down adds to the
// mixture and nothing limits it: at 5 one key of the opening sawtooth is 6.6 V
// and the chord pads are 14 to 20 V. At 1.5 one key is 2.0 V, a triad 4.3 V
// (where the Juno's and the Jupiter-8's are) and the widest pads 6.0 V; over
// the eight moods no chord pad reaches 8 V, on FINAL OUT (6.4 V at most) or
// on DIRECT OUT (7.6 V). The factory presets carry their own FINAL VOLUME, as
// the replica set it.
constexpr float kOpeningVolume = 0.15f;
/// The panel as the module opens, and what the blank panel comes back to.
inline float openingValue(int id) {
	return id == ps::FINAL_VOL_PARAM || id == ps::DIRECT_VOL_PARAM ? kOpeningVolume : ps::kPanel[id].init;
}

// The eight encoders: the three of the filters (CUT OFF FREQ, PEAK, and EXPAND,
// how far the envelope of each key opens its own filter), the two times that
// make a pad or a pluck, the resonators against the direct sound, the speed of
// MG2 (it sweeps the resonators and turns the pulse width), and the volume: the
// only level of the machine, and every key held adds to it. The eighth encoder
// is the volume of the output Push Core hears (Surface::encoderParam).
constexpr int kEncoderParam[push::kEncoders] = {
	ps::CUTOFF_PARAM, ps::PEAK_PARAM, ps::EXPAND_PARAM, ps::ATTACK_PARAM,
	ps::DECAY_PARAM, ps::RESO_INT_PARAM, ps::MG2_FREQ_PARAM, ps::FINAL_VOL_PARAM,
};
constexpr const char* kEncoderLabels[push::kEncoders] = {"Cutoff", "Peak", "Expand", "Attack", "Decay", "ResoInt", "MG2Freq", "Fin Vol"};
constexpr int kVolumeEncoder = 7;
constexpr const char* kDirectLabel = "Dir Vol";

// The lower row: the latch, then the switches of the machine one flips while
// playing. With Shift: PHASE RESET first (what Rack added, for the rolling
// basses), the three ON switches of the modulations, what they carry, which
// output Push Core hears and the momentary switch.
enum Lower { L_LATCH, L_HOLD, L_WAVE, L_SCALE, L_RELEASE, L_ENSEMBLE, L_SWEEP, L_TEMPER };
enum ShiftLower { S_PHASE_RESET, S_FM, S_FCM, S_AM, S_MG1_WAVE, S_MOD_SOURCE, S_OUTPUT, S_MOMENTARY };
constexpr const char* kLowerNames[push::kRowButtons] = {"LATCH", "HOLD", "WAVE", "SCALE", "RELEASE", "ENSEMBLE", "RESO MG2", "TEMPER"};
constexpr const char* kShiftNames[push::kRowButtons] = {"PH RESET", "FM", "FcM", "AM", "MG1 WAVE", "MOD SRC", "CORE OUT", "MOMENTRY"};
constexpr const char* kWaveNames[6] = {"TRI", "SAW", "REC 1:1", "REC 1:2", "PULSE", "PWM"};
constexpr const char* kWaveShort[6] = {"TRI", "SAW", "REC", "REC2", "PULSE", "PWM"};
constexpr const char* kScaleNames[4] = {"16'", "8'", "4'", "2'"};
constexpr const char* kReleaseNames[3] = {"release", "half", "damped"};
constexpr const char* kReleaseShort[3] = {"long", "half", "damped"};
constexpr const char* kMg1WaveNames[6] = {"TRI", "SAW I", "SAW II", "REC", "PINK", "WHITE"};
// TEMPER: what the encoders are on.
enum TemperView { TEMPER_OFF, TEMPER_C_G, TEMPER_GS_B, TEMPER_VIEWS };
constexpr const char* kTemperViewNames[TEMPER_VIEWS] = {"off", "C-G", "G#-B"};

// Shift + scene: the presets after the eighth, the blank panel, and three
// temperaments. The two tables are those of the owner's manual of the machine
// [1-1, fig. 4], in cents from the note the scale is built on, as the
// replica's tools/make_presets.cpp has them for its presets 4 and 11 (there
// on C; here on the root of the mood).
constexpr int kSceneBlank = 4;
constexpr int kSceneTemperament = 5;
enum Temperament { T_EQUAL, T_JUST, T_MEAN_TONE, T_COUNT };
constexpr const char* kTemperamentNames[T_COUNT] = {"equal temperament", "just intonation", "mean tone"};
constexpr const char* kTemperamentKeys[T_COUNT] = {"EQUAL", "JUST", "MEANTONE"};
constexpr float kTemperamentCents[T_COUNT][12] = {
	{0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f},
	{0.f, 12.f, 4.f, 16.f, -14.f, -2.f, -10.f, 2.f, 14.f, -16.f, 18.f, -12.f},
	{0.f, -24.f, -7.f, 10.f, -14.f, 3.f, -21.f, -3.f, -27.f, -10.f, 7.f, -17.f},
};

constexpr int kKeyRows = 4;         // rows 0-3: the keyboard
constexpr int kRowDegrees = 3;      // degrees between two keyboard rows, as in Keys
constexpr int kChordNotes = theory::kMaxChordSize;
constexpr int kMaxOctave = 1;       // the pads stay on the 48 keys
constexpr int kDefaultRate = 4;     // of the roll: a sixteenth (core::kRepeatRateTicks)
// The centre detent of the wheel: let go within it, the wheel is at 0 V (the
// façade's wheel does the same under the mouse).
constexpr float kWheelDetent = 0.06f;
constexpr push::PushColor kHue = push::PushColor::Pink;
// Chord rows, from row 4 up.
constexpr theory::ChordFlavor kFlavors[4] = {
	theory::ChordFlavor::Basic, theory::ChordFlavor::Wide, theory::ChordFlavor::Seventh, theory::ChordFlavor::Ninth,
};
// What the display says while the panel is why nothing is heard, or why HOLD
// does nothing: the machine is switched that way, and nothing else on the Push
// says so.
constexpr const char* kHoldWaits = "HOLD waits for ATTACK 7 or more";
constexpr const char* kHoldKeeps = "HOLD keeps notes: Delete = let go";
constexpr const char* kVca1Silent = "VCA 1 ON, no GEG trigger: no sound";
constexpr const char* kVca2Silent = "VCA 2 ON, VP1 at 0 V: no sound";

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
	// The patch panel and the cable as the replica's module reads them
	// (Ps3100.cpp): `jacks.channels`, `pitch` and `gate` are the cable in V/OCT
	// and GATE (0 channels = no cable), `on` and `v` the fifteen jacks.
	ps::Inputs jacks;
	// A Push Chords next door (core/NoteLink.hpp), while it plays this synth.
	bool linked = false;
	core::NoteFrame link;
};

typedef ps::Outputs Out;

struct Surface {
	ps::Engine engine;
	float knob[P_COUNT];

	// What each pad plays while it is down (key 0 = the lowest F, -1 = nothing).
	int8_t padKeys[push::kPadCount][kChordNotes];
	bool padDown[push::kPadCount] = {};
	uint8_t refs[kKeys] = {};         // pads (or the latch) holding each key
	bool latchedKey[kKeys] = {};      // kept by the latch
	bool sent[kKeys] = {};            // the engine holds it for the pads
	bool struck[kKeys] = {};          // it went down since the last sample
	bool lifted[kKeys] = {};          // it came up since the last sample
	bool joined[kKeys] = {};          // rolling: it was down when the step started
	bool latch = false;
	theory::Chord lastChord;          // for the voice leading
	int litRow = -1, litCol = -1;     // the chord pad played last
	int octave = 0;

	// Which output Push Core hears. FINAL OUT is the instrument: resonators,
	// amplitude modulator, ensemble, VCAs, and the high-pass of the resonator
	// board, which thins the bass. DIRECT OUT is the 48 keys before all that,
	// with the whole low end.
	bool coreDirect = false;
	int temper = TEMPER_OFF;          // what the encoders are on
	bool momentary = false;           // the lower row holds the momentary switch
	bool stripTouched = false;
	float stripRest;

	// The roll, on Core's clock.
	bool roll = false, repeatHeld = false;
	bool rolling = false;             // at the last sample: the roll is on and Core runs
	int rollRate = kDefaultRate;      // index in core::kRepeatRateTicks
	bool rollGate = false;            // the open half of a step
	int rollSince = 0;                // ticks since the step started

	// The factory preset the panel is on (Presets.hpp), -1 = none.
	int factory = -1;
	// At the last sample, for the display: the panel is why nothing is heard.
	bool vca1Silent = false, vca2Silent = false;

	// The front panel (UI thread on the other side): the momentary switch is
	// down, by its own param or by the lower row.
	std::atomic<bool> shownMomentary{false};

	// What Select and Shift show, and the two-second messages (core/Guide.hpp).
	core::Guide guide;

	// One level of undo: the knobs and switches of a sound as they were before a
	// factory preset, the blank panel or a temperament was called over them (the
	// retouches a recall discards). A second Undo puts the change back.
	struct Undo {
		uint32_t serial = 0;  // one more each time something is kept (Instrument::undoStamp)
		bool armed = false, undone = false;
		float knob[P_COUNT] = {};
		int factory = -1;
		char what[40] = {};
	} undo;
	void keepPanel() {
		for (int i = 0; i < P_COUNT; i++)
			undo.knob[i] = knob[i];
		undo.factory = factory;
		undo.armed = true;
		undo.serial++;
		undo.undone = false;
	}
	void undoPress() {
		if (!undo.armed) {
			guide.say("UNDO: nothing to undo");
			return;
		}
		// The knobs and switches a sound is made of: the others (the PHONE and
		// DIRECT volumes, the wheel) are where the hand has them.
		for (int i = 0; i < P_COUNT; i++) {
			if (!ps::kPanel[i].preset)
				continue;
			float now = knob[i];
			knob[i] = undo.knob[i];
			undo.knob[i] = now;
		}
		int was = factory;
		factory = undo.factory;
		undo.factory = was;
		undo.undone = !undo.undone;
		guide.say("%s: %s", undo.undone ? "UNDO" : "REDO", undo.what);
	}

	Surface() {
		// The module opens on the normal setting, as the replica does, but for
		// the two volumes.
		for (int i = 0; i < P_COUNT; i++)
			knob[i] = openingValue(i);
		for (auto& pad : padKeys)
			for (int8_t& k : pad)
				k = -1;
		stripRest = push::stripValue(8192);
	}

	void setSampleRate(float sr) {
		// The keys stay as they are: the engine keeps them through a change of rate.
		if (sr != engine.sampleRate)
			engine.setSampleRate(sr);
	}

	// --- the panel -----------------------------------------------------------------
	/// What encoder 0..7 turns right now, -1 = nothing: the twelve TEMPERAMENT
	/// ADJUST knobs and DRIFT while TEMPER is on, else the first page, whose
	/// last encoder is the volume of the output Push Core hears.
	int encoderParam(int encoder) const {
		if (encoder < 0 || encoder >= push::kEncoders)
			return -1;
		if (temper == TEMPER_C_G)
			return ps::TEMPER_PARAM + encoder;
		if (temper == TEMPER_GS_B)
			return encoder < 4 ? ps::TEMPER_PARAM + 8 + encoder : (encoder == 4 ? static_cast<int>(ps::DRIFT_PARAM) : -1);
		if (encoder == kVolumeEncoder && coreDirect)
			return ps::DIRECT_VOL_PARAM;
		return kEncoderParam[encoder];
	}
	static bool isTemper(int id) { return id >= ps::TEMPER_PARAM && id < ps::TEMPER_PARAM + 12; }
	/// HOLD is on and ATTACK high enough for it to act (Key.hpp, kHoldArms).
	bool holdArmed() const { return isOn(knob, ps::HOLD_PARAM) && knob[ps::ATTACK_PARAM] >= ps::kHoldArms; }
	/// Keys HOLD keeps sounding with no finger on them.
	int heldByHold() const {
		int n = 0;
		for (const ps::Key& k : engine.keys)
			n += k.latched && !k.down;
		return n;
	}
	/// Keys that are down: the pads', the latch's, the cable's.
	int keysDown() const {
		int n = 0;
		for (int k = 0; k < kKeys; k++)
			n += refs[k] > 0 || engine.holders[k] > 0;
		return n;
	}

	/// A TEMPERAMENT ADJUST knob under an encoder: a cent a click, since the
	/// tables one tunes from are in whole cents; a tenth of a cent with Shift.
	void turnTemper(int id, int delta, bool fine) {
		float cents = knob[id] * ps::kTemperCents;
		if (fine)
			cents = std::round(cents * 10.f) / 10.f + 0.1f * static_cast<float>(delta);
		else
			cents = std::round(cents) + static_cast<float>(delta);
		knob[id] = ps::clampf(cents, -ps::kTemperCents, ps::kTemperCents) / ps::kTemperCents;
	}
	/// The twelve knobs are on that temperament, built on `root`.
	bool temperamentIs(int which, int root) const {
		for (int n = 0; n < 12; n++)
			if (knob[ps::TEMPER_PARAM + n] != kTemperamentCents[which][theory::floorMod(n - root, 12)] / ps::kTemperCents)
				return false;
		return true;
	}
	/// The twelve TEMPERAMENT ADJUST knobs at once: back to equal temperament,
	/// or on one of the two scales of the owner's manual, built on the root of
	/// the mood (the replica's presets have them on C). Undo brings the knobs back.
	void setTemperament(int which, const Context& c) {
		if (which < 0 || which >= T_COUNT)
			return;
		keepPanel();
		std::snprintf(undo.what, sizeof(undo.what), "%s", kTemperamentNames[which]);
		for (int n = 0; n < 12; n++)
			knob[ps::TEMPER_PARAM + n] = kTemperamentCents[which][theory::floorMod(n - c.root, 12)] / ps::kTemperCents;
		if (which == T_EQUAL)
			guide.say("TEMPERAMENT: equal");
		else
			guide.say("TEMPERAMENT: %.15s on %.2s", kTemperamentNames[which], theory::noteName(c.root));
	}

	// --- the factory presets ------------------------------------------------------------
	/// A factory preset onto the panel (a scene button, the Browse list, the
	/// module's menu), as Rack loads the replica's file: the params it names,
	/// FINAL VOLUME among them; the others stay (the PHONE and DIRECT volumes,
	/// the wheel, the momentary switch). Undo brings the panel back.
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
		guide.say("%s", sound.title);
	}
	/// The panel as the module opens: what makes a sound goes back there.
	void blankPanel() {
		keepPanel();
		std::snprintf(undo.what, sizeof(undo.what), "blank panel called");
		for (int i = 0; i < P_COUNT; i++)
			if (ps::kPanel[i].preset)
				knob[i] = openingValue(i);
		factory = -1;
		guide.say("blank panel");
	}
	/// The preset of that file name (the patch keeps the name, not the place).
	static int presetNamed(const char* file) {
		for (int i = 0; file && i < kPresetCount; i++)
			if (!std::strcmp(kPresets[i].file, file))
				return i;
		return -1;
	}
	/// What the panel is on: the short name of a factory preset, or "blank
	/// panel" when none was called.
	void soundName(char* buf, size_t size) const {
		if (factory >= 0 && factory < kPresetCount)
			std::snprintf(buf, size, "%s", kPresets[factory].name);
		else
			std::snprintf(buf, size, "blank panel");
	}

	// --- keys ---------------------------------------------------------------------
	static bool onKeyboard(int note) { return note >= kLowestKey && note <= kHighestKey; }

	void keyOn(int key) {
		if (latchedKey[key]) {  // struck again under the latch: it is the pad's now
			latchedKey[key] = false;
			if (--refs[key] == 0)
				lifted[key] = true;  // and a new key for the instrument
		}
		if (refs[key]++ == 0) {
			struck[key] = true;
			// Rolling: a key that comes within the first tick of a step is in
			// time for it (a hand a hair late); later, it waits for the next step.
			joined[key] = roll && rollGate && rollSince == 0;
		}
	}
	void keyOff(int key) {
		if (refs[key] == 0)
			return;
		if (--refs[key] == 0)
			lifted[key] = true;
	}
	void releaseLatched() {
		for (int k = 0; k < kKeys; k++)
			if (latchedKey[k]) {
				latchedKey[k] = false;
				keyOff(k);
			}
	}
	/// Delete: every note that sounds with no finger on it is let go, what the
	/// latch keeps and what HOLD keeps (on the machine a held note goes when its
	/// key is pressed again, or when HOLD is off and ATTACK under 3).
	void letGo() {
		releaseLatched();
		for (ps::Key& k : engine.keys)
			k.unlatch();
	}
	bool anyPadDown() const {
		for (bool d : padDown)
			if (d)
				return true;
		return false;
	}

	/// The MIDI note of a keyboard pad (as written, on 8'), -1 when it is off
	/// the 48 keys.
	int keyNote(int row, int col, const Context& c) const {
		if (row >= kKeyRows)
			return -1;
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
		int8_t* keys = padKeys[index];
		for (int i = 0; i < kChordNotes; i++)
			keys[i] = -1;
		if (row < kKeyRows) {
			int note = keyNote(row, col, c);
			keys[0] = static_cast<int8_t>(note < 0 ? -1 : note - kLowestKey);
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
				keys[i] = static_cast<int8_t>(note - kLowestKey);
			}
		}
		padDown[index] = true;
		for (int i = 0; i < kChordNotes; i++)
			if (keys[i] >= 0)
				keyOn(keys[i]);
	}

	void padRelease(int row, int col) {
		int index = row * push::kPadCols + col;
		if (!padDown[index])
			return;
		padDown[index] = false;
		for (int i = 0; i < kChordNotes; i++) {
			int key = padKeys[index][i];
			if (key < 0)
				continue;
			if (latch && !latchedKey[key] && refs[key] == 1)
				latchedKey[key] = true;  // the latch keeps it
			else
				keyOff(key);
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
				// Let go near the centre, the wheel falls into its detent.
				if (!e.down && stripTouched && std::fabs(knob[ps::WHEEL_PARAM]) < kWheelDetent)
					knob[ps::WHEEL_PARAM] = 0.f;
				stripTouched = e.down;
				break;
			case T::Strip:
				// The wheel has no spring: the strip puts it where the finger is, and
				// the rest position the strip reports when the finger leaves it is
				// not a gesture.
				if (stripTouched && std::fabs(e.strip - stripRest) > 1e-4f)
					knob[ps::WHEEL_PARAM] = ps::clampf(2.f * e.strip - 1.f, -1.f, 1.f);
				break;
			case T::LowerButton:
				if (e.index == S_MOMENTARY && !e.down)
					momentary = false;  // however Shift is by now
				else if (e.down)
					lowerDown(e.index, c.shift);
				break;
			case T::SceneButton:
				if (e.down)
					sceneDown(e.index, c);
				break;
			case T::Encoder: {
				int id = encoderParam(static_cast<int>(e.encoder));
				if (id < 0)
					break;
				if (isTemper(id))
					turnTemper(id, e.delta, c.shift);
				else {
					machine::KnobDef k{"", ps::kPanel[id].min, ps::kPanel[id].max, 0.f, false};
					knob[id] = machine::nudge(k, knob[id], e.delta, c.shift);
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
				else if (e.button == push::Button::Delete)
					letGo();
				break;
			default:
				break;
		}
	}

	void lowerDown(int index, bool shift) {
		auto toggle = [&](int id) { knob[id] = isOn(knob, id) ? 0.f : 1.f; };
		// A selector: the next position, and round to the first.
		auto next = [&](int id) {
			const ps::ParamInfo& info = ps::kPanel[id];
			float v = std::round(knob[id]) + 1.f;
			knob[id] = v > info.max ? info.min : v;
		};
		if (shift) {
			switch (index) {
				case S_PHASE_RESET: toggle(ps::PHASE_RESET_PARAM); break;
				case S_FM: toggle(ps::FM_ON_PARAM); break;
				case S_FCM: toggle(ps::FCM_ON_PARAM); break;
				case S_AM: toggle(ps::AM_ON_PARAM); break;
				case S_MG1_WAVE: next(ps::MG1_WAVE_PARAM); break;
				case S_MOD_SOURCE: toggle(ps::MVCA_SELECT_PARAM); break;
				case S_OUTPUT: coreDirect = !coreDirect; break;
				case S_MOMENTARY: momentary = true; break;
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
			case L_HOLD: toggle(ps::HOLD_PARAM); break;
			case L_WAVE: next(ps::WAVE_PARAM); break;
			case L_SCALE: next(ps::SCALE_PARAM); break;
			case L_RELEASE: next(ps::RELEASE_PARAM); break;
			case L_ENSEMBLE: toggle(ps::ENSEMBLE_PARAM); break;
			case L_SWEEP: toggle(ps::RESO_MG2_PARAM); break;
			case L_TEMPER: temper = (temper + 1) % TEMPER_VIEWS; break;
			default: break;
		}
	}

	void sceneDown(int index, const Context& c) {
		if (repeatHeld) {  // the rate of the roll, as on Keys
			rollRate = index;
			return;
		}
		if (!c.shift)
			loadPreset(index);
		else if (push::kSceneButtons + index < kPresetCount)
			loadPreset(push::kSceneButtons + index);
		else if (index == kSceneBlank)
			blankPanel();
		else if (index >= kSceneTemperament)
			setTemperament(index - kSceneTemperament, c);
	}

	// --- clock --------------------------------------------------------------------
	int rollTicks() const { return core::kRepeatRateTicks[rollRate < 0 ? 0 : (rollRate >= push::kSceneButtons ? push::kSceneButtons - 1 : rollRate)]; }
	void clearRoll() {
		rollGate = false;
		rollSince = 0;
		for (bool& j : joined)
			j = false;
	}
	/// One 24 ppqn tick of Push Core: a step of the roll when it is due (the
	/// keys held are struck), and the keys up half a step later.
	void onTick(int64_t tick, const Context& c) {
		if (!roll)
			return;
		int rate = rollTicks();
		if (rollDue(tick, c.swing, rate)) {
			rollGate = true;
			rollSince = 0;
			for (int k = 0; k < kKeys; k++) {
				joined[k] = refs[k] > 0;
				if (joined[k] && sent[k])
					lifted[k] = true;  // still down from the step before: struck again all the same
			}
		}
		else if (rollGate && ++rollSince >= (rate / 2 < 1 ? 1 : rate / 2))
			rollGate = false;
	}

	void onTransportReset() { clearRoll(); }

	/// The module was reset: silence, nothing held. The params go back to their
	/// defaults (the panel as it opens) by themselves.
	void reset() {
		engine.reset();
		for (int k = 0; k < kKeys; k++) {
			refs[k] = 0;
			latchedKey[k] = sent[k] = struck[k] = lifted[k] = joined[k] = false;
		}
		for (bool& d : padDown)
			d = false;
		latch = false;
		lastChord = theory::Chord();
		litRow = litCol = -1;
		octave = 0;
		coreDirect = false;
		temper = TEMPER_OFF;
		momentary = stripTouched = false;
		roll = repeatHeld = rolling = false;
		clearRoll();
		factory = -1;
		vca1Silent = vca2Silent = false;
	}

	/// The Push went to another instrument: the pads are released, what the
	/// latch keeps stays, and so does a roll that was left on.
	void releaseAll() {
		for (int row = 0; row < push::kPadRows; row++)
			for (int col = 0; col < push::kPadCols; col++)
				padRelease(row, col);
		momentary = stripTouched = false;
		if (repeatHeld) {
			repeatHeld = false;
			roll = false;
		}
		guide.release();
	}

	// --- audio --------------------------------------------------------------------
	/// One sample. `voiceOn` false: FINAL OUT, PHONES and DIRECT OUT are silent,
	/// the machine goes on: its control voltages and its triggers keep working.
	Out process(const In& in, const Context& c, bool voiceOn = true) {
		guide.advance(1.f / engine.sampleRate);
		ps::Params p;
		ps::readPanel(knob, p);
		if (momentary)
			p.momentary = true;
		shownMomentary.store(p.momentary, std::memory_order_relaxed);
		rolling = roll && c.running;

		// The keys of the pads. Those that come up first, then those that go
		// down: a note that replaces another finds no key down, which is what
		// PHASE RESET looks at. Rolling, a key is down from the start of a step
		// to its middle, if it was held when the step started. A key struck and
		// let go between two samples is still down for one.
		bool down[kKeys];
		for (int k = 0; k < kKeys; k++) {
			bool held = refs[k] > 0;
			down[k] = rolling ? held && joined[k] && rollGate : held || struck[k];
			if (sent[k] && (lifted[k] || !down[k])) {
				engine.releaseKey(k);
				sent[k] = false;
			}
			struck[k] = lifted[k] = false;
		}
		for (int k = 0; k < kKeys; k++)
			if (down[k] && !sent[k]) {
				engine.pressKey(k, p);
				sent[k] = true;
			}

		// The cable in V/OCT and GATE, as the replica hands it over; without one,
		// a Chords next door plays through the same channels.
		ps::Inputs ei = in.jacks;
		if (ei.channels <= 0 && in.linked) {
			int n = in.link.channels < 0 ? 0 : (in.link.channels > core::kLinkVoices ? core::kLinkVoices : in.link.channels);
			ei.channels = n > ps::kMaxChannels ? ps::kMaxChannels : n;
			for (int ch = 0; ch < ei.channels; ch++) {
				ei.pitch[ch] = in.link.pitch[ch];
				ei.gate[ch] = in.link.gate[ch];
			}
		}

		Out out;
		engine.process(p, ei, out);
		// A VCA in the path with nothing to open it: the display says so.
		vca1Silent = p.vca1On && !ei.on[ps::IN_VCA1] && p.kbdTrig == 0 && !ei.on[ps::IN_GEG_TRIG];
		vca2Silent = p.vca2On && !ei.on[ps::IN_VCA2] && !ei.on[ps::IN_VP1] && p.vp1B <= 0.02f;
		if (!voiceOn)
			out.v[ps::OUT_FINAL] = out.v[ps::OUT_PHONES] = out.v[ps::OUT_DIRECT] = 0.f;
		return out;
	}

	/// What Push Core gets: the output the owner chose.
	float coreOut(const Out& out) const { return out.v[coreDirect ? ps::OUT_DIRECT : ps::OUT_FINAL]; }

	// --- Push view ----------------------------------------------------------------
	void render(core::Canvas& cv, const Context& c) const {
		using push::PushColor;
		using push::Led;
		using push::ButtonColor;
		for (int row = 0; row < kKeyRows; row++)
			for (int col = 0; col < push::kPadCols; col++) {
				int degree = theory::floorMod(col + kRowDegrees * row, c.scale->size);
				int note = keyNote(row, col, c);
				if (note < 0) {  // off the 48 keys
					cv.setPad(row, col, PushColor::Off);
					continue;
				}
				int key = note - kLowestKey;
				const ps::Key& k = engine.keys[key];
				PushColor pc = refs[key] > 0 || engine.holders[key] > 0 ? PushColor::White  // a key that is down
				             : k.latched ? PushColor::Grey                                  // HOLD keeps it
				             : degree == 0 ? kHue
				             : theory::isThirdOrFifth(*c.scale, degree) ? push::dim(kHue) : PushColor::DarkGrey;
				cv.setPad(row, col, pc);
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

		auto sw = [&](int i, bool on, ButtonColor color) { cv.setLower(i, on ? color : ButtonColor::Amber, on ? Led::Full : Led::Dim); };
		if (c.shift) {
			sw(S_PHASE_RESET, isOn(knob, ps::PHASE_RESET_PARAM), ButtonColor::Green);
			sw(S_FM, isOn(knob, ps::FM_ON_PARAM), ButtonColor::Green);
			sw(S_FCM, isOn(knob, ps::FCM_ON_PARAM), ButtonColor::Green);
			sw(S_AM, isOn(knob, ps::AM_ON_PARAM), ButtonColor::Green);
			sw(S_MG1_WAVE, true, ButtonColor::Yellow);
			sw(S_MOD_SOURCE, isOn(knob, ps::MVCA_SELECT_PARAM), ButtonColor::Green);
			// Green: FINAL OUT, the instrument; red: DIRECT OUT, no resonators.
			cv.setLower(S_OUTPUT, coreDirect ? ButtonColor::Red : ButtonColor::Green, Led::Full);
			sw(S_MOMENTARY, momentary || isOn(knob, ps::MOMENTARY_PARAM), ButtonColor::Red);
		}
		else {
			sw(L_LATCH, latch, ButtonColor::Green);
			// HOLD on with ATTACK under 7 does nothing yet: yellow.
			sw(L_HOLD, isOn(knob, ps::HOLD_PARAM), holdArmed() ? ButtonColor::Red : ButtonColor::Yellow);
			sw(L_WAVE, true, ButtonColor::Yellow);
			static const ButtonColor kScaleColors[4] = {ButtonColor::Red, ButtonColor::Green, ButtonColor::Yellow, ButtonColor::Amber};
			sw(L_SCALE, true, kScaleColors[position(knob, ps::SCALE_PARAM) & 3]);
			static const ButtonColor kReleaseColors[3] = {ButtonColor::Green, ButtonColor::Yellow, ButtonColor::Red};
			sw(L_RELEASE, true, kReleaseColors[position(knob, ps::RELEASE_PARAM) % 3]);
			sw(L_ENSEMBLE, isOn(knob, ps::ENSEMBLE_PARAM), ButtonColor::Yellow);
			sw(L_SWEEP, isOn(knob, ps::RESO_MG2_PARAM), ButtonColor::Green);
			sw(L_TEMPER, temper != TEMPER_OFF, temper == TEMPER_C_G ? ButtonColor::Green : ButtonColor::Yellow);
		}
		for (int i = 0; i < push::kSceneButtons; i++) {
			if (repeatHeld) {  // the eight rates of the roll
				cv.setScene(i, i == rollRate ? ButtonColor::Green : ButtonColor::Amber, i == rollRate ? Led::Full : Led::Dim);
				continue;
			}
			int preset = c.shift ? push::kSceneButtons + i : i;
			if (preset < kPresetCount)
				cv.setScene(i, preset == factory ? ButtonColor::Green : ButtonColor::Amber, preset == factory ? Led::Full : Led::Dim);
			else if (i == kSceneBlank)
				cv.setScene(i, ButtonColor::Yellow, Led::Dim);
			else if (i >= kSceneTemperament) {
				bool on = temperamentIs(i - kSceneTemperament, c.root);
				cv.setScene(i, on ? ButtonColor::Green : ButtonColor::Amber, on ? Led::Full : Led::Dim);
			}
			else
				cv.setScene(i, ButtonColor::Off, Led::Off);
		}
		machine::drawHeld(cv, push::Button::Shift, c.shift);
		machine::drawHeld(cv, push::Button::OctaveDown, octave < 0);
		machine::drawHeld(cv, push::Button::OctaveUp, octave > 0);
		machine::drawHeld(cv, push::Button::Repeat, roll);
		cv.setButton(push::Button::Undo, undo.armed ? Led::Dim : Led::Off);

		char buf[40], name[16];
		if (temper != TEMPER_OFF)
			std::snprintf(buf, sizeof(buf), "TEMPER %s", kTemperViewNames[temper]);
		else
			std::snprintf(buf, sizeof(buf), "PS-3100%s", latch ? "  latch" : "");
		cv.setBlock(0, 0, buf);
		soundName(name, sizeof(name));
		cv.setBlock(0, 1, name);
		std::snprintf(buf, sizeof(buf), "%s %s %s", kWaveShort[position(knob, ps::WAVE_PARAM) % 6], kScaleNames[position(knob, ps::SCALE_PARAM) & 3],
		              kReleaseShort[position(knob, ps::RELEASE_PARAM) % 3]);
		cv.setBlock(0, 2, buf);
		if (roll)
			std::snprintf(buf, sizeof(buf), "oct %+d roll %s", octave, core::kRepeatRateNames[rollRate & 7]);
		else
			std::snprintf(buf, sizeof(buf), "oct %+d  %s", octave, coreDirect ? "D OUT" : "F OUT");
		cv.setBlock(0, 3, buf);
		// The values are what the circuit makes of each position: hertz and
		// seconds where the knob is a frequency or a time, cents for a
		// TEMPERAMENT ADJUST knob, else its dial, 0 to 10.
		for (int i = 0; i < push::kEncoders; i++) {
			int id = encoderParam(i);
			if (id < 0)
				continue;
			float v = knob[id];
			if (isTemper(id)) {
				cv.setColumn(1, i, theory::noteName(id - ps::TEMPER_PARAM));
				float cents = v * ps::kTemperCents;
				bool whole = std::fabs(cents - std::round(cents)) < 0.05f;
				std::snprintf(buf, sizeof(buf), whole ? "%+.0f c" : "%+.1f c", whole ? std::round(cents) + 0.f : cents);
			}
			else if (id == ps::DRIFT_PARAM) {
				cv.setColumn(1, i, "Drift");
				std::snprintf(buf, sizeof(buf), "%.1f", v * 10.f);
			}
			else {
				cv.setColumn(1, i, id == ps::DIRECT_VOL_PARAM ? kDirectLabel : kEncoderLabels[i]);
				if (id == ps::CUTOFF_PARAM) {
					float hz = ps::cutoffHz(v);
					std::snprintf(buf, sizeof(buf), hz < 1000.f ? "%.0f Hz" : "%.1f k", hz < 1000.f ? hz : hz / 1000.f);
				}
				else if (id == ps::MG2_FREQ_PARAM)
					std::snprintf(buf, sizeof(buf), "%.2f Hz", ps::mg2Hz(v));
				else if (id == ps::ATTACK_PARAM || id == ps::DECAY_PARAM) {
					float s = id == ps::ATTACK_PARAM ? ps::attackSeconds(v) : ps::decaySeconds(v);
					std::snprintf(buf, sizeof(buf), s < 0.01f ? "%.1f ms" : s < 1.f ? "%.0f ms" : "%.1f s", s < 1.f ? s * 1000.f : s);
				}
				else
					std::snprintf(buf, sizeof(buf), "%.1f", v * 10.f);
			}
			cv.setColumn(2, i, buf);
		}
		// The panel is why nothing is heard, or why HOLD does nothing: say so.
		const char* why = vca1Silent ? kVca1Silent : vca2Silent ? kVca2Silent
		                : isOn(knob, ps::HOLD_PARAM) && !holdArmed() ? kHoldWaits
		                : !isOn(knob, ps::HOLD_PARAM) && heldByHold() > 0 ? kHoldKeeps : nullptr;
		if (why)
			push::writeField(cv.lines[0] + 2 * push::kDisplayBlockWidth, why, 2 * push::kDisplayBlockWidth);
		guide.apply(cv, c.shift, [&](core::Legend& l, bool shiftLayer) { legend(l, shiftLayer, c); });
	}

	/// The names of the buttons (Select held, Shift held: core/Guide.hpp).
	void legend(core::Legend& l, bool shiftLayer, const Context& c) const {
		auto onOff = [&](int id) { return isOn(knob, id) ? "on" : "off"; };
		if (shiftLayer) {
			l.setLower(S_PHASE_RESET, kShiftNames[S_PHASE_RESET], onOff(ps::PHASE_RESET_PARAM));
			l.setLower(S_FM, kShiftNames[S_FM], onOff(ps::FM_ON_PARAM));
			l.setLower(S_FCM, kShiftNames[S_FCM], onOff(ps::FCM_ON_PARAM));
			l.setLower(S_AM, kShiftNames[S_AM], onOff(ps::AM_ON_PARAM));
			l.setLower(S_MG1_WAVE, kShiftNames[S_MG1_WAVE], kMg1WaveNames[position(knob, ps::MG1_WAVE_PARAM) % 6]);
			l.setLower(S_MOD_SOURCE, kShiftNames[S_MOD_SOURCE], isOn(knob, ps::MVCA_SELECT_PARAM) ? "S/H" : "MG1");
			l.setLower(S_OUTPUT, kShiftNames[S_OUTPUT], coreDirect ? "DIRECT" : "FINAL");
			l.setLower(S_MOMENTARY, kShiftNames[S_MOMENTARY], momentary ? "held" : "");
		}
		else {
			l.setLower(L_LATCH, kLowerNames[L_LATCH], latch ? "on" : "off");
			l.setLower(L_HOLD, kLowerNames[L_HOLD], !isOn(knob, ps::HOLD_PARAM) ? "off" : holdArmed() ? "on" : "waits");
			l.setLower(L_WAVE, kLowerNames[L_WAVE], kWaveNames[position(knob, ps::WAVE_PARAM) % 6]);
			l.setLower(L_SCALE, kLowerNames[L_SCALE], kScaleNames[position(knob, ps::SCALE_PARAM) & 3]);
			l.setLower(L_RELEASE, kLowerNames[L_RELEASE], kReleaseNames[position(knob, ps::RELEASE_PARAM) % 3]);
			l.setLower(L_ENSEMBLE, kLowerNames[L_ENSEMBLE], onOff(ps::ENSEMBLE_PARAM));
			l.setLower(L_SWEEP, kLowerNames[L_SWEEP], onOff(ps::RESO_MG2_PARAM));
			l.setLower(L_TEMPER, kLowerNames[L_TEMPER], kTemperViewNames[temper % TEMPER_VIEWS]);
		}
		for (int i = 0; i < push::kSceneButtons; i++) {
			int preset = shiftLayer ? push::kSceneButtons + i : i;
			if (repeatHeld)
				l.setScene(i, "ROLL", core::kRepeatRateNames[i]);
			else if (preset < kPresetCount)
				l.setScene(i, kPresets[preset].name, preset == factory ? "on" : "");
			else if (i == kSceneBlank)
				l.setScene(i, "BLANK");
			else if (i >= kSceneTemperament)
				l.setScene(i, kTemperamentKeys[i - kSceneTemperament], temperamentIs(i - kSceneTemperament, c.root) ? "on" : "");
		}
	}

	void status(char* buf, size_t size) const {
		char name[16];
		soundName(name, sizeof(name));
		int held = heldByHold();
		char hold[16] = "";
		if (held > 0)
			std::snprintf(hold, sizeof(hold), " +%d held", held);
		std::snprintf(buf, size, "%s  %d keys%s%s%s%s", name, keysDown(), hold, latch ? "  latch" : "", roll ? "  roll" : "",
		              coreDirect ? "  D OUT" : "");
	}
};


// --- the Device button: the pages of controls after the first one ---------------
// Plain data (core/Device.hpp): for each encoder of a page, the Rack param of
// the module it turns, a name of eight characters at most and how the value
// reads. The first page is the one above. The others are the replica's own
// pages of eight (the order of its params, ps3100::ParamId): filters and
// envelope; resonators and amplitude modulator; signal generators; the two
// modulations and MG1; MG1, sample and hold and the general envelope
// generator; its switches, the VCAs and the voltage processors; balance,
// volumes and the manual controller; then the twelve TEMPERAMENT ADJUST knobs
// and DRIFT.
namespace device {

using namespace core;
constexpr int kRackParams = P_COUNT;  // the module's params are this list (PS3100.cpp)
constexpr const char* kOnOff = "OFF|ON";

// A knob reads 0.0 to 10.0 over its travel, as its dial does; a knob with a
// centre -5.0 to +5.0, as printed around it (a TEMPERAMENT ADJUST knob too: a
// division is 20 cents; TEMPER on the lower row shows them in cents); a switch
// names its positions. Every param of the module is on a page.
constexpr DevicePage kPages[] = {
	{"FILTER+ENV", {
		{ps::CUTOFF_PARAM, "Cutoff", DEV_DIAL, nullptr}, {ps::PEAK_PARAM, "Peak", DEV_DIAL, nullptr},
		{ps::EXPAND_PARAM, "Expand", DEV_DIAL, nullptr}, {ps::KBD_F_BAL_PARAM, "KbdFBal", DEV_BIPOLAR, nullptr},
		{ps::ATTACK_PARAM, "Attack", DEV_DIAL, nullptr}, {ps::DECAY_PARAM, "Decay", DEV_DIAL, nullptr},
		{ps::SUSTAIN_PARAM, "Sustain", DEV_DIAL, nullptr}, {ps::RELEASE_PARAM, "Release", DEV_SWITCH, "RELEASE|HALF|DAMPED"}}},
	{"RESO+AM", {
		{ps::RESO_INT_PARAM, "ResoInt", DEV_DIAL, nullptr}, {ps::RESO_1_PARAM, "Reso 1", DEV_DIAL, nullptr},
		{ps::RESO_2_PARAM, "Reso 2", DEV_DIAL, nullptr}, {ps::RESO_3_PARAM, "Reso 3", DEV_DIAL, nullptr},
		{ps::RESO_MG2_PARAM, "Reso MG2", DEV_SWITCH, kOnOff}, {ps::RESO_EXT_PARAM, "Ext Mod", DEV_DIAL, nullptr},
		{ps::AM_PARAM, "AM Int", DEV_DIAL, nullptr}, {ps::AM_ON_PARAM, "AM On", DEV_SWITCH, kOnOff}}},
	{"SIGNAL GEN", {
		{ps::WAVE_PARAM, "Wave", DEV_SWITCH, "TRI|SAW|REC 1:1|REC 1:2|PULSE|PWM"}, {ps::PWM_INT_PARAM, "PWM Int", DEV_DIAL, nullptr},
		{ps::SCALE_PARAM, "Scale", DEV_SWITCH, "16'|8'|4'|2'"}, {ps::COARSE_PARAM, "Coarse", DEV_BIPOLAR, nullptr},
		{ps::FINE_PARAM, "Fine", DEV_BIPOLAR, nullptr}, {ps::MG2_FREQ_PARAM, "MG2Freq", DEV_DIAL, nullptr},
		{ps::ENSEMBLE_PARAM, "Ensemble", DEV_SWITCH, kOnOff}, {ps::HOLD_PARAM, "Hold", DEV_SWITCH, kOnOff}}},
	{"MODULATION", {
		{ps::FM_ON_PARAM, "FM On", DEV_SWITCH, kOnOff}, {ps::FM_POLARITY_PARAM, "FM Pol", DEV_SWITCH, "REVERSE|NORMAL"},
		{ps::FM_MG1_PARAM, "FM MG1", DEV_DIAL, nullptr}, {ps::FM_EXT_PARAM, "FM GEG", DEV_DIAL, nullptr},
		{ps::FCM_ON_PARAM, "FcM On", DEV_SWITCH, kOnOff}, {ps::FCM_MG1_PARAM, "FcM MG1", DEV_DIAL, nullptr},
		{ps::FCM_EXT_PARAM, "FcM GEG", DEV_DIAL, nullptr}, {ps::MG1_FREQ_PARAM, "MG1 Freq", DEV_DIAL, nullptr}}},
	{"MG1+SH+GEG", {
		{ps::MG1_WAVE_PARAM, "MG1 Wave", DEV_SWITCH, "TRI|SAW I|SAW II|REC|PINK|WHITE"}, {ps::MVCA_SELECT_PARAM, "Mod Src", DEV_SWITCH, "MG1|S/H"},
		{ps::SH_CLOCK_PARAM, "S/H Clk", DEV_DIAL, nullptr}, {ps::SH_SYNCHRO_PARAM, "S/HSync", DEV_SWITCH, kOnOff},
		{ps::KBD_TRIG_PARAM, "Kbd Trig", DEV_SWITCH, "OFF|1|2|3|4|5"}, {ps::GEG_DELAY_PARAM, "GEG Dly", DEV_DIAL, nullptr},
		{ps::GEG_ATTACK_PARAM, "GEG Atk", DEV_DIAL, nullptr}, {ps::GEG_RELEASE_PARAM, "GEG Rel", DEV_DIAL, nullptr}}},
	{"GEG+VCA+VP", {
		{ps::GEG_AUTO_PARAM, "GEG Auto", DEV_SWITCH, "OFF|AUTO"}, {ps::GEG_POLARITY_PARAM, "GEG Pol", DEV_SWITCH, "+5>0 V|-5>0 V"},
		{ps::VCA1_ON_PARAM, "VCA1 On", DEV_SWITCH, kOnOff}, {ps::VCA2_ON_PARAM, "VCA2 On", DEV_SWITCH, kOnOff},
		{ps::VP1_A_PARAM, "VP1 A", DEV_BIPOLAR, nullptr}, {ps::VP1_B_PARAM, "VP1 B", DEV_BIPOLAR, nullptr},
		{ps::VP2_A_PARAM, "VP2 A", DEV_BIPOLAR, nullptr}, {ps::VP2_B_PARAM, "VP2 B", DEV_BIPOLAR, nullptr}}},
	{"VOLUME+CTL", {
		{ps::VP2_SELECT_PARAM, "VP2 In", DEV_SWITCH, "VP1 IN|VP2 IN"}, {ps::KBD_BAL_PARAM, "KbdVBal", DEV_BIPOLAR, nullptr},
		{ps::FINAL_VOL_PARAM, "Fin Vol", DEV_DIAL, nullptr}, {ps::PHONE_VOL_PARAM, "PhonVol", DEV_DIAL, nullptr},
		{ps::DIRECT_VOL_PARAM, "Dir Vol", DEV_DIAL, nullptr}, {ps::WHEEL_PARAM, "Wheel", DEV_BIPOLAR, nullptr},
		{ps::MOMENTARY_PARAM, "Momentry", DEV_SWITCH, kOnOff}, {ps::PHASE_RESET_PARAM, "PhaseRst", DEV_SWITCH, kOnOff}}},
	{"TEMPER C-G", {
		{ps::TEMPER_PARAM + 0, "C", DEV_BIPOLAR, nullptr}, {ps::TEMPER_PARAM + 1, "C#", DEV_BIPOLAR, nullptr},
		{ps::TEMPER_PARAM + 2, "D", DEV_BIPOLAR, nullptr}, {ps::TEMPER_PARAM + 3, "D#", DEV_BIPOLAR, nullptr},
		{ps::TEMPER_PARAM + 4, "E", DEV_BIPOLAR, nullptr}, {ps::TEMPER_PARAM + 5, "F", DEV_BIPOLAR, nullptr},
		{ps::TEMPER_PARAM + 6, "F#", DEV_BIPOLAR, nullptr}, {ps::TEMPER_PARAM + 7, "G", DEV_BIPOLAR, nullptr}}},
	{"G#-B+DRIFT", {
		{ps::TEMPER_PARAM + 8, "G#", DEV_BIPOLAR, nullptr}, {ps::TEMPER_PARAM + 9, "A", DEV_BIPOLAR, nullptr},
		{ps::TEMPER_PARAM + 10, "A#", DEV_BIPOLAR, nullptr}, {ps::TEMPER_PARAM + 11, "B", DEV_BIPOLAR, nullptr},
		{ps::DRIFT_PARAM, "Drift", DEV_DIAL, nullptr},
		kDeviceNone, kDeviceNone, kDeviceNone}},
};
constexpr DeviceMap kMap = {kPages, sizeof(kPages) / sizeof(kPages[0])};

}  // namespace device

}  // namespace pushps3100
