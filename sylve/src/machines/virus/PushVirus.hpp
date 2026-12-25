#pragma once
// Push Virus — the Access Virus B played from the Push: a tight mono bass
// line, leads, chords and pads. Pure C++17, no Rack dependency:
// tests/test_virus.cpp drives it with the host compiler.
//
// The sound is the engine of the Virus B replica. Common.hpp, Env.hpp,
// Filter.hpp, Osc.hpp, Voice.hpp, Virus.hpp and Panel.hpp in this folder are
// copies of "Desktop\machines vcv\VIRUS\src\dsp\", unchanged, and must be kept
// in sync with it (see ../README.txt, `make machines-check`). presets.hpp is
// its tools/presets.hpp, the factory presets, unchanged too. virusb::Engine
// runs whole: sixteen voices, the key modes, unison, the two filters with the
// saturation between them, PHASE INIT and PUNCH.
//
// The replica has no keyboard: its notes are the channels of the polyphonic
// cable in its GATE jack, and how many voices a note gets depends on how many
// channels that cable has. Here the surface is that cable (`key`): sixteen
// keys in a mono key mode, and in POLY as many as the sixteen voices can
// render with the unison asked for (16 with UNISON off, 8 with Twin, 4 with
// four voices...), so that a note always gets its whole unison, as on the
// machine. A new note takes the key let go the longest ago, so that releases
// ring on; with none free, the oldest key held. The pads, the cable in the
// module's own GATE jack and a Push Chords next door all press those keys.
//
// The pads follow KEY MODE (row 0 = bottom):
//   a mono mode  the 64 pads are one keyboard in the mood, laid out like Keys
//                (pad = degree col + 3 * row, roots lit), the bottom left pad
//                being the root in octave 1: a bass. The engine's own key
//                priority decides (the last key; letting it go gives the note
//                back to the one still held).
//   POLY         rows 7-4 chords of the mood (column = degree I..VII then I
//                above, row = plain, wide, seventh, ninth from the bottom),
//                voice led from the previous chord (theory::buildChord /
//                voiceLead, as Chords, Juno and Polysix do); rows 3-0 a
//                polyphonic keyboard in the mood, from the root in octave 3.
//   lower row    latch | KEY MODE poly / mono | PHASE INIT | UNISON | SYNC |
//                FILT 1 mode | FILT 2 mode | FILTER ROUTING
//     + Shift    2 = which mono mode (1-4), 7 / 8 = TRANSPOSE down / up
//   scene        factory presets 1-8; + Shift: 9-16 (the replica has eleven)
//     + Repeat   held: the rate of the roll, 1/4 to 1/32t (as on Keys)
//   encoders     Cutoff, Resonance, Env Amount, filter Decay, amp Decay, amp
//                Release, Punch, Osc Volume (its right half drives the
//                saturation)
//   touch strip  pitch bend, two semitones each way (springs back); Shift +
//                strip = the MOD wheel (stays where it is left)
//   pressure     the MOD wheel too, while the pad is pressed
//   velocity     the VELO voltage of the note; Accent = every pad at full
//                velocity (as on the 303 and the TR-1000)
//   Repeat       held: ROLL, the keys held are struck again on every step of
//                Push Core's clock, the gate half a step long. Let go with
//                Shift down, the roll stays on (Repeat again stops it).
//   Octave -/+   the pads by octaves
//
// The roll is the surface's: the replica has no arpeggiator (the machine's is
// not in its scope). It only opens and closes the gates the engine reads, on
// the swung sixteenths of every instrument (machine::stepStarts); a key
// pressed between two steps waits for the next one (up to a tick late it is
// still in time), so the line stays on the grid. In a mono mode only the last
// key is rolled. A cable keeps its own gates.
//
// The latch is the surface's, as in Juno and Polysix: what is kept is
// replaced by the next gesture. The kept keys are let go one sample after the
// new ones went down, so that a mono mode hears a legato (MONO 3 and 4 glide
// and do not start the envelopes again).
//
// `knob` is the whole panel: the replica's Rack params, id for id
// (virusb::kParams); the module binds one Rack param to each entry. A factory
// preset called from a scene button or from Browse moves them all, except
// MASTER VOLUME, which on the machine is no part of a sound.
#include "../Machine.hpp"
#include "../../core/Device.hpp"
#include "../../core/Guide.hpp"
#include "../../core/Analog.hpp"
#include "../../core/NoteLink.hpp"
#include "Panel.hpp"
#include "presets.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace pushvirus {

using machine::Context;

// The module's params are the replica's list, in its order: nothing is added.
constexpr int P_COUNT = virusb::P_COUNT;

inline int position(const float* v, int i) {
	return virusb::whole(v[i]);
}

constexpr int kEncoderParam[push::kEncoders] = {
	virusb::P_CUTOFF, virusb::P_RESONANCE, virusb::P_ENV_AMOUNT, virusb::P_FLT_DECAY,
	virusb::P_AMP_DECAY, virusb::P_AMP_RELEASE, virusb::P_PUNCH, virusb::P_OSC_VOL,
};
constexpr const char* kEncoderLabels[push::kEncoders] = {"Cutoff", "Reso", "Env Amt", "F Decay", "A Decay", "A Rel", "Punch", "Osc Vol"};
enum Lower { L_LATCH, L_MONO, L_PHASE, L_UNISON, L_SYNC, L_FILT1, L_FILT2, L_ROUTING };
// With Shift.
constexpr int kLowerMonoMode = L_MONO, kLowerTransposeDown = L_FILT2, kLowerTransposeUp = L_ROUTING;

constexpr int kKeyRows = 4;         // POLY: rows 0-3 are the keyboard
constexpr int kRowDegrees = 3;      // degrees between two keyboard rows, as in Keys
constexpr int kChordNotes = theory::kMaxChordSize;
constexpr int kMaxOctave = 2;
// The octave of the bottom left pad, from C4: a bass in a mono mode (the root
// in octave 1), the middle of the keyboard in POLY (octave 3, as on the Juno
// and the Polysix).
constexpr int kMonoOctave = -3, kPolyOctave = -1;
constexpr float kBendSemitones = 2.f;
constexpr int kDefaultRate = 4;     // of the roll: a sixteenth (core::kRepeatRateTicks)
constexpr int kPresetRoom = 2 * push::kSceneButtons;  // what the scene buttons reach
constexpr push::PushColor kHue = push::PushColor::Red;
// Chord rows, from row 4 up.
constexpr theory::ChordFlavor kFlavors[4] = {
	theory::ChordFlavor::Basic, theory::ChordFlavor::Wide, theory::ChordFlavor::Seventh, theory::ChordFlavor::Ninth,
};
constexpr const char* kModeNames[virusb::KEY_MODES] = {"poly", "mono 1", "mono 2", "mono 3", "mono 4"};
constexpr const char* kFilterNames[4] = {"LP", "HP", "BP", "BS"};
constexpr const char* kRoutingNames[4] = {"SER 4", "SER 6", "PAR 4", "SPLIT"};

/// True on the tick where a step of the roll starts; `rate` is its length in
/// ticks (core::kRepeatRateTicks). The sixteenths are those of every
/// instrument (machine::stepStarts: the off-beat ones delayed by the global
/// swing, up to half a step); a thirty-second is each sixteenth and the middle
/// of the way to the next one, as the arpeggiator of the Polysix has it. The
/// other values (quarters, eighths, the triplets) are counted from the bar and
/// never move.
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

/// A preset name in the eight characters of a display column: as it is when
/// it fits, then without its spaces, then cut ("Rolling Bass 1" = RollBas1:
/// four letters of the first word, a last word of one or two characters whole,
/// the second word in what is left).
inline void shortName(const char* name, char* out) {
	constexpr int kRoom = push::kDisplayColumnWidth;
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
		int last = words - 1;
		put(0, 4);
		if (words == 2)
			put(1, kRoom - n);
		else {
			int tail = size[last] <= 2 ? size[last] : 1;
			put(1, kRoom - n - tail);
			put(last, tail);
		}
	}
	out[n] = 0;
}

struct In {
	// The jacks of the replica (VirusB.cpp), read as its module reads them.
	int channels = 0;                      // of the cable in GATE, 0 = no cable
	float pitch[virusb::kVoices] = {};     // V/OCT, 1 V/oct, 0 V = C4
	float gate[virusb::kVoices] = {};      // a key is down above 1 V
	float velocity[virusb::kVoices] = {};  // VELO, 0..10 V
	bool velocityOn = false;               // a cable is in VELO
	float modWheel = 0.f;                  // MOD WH, 0..10 V: added to the wheel of the strip
	// A Push Chords next door (core/NoteLink.hpp), while it plays this synth.
	bool linked = false;
	core::NoteFrame link;
};

struct Out {
	float left = 0.f, right = 0.f;  // volts
	float lfo[2] = {};              // LFO 1 and 2 of the last voice played, -1..1
	int voices = 0;                 // sounding
};

struct Surface {
	virusb::Engine engine;
	virusb::Patch patch;   // what the params make, read every kControl samples as the replica's module does
	int patchWait = 0;
	float knob[P_COUNT];

	// The cable the engine reads: who holds each of its sixteen channels.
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
	Key key[virusb::kVoices];
	uint32_t stamp = 0;
	bool cableDown[virusb::kVoices] = {};
	bool linkDown[core::kLinkVoices] = {};

	// What each pad plays while it is down (MIDI notes, -1 = nothing).
	int8_t padNotes[push::kPadCount][kChordNotes];
	bool padDown[push::kPadCount] = {};
	uint8_t refs[128] = {};       // pads (or the latch) holding each note
	bool latchedNote[128] = {};   // kept by the latch
	bool leaving[128] = {};       // kept until now: let go after the next sample
	bool anyLeaving = false;
	bool latch = false;
	bool accent = false;          // the Accent button: every pad at full velocity
	theory::Chord lastChord;      // for the voice leading
	int litRow = -1, litCol = -1; // the chord pad played last
	int octave = 0;
	float bend = 0.f;             // the strip, -1..1
	float wheel = 0.f;            // Shift + strip: the MOD wheel, 0..1, where it was left
	float pressure = 0.f;         // of the pad held, 0..1
	bool stripTouched = false, stripWheel = false;
	float stripRest;

	// The roll, on Core's clock.
	bool roll = false, repeatHeld = false;
	int rollRate = kDefaultRate;  // index in core::kRepeatRateTicks
	bool rollGate = false;        // the open half of a step
	int rollSince = 0;            // ticks since the step started

	// What the buttons of the lower row go back to.
	int lastMono = virusb::KEY_MONO1, lastPhase = 1, lastUnison = 1;

	// The factory presets (presets.hpp), and their names in eight characters.
	int preset = -1;              // the one called last, -1 = none: the blank panel
	int presets = 0;
	char presetShort[kPresetRoom][push::kDisplayColumnWidth + 1] = {};

	// What Select and Shift show, and the two-second messages (core/Guide.hpp).
	core::Guide guide;

	// One level of undo: the panel as it was before a preset was called over
	// it (the retouches a recall discards). A second Undo puts the preset back.
	struct Undo {
		uint32_t serial = 0;  // one more each time something is kept (Instrument::undoStamp)
		bool armed = false, undone = false;
		float knob[P_COUNT] = {};
		int preset = -1;
		char what[40] = {};
	} undo;
	void keepPanel() {
		for (int i = 0; i < P_COUNT; i++)
			undo.knob[i] = knob[i];
		undo.preset = preset;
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
		int now = preset;
		preset = undo.preset;
		undo.preset = now;
		undo.undone = !undo.undone;
		guide.say("%s: %s", undo.undone ? "UNDO" : "REDO", undo.what);
	}

	Surface() {
		// The module opens blank, as the replica does. The list of the presets is
		// built here, once: nothing is allocated afterwards.
		virusb::defaultParams(knob);
		virusb::patchFromParams(knob, patch);
		const std::vector<virusb::PresetDef>& list = virusb::factoryPresets();
		presets = static_cast<int>(list.size());
		for (int i = 0; i < presets && i < kPresetRoom; i++)
			shortName(list[static_cast<size_t>(i)].name, presetShort[i]);
		for (auto& pad : padNotes)
			for (int8_t& n : pad)
				n = -1;
		stripRest = push::stripValue(8192);
	}

	void setSampleRate(float sr) {
		if (sr != engine.sampleRate)
			engine.setSampleRate(sr);
	}

	// --- the panel -----------------------------------------------------------------
	int keyMode() const {
		int m = position(knob, virusb::P_KEY_MODE);
		return m < virusb::KEY_POLY ? virusb::KEY_POLY : (m > virusb::KEY_MONO4 ? virusb::KEY_MONO4 : m);
	}
	bool mono() const { return keyMode() != virusb::KEY_POLY; }
	int phaseInit() const { return position(knob, virusb::P_PHASE_INIT); }
	int unisonMode() const { return position(knob, virusb::P_UNISON_MODE); }
	int transpose() const { return position(knob, virusb::P_TRANSPOSE); }

	// --- the factory presets --------------------------------------------------------
	const char* presetName(int n) const {
		return n >= 0 && n < presets ? virusb::factoryPresets()[static_cast<size_t>(n)].name : "blank panel";
	}
	const char* presetShortName(int n) const { return n >= 0 && n < presets && n < kPresetRoom ? presetShort[n] : ""; }
	/// A factory preset onto the panel (a scene button, the Browse list, the
	/// module's menu): every param goes where the preset says, MASTER VOLUME
	/// excepted, and Undo brings back the panel it replaced.
	void callPreset(int n) {
		if (n < 0 || n >= presets)
			return;
		const virusb::PresetDef& p = virusb::factoryPresets()[static_cast<size_t>(n)];
		keepPanel();
		std::snprintf(undo.what, sizeof(undo.what), "%s called", p.name);
		float master = knob[virusb::P_MASTER_VOL];
		virusb::presetParams(p, knob);
		knob[virusb::P_MASTER_VOL] = master;
		preset = n;
		guide.say("PRESET %d: %s", n + 1, p.name);
	}

	// --- the keys of the cable -------------------------------------------------------
	/// How many keys the sixteen voices are shared among (see the top of the file).
	int keys() const {
		if (patch.keyMode != virusb::KEY_POLY)
			return virusb::kVoices;
		int unison = patch.unison < 1 ? 1 : (patch.unison > virusb::kVoices ? virusb::kVoices : patch.unison);
		return virusb::kVoices / unison;
	}
	int find(uint8_t source, int id) const {
		for (int k = 0; k < virusb::kVoices; k++)
			if (key[k].down && key[k].source == source && key[k].id == id)
				return k;
		return -1;
	}
	/// The key at `k` loses its channel (it was taken, or the cable got shorter).
	void drop(int k) {
		Key& x = key[k];
		if (x.source == K_PAD) {
			refs[x.id] = 0;
			latchedNote[x.id] = leaving[x.id] = false;
		}
		x.down = false;
		x.source = K_FREE;
		x.stamp = ++stamp;
	}
	void strike(uint8_t source, int id, float volts, float velocity) {
		int n = keys();
		int k = find(source, id);
		if (k >= n) {  // on a channel the cable has no more: it takes another
			key[k].down = false;
			key[k].source = K_FREE;
			key[k].stamp = ++stamp;
			k = -1;
		}
		if (k < 0) {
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
		x.retrig = engine.down[k];
		// Rolling: a key that comes within the first tick of a step is in time
		// for it (a hand a hair late, a chord of the module next door that
		// changes on the beat); later, it waits for the next step.
		x.joined = roll && rollGate && rollSince == 0 && source != K_CABLE;
		if (x.joined && patch.keyMode != virusb::KEY_POLY)
			for (int i = 0; i < virusb::kVoices; i++)
				if (i != k && key[i].source != K_CABLE)
					key[i].joined = false;  // a mono mode rolls the last key alone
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
		if (latchedNote[note] || leaving[note]) {  // struck again under the latch: it is the pad's now
			latchedNote[note] = leaving[note] = false;
			refs[note]--;
		}
		if (refs[note]++ == 0)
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
			if (latchedNote[n] || leaving[n]) {
				latchedNote[n] = leaving[n] = false;
				noteOff(n);
			}
		anyLeaving = false;
	}
	/// A new gesture under the latch: what was kept goes, but only once the
	/// engine has seen the new keys beside it (process() lets it go).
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

	void padPress(int row, int col, int velocity, const Context& c) {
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
			case T::PadDown: padPress(e.row, e.col, e.value, c); break;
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
					bend = 0.f;  // the bend springs back, the MOD wheel stays
				break;
			case T::Strip:
				if (stripWheel)  // Shift + strip: the MOD wheel, from the bottom up
					wheel = e.strip < 0.f ? 0.f : (e.strip > 1.f ? 1.f : e.strip);
				else  // the bend, around the rest position of the strip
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
					const virusb::ParamInfo& info = virusb::kParams[kEncoderParam[i]];
					machine::KnobDef k{"", info.min, info.max, info.def, false};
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
				else if (e.button == push::Button::Accent)
					accent = !accent;
				break;
			default:
				break;
		}
	}

	void lowerDown(int index, bool shift) {
		using namespace virusb;
		auto cycle = [&](int id, int count) { knob[id] = static_cast<float>((position(knob, id) + 1) % count); };
		if (shift) {
			if (index == kLowerMonoMode) {
				// The mono mode: the next one, or from POLY the one kept.
				int m = keyMode();
				lastMono = m == KEY_POLY ? lastMono : m % KEY_MONO4 + 1;
				knob[P_KEY_MODE] = static_cast<float>(lastMono);
			}
			else if (index == kLowerTransposeDown)
				knob[P_TRANSPOSE] = static_cast<float>(transpose() > -2 ? transpose() - 1 : -2);
			else if (index == kLowerTransposeUp)
				knob[P_TRANSPOSE] = static_cast<float>(transpose() < 2 ? transpose() + 1 : 2);
			return;
		}
		switch (index) {
			case L_LATCH:
				latch = !latch;
				if (!latch)
					releaseLatched();
				break;
			case L_MONO:
				if (mono())
					lastMono = keyMode();
				knob[P_KEY_MODE] = static_cast<float>(mono() ? static_cast<int>(KEY_POLY) : lastMono);
				break;
			case L_PHASE:
				if (phaseInit() > 0)
					lastPhase = phaseInit();
				knob[P_PHASE_INIT] = static_cast<float>(phaseInit() > 0 ? 0 : lastPhase);
				break;
			case L_UNISON:
				if (unisonMode() > 0)
					lastUnison = unisonMode();
				knob[P_UNISON_MODE] = static_cast<float>(unisonMode() > 0 ? 0 : lastUnison);
				break;
			case L_SYNC: knob[P_SYNC] = knob[P_SYNC] > 0.5f ? 0.f : 1.f; break;
			case L_FILT1: cycle(P_FILT1_MODE, 4); break;
			case L_FILT2: cycle(P_FILT2_MODE, 4); break;
			default: cycle(P_ROUTING, 4); break;
		}
	}

	void sceneDown(int index, bool shift) {
		if (repeatHeld) {  // the rate of the roll, as on Keys
			rollRate = index;
			return;
		}
		callPreset(index + (shift ? push::kSceneButtons : 0));
	}

	// --- clock --------------------------------------------------------------------
	int rollTicks() const { return core::kRepeatRateTicks[rollRate < 0 ? 0 : (rollRate >= push::kSceneButtons ? push::kSceneButtons - 1 : rollRate)]; }
	void clearRoll() {
		rollGate = false;
		rollSince = 0;
		for (Key& x : key)
			x.joined = false;
	}
	/// A step starts: the keys held are struck. In a mono mode the last one alone.
	void joinStep() {
		bool one = patch.keyMode != virusb::KEY_POLY;
		int newest = -1;
		for (int k = 0; k < virusb::kVoices; k++) {
			Key& x = key[k];
			x.joined = x.down && x.source != K_CABLE && !one;
			if (x.down && x.source != K_CABLE && one && (newest < 0 || x.stamp > key[newest].stamp))
				newest = k;
		}
		if (newest >= 0)
			key[newest].joined = true;
		for (int k = 0; k < virusb::kVoices; k++)
			if (key[k].joined && engine.down[k])
				key[k].retrig = true;  // still up from the step before: struck again all the same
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

	/// The module was reset: silence, nothing held. The params go back to their
	/// defaults (the blank panel) by themselves.
	void reset() {
		engine.reset();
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
		latch = accent = false;
		lastChord = theory::Chord();
		litRow = litCol = -1;
		bend = wheel = pressure = 0.f;
		roll = repeatHeld = false;
		clearRoll();
		preset = -1;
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
	/// The cable in GATE and the Chords next door: their notes are keys beside
	/// the pads'. A key goes down at 1 V and comes up under 0.5 V, as the engine
	/// reads its cable; while it is held its pitch follows.
	void outside(const In& in) {
		for (int ch = 0; ch < virusb::kVoices; ch++) {
			float g = ch < in.channels ? virusb::sane(in.gate[ch]) : 0.f;
			bool now = cableDown[ch] ? g >= 0.5f : g >= 1.f;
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
		// The chord, a key per voice; a mono mode has one voice and takes the
		// bass: the lowest note of the chord an octave down, as the BASS jack of
		// Chords and the mono synths have it, followed under a held gate.
		bool one = patch.keyMode != virusb::KEY_POLY;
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
				strike(K_LINK, ch, volts, 10.f * in.link.vel[from]);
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
		guide.advance(1.f / engine.sampleRate);
		if (--patchWait <= 0) {
			patchWait = virusb::kControl;
			virusb::patchFromParams(knob, patch);
			// What the buttons of the lower row go back to, whoever moved the params.
			if (patch.keyMode > virusb::KEY_POLY && patch.keyMode <= virusb::KEY_MONO4)
				lastMono = patch.keyMode;
			if (patch.phaseInit >= 0.5f)
				lastPhase = static_cast<int>(patch.phaseInit);
			if (patch.unison > 1)
				lastUnison = patch.unison - 1;
		}
		if (!voiceOn) {
			letGo();
			return out;
		}
		// Fewer keys than before (more unison): those beyond are let go.
		int n = keys();
		for (int k = n; k < virusb::kVoices; k++)
			if (key[k].down)
				drop(k);
		outside(in);

		virusb::Inputs ei;
		ei.channels = n;
		ei.velocityOn = true;
		bool rolling = roll && c.running;
		float bendVolts = bend * kBendSemitones / 12.f;
		for (int k = 0; k < n; k++) {
			Key& x = key[k];
			bool up = x.down && !x.retrig;
			// Rolling: up from the start of a step to its middle, for the keys
			// that were down when it started. A cable keeps its own gates.
			if (up && rolling && x.source != K_CABLE)
				up = x.joined && rollGate;
			x.retrig = false;
			ei.gate[k] = up ? 10.f : 0.f;
			ei.pitch[k] = x.volts + bendVolts;
			ei.velocity[k] = x.velocity;
		}
		// The strip left where it is, or the pad pressed harder; the jack adds.
		ei.modWheel = 10.f * (pressure > wheel ? pressure : wheel) + in.modWheel;
		virusb::Outputs eo;
		// (2026-11-05, son) Core's "Analog character": the SOFT saturation at
		// twice the rate, with a hint of asymmetry (off: as before).
		bool analog = core::analogOn();
		for (virusb::Voice& v : engine.voices)
			v.sat.setAnalog(analog, analog ? core::kAsym : 0.f);
		engine.process(patch, ei, eo);
		letGo();
		out.left = eo.left;
		out.right = eo.right;
		out.lfo[0] = eo.lfo[0];
		out.lfo[1] = eo.lfo[1];
		out.voices = eo.voices;
		return out;
	}

	/// The note a mono mode plays, when a pad holds it: -1 = none.
	int soundingNote() const {
		int k = engine.monoKey;
		return k >= 0 && k < virusb::kVoices && key[k].down && key[k].source == K_PAD ? key[k].id : -1;
	}
	int soundingVoices() const {
		int n = 0;
		for (const virusb::Voice& v : engine.voices)
			n += v.active();
		return n;
	}

	// --- Push view ----------------------------------------------------------------
	void render(core::Canvas& cv, const Context& c) const {
		using push::PushColor;
		using push::Led;
		using push::ButtonColor;
		using namespace virusb;
		bool one = mono();
		bool held[128] = {};
		for (const Key& x : key)
			if (x.down && x.source == K_PAD)
				held[x.id] = true;
		int sounding = one ? soundingNote() : -1;
		int rows = one ? push::kPadRows : kKeyRows;
		for (int row = 0; row < rows; row++)
			for (int col = 0; col < push::kPadCols; col++) {
				int degree = theory::floorMod(col + kRowDegrees * row, c.scale->size);
				int note = keyNote(row, col, c);
				PushColor pc = note < 0 ? PushColor::Off
				             : note == sounding || (!one && held[note]) ? PushColor::White  // the note that sounds
				             : held[note] ? PushColor::Grey                                 // held under it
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

		// One position per press: green, yellow, red, amber.
		static const ButtonColor kFour[4] = {ButtonColor::Green, ButtonColor::Yellow, ButtonColor::Red, ButtonColor::Amber};
		auto sw = [&](int i, bool on, ButtonColor color) { cv.setLower(i, on ? color : ButtonColor::Amber, on ? Led::Full : Led::Dim); };
		int mode = keyMode();
		if (c.shift) {
			for (int i = 0; i < push::kRowButtons; i++)
				cv.setLower(i, ButtonColor::Off, Led::Dim);
			cv.setLower(kLowerMonoMode, kFour[(lastMono - 1) & 3], one ? Led::Full : Led::Dim);
			sw(kLowerTransposeDown, transpose() < 0, ButtonColor::Green);
			sw(kLowerTransposeUp, transpose() > 0, ButtonColor::Green);
		}
		else {
			sw(L_LATCH, latch, ButtonColor::Green);
			sw(L_MONO, one, kFour[(mode - 1) & 3]);
			sw(L_PHASE, phaseInit() > 0, ButtonColor::Green);
			sw(L_UNISON, unisonMode() > 0, ButtonColor::Green);
			sw(L_SYNC, knob[P_SYNC] > 0.5f, ButtonColor::Green);
			cv.setLower(L_FILT1, kFour[position(knob, P_FILT1_MODE) & 3], Led::Full);
			cv.setLower(L_FILT2, kFour[position(knob, P_FILT2_MODE) & 3], Led::Full);
			cv.setLower(L_ROUTING, kFour[position(knob, P_ROUTING) & 3], Led::Full);
		}
		for (int i = 0; i < push::kSceneButtons; i++) {
			if (repeatHeld) {  // the eight rates of the roll
				cv.setScene(i, i == rollRate ? ButtonColor::Green : ButtonColor::Amber, i == rollRate ? Led::Full : Led::Dim);
				continue;
			}
			int n = i + (c.shift ? push::kSceneButtons : 0);
			if (n >= presets)
				cv.setScene(i, ButtonColor::Off, Led::Dim);
			else
				cv.setScene(i, n == preset ? ButtonColor::Green : ButtonColor::Amber, n == preset ? Led::Full : Led::Dim);
		}
		machine::drawHeld(cv, push::Button::Shift, c.shift);
		machine::drawHeld(cv, push::Button::OctaveDown, octave < 0);
		machine::drawHeld(cv, push::Button::OctaveUp, octave > 0);
		machine::drawHeld(cv, push::Button::Repeat, roll);
		machine::drawHeld(cv, push::Button::Accent, accent);
		cv.setButton(push::Button::Undo, undo.armed ? Led::Dim : Led::Off);

		char buf[40];
		cv.setBlock(0, 0, "Virus B");
		cv.setBlock(0, 1, presetName(preset));
		if (sounding >= 0)
			std::snprintf(buf, sizeof(buf), "%s %s%d%s", kModeNames[mode], theory::noteName(sounding), sounding / 12 - 1, latch ? " latch" : "");
		else
			std::snprintf(buf, sizeof(buf), "%s%s", kModeNames[mode], latch ? " latch" : "");
		cv.setBlock(0, 2, buf);
		if (roll)
			std::snprintf(buf, sizeof(buf), "oct %+d roll %s", octave, core::kRepeatRateNames[rollRate & 7]);
		else
			std::snprintf(buf, sizeof(buf), "oct %+d", octave);
		cv.setBlock(0, 3, buf);
		// The values are those the machine shows: 0 to 127, or -64 to +63.
		for (int i = 0; i < push::kEncoders; i++) {
			int id = kEncoderParam[i];
			cv.setColumn(1, i, kEncoderLabels[i]);
			std::snprintf(buf, sizeof(buf), kParams[id].min < 0.f ? "%+d" : "%d", position(knob, id));
			cv.setColumn(2, i, buf);
		}
		guide.apply(cv, c.shift, [&](core::Legend& l, bool shiftLayer) { legend(l, shiftLayer, c); });
	}

	/// The names of the buttons (Select held, Shift held: core/Guide.hpp).
	void legend(core::Legend& l, bool shiftLayer, const Context&) const {
		using namespace virusb;
		auto scenes = [&](int first) {
			for (int i = 0; i < push::kSceneButtons; i++) {
				if (repeatHeld)
					l.setScene(i, "ROLL", core::kRepeatRateNames[i]);
				else if (first + i < presets)
					l.setScene(i, presetShortName(first + i), first + i == preset ? "on" : "");
			}
		};
		if (shiftLayer) {
			l.setLower(kLowerMonoMode, "MONO 1-4", kModeNames[lastMono < KEY_MONO1 || lastMono > KEY_MONO4 ? KEY_MONO1 : lastMono]);
			l.setLowerF(kLowerTransposeDown, "TRANSP -", "%+d", transpose());
			l.setLowerF(kLowerTransposeUp, "TRANSP +", "%+d", transpose());
			scenes(push::kSceneButtons);
			return;
		}
		l.setLower(L_LATCH, "LATCH", latch ? "on" : "off");
		l.setLower(L_MONO, "KEY MODE", kModeNames[keyMode()]);
		if (phaseInit() > 0)
			l.setLowerF(L_PHASE, "PH INIT", "%d", phaseInit());
		else
			l.setLower(L_PHASE, "PH INIT", "off");
		int unison = unisonMode();
		if (unison > 1)
			l.setLowerF(L_UNISON, "UNISON", "%d", unison + 1);
		else
			l.setLower(L_UNISON, "UNISON", unison == 1 ? "twin" : "off");
		l.setLower(L_SYNC, "SYNC", knob[P_SYNC] > 0.5f ? "on" : "off");
		l.setLower(L_FILT1, "FILT 1", kFilterNames[position(knob, P_FILT1_MODE) & 3]);
		l.setLower(L_FILT2, "FILT 2", kFilterNames[position(knob, P_FILT2_MODE) & 3]);
		l.setLower(L_ROUTING, "ROUTING", kRoutingNames[position(knob, P_ROUTING) & 3]);
		scenes(0);
	}

	void status(char* buf, size_t size) const {
		std::snprintf(buf, size, "%s  %s  %d voices%s%s", presetName(preset), kModeNames[keyMode()], soundingVoices(),
		              latch ? "  latch" : "", roll ? "  roll" : "");
	}
};


// --- the Device button: the pages of controls after the first one ---------------
// Plain data (core/Device.hpp): for each encoder of a page, the Rack param of
// the module it turns, a name of eight characters at most and how the value
// reads. The first page is the one above. The others are the replica's own
// pages of eight (the order of its params, virusb::kParams): every param is on
// one of them, once.
namespace device {

using namespace core;
using namespace virusb;
constexpr int kRackParams = pushvirus::P_COUNT;  // the module's params are this list (Virus.cpp)
constexpr const char* kOnOff = "OFF|ON";
constexpr const char* kWave = "SINE|TRIANGLE|OWN 3|OWN 4|OWN 5|OWN 6|OWN 7|OWN 8";
constexpr const char* kFilter = "LP|HP|BP|BS";
constexpr const char* kPolarity = "NEGATIVE|POSITIVE";
constexpr const char* kLfoShape = "SINE|TRIANGLE|SAW|PULSE|S&H|S&G";

// A knob of the machine reads 0.0 to 10.0 over its travel here, a knob with a
// centre -5.0 to +5.0 (the law of every page); a switch names its positions,
// and a count (semitones, PHASE INIT, a note) is the number the machine shows.
constexpr DevicePage kPages[] = {
	{"OSC", {
		{P_OSC1_SHAPE, "Shape 1", DEV_DIAL, nullptr}, {P_OSC1_PW, "PW 1", DEV_DIAL, nullptr},
		{P_OSC2_SHAPE, "Shape 2", DEV_DIAL, nullptr}, {P_OSC2_PW, "PW 2", DEV_DIAL, nullptr},
		{P_OSC2_SEMI, "Semi 2", DEV_NUMBER, nullptr}, {P_OSC2_DETUNE, "Detune 2", DEV_DIAL, nullptr},
		{P_FM_AMOUNT, "FM Amt", DEV_DIAL, nullptr}, {P_SYNC, "Sync", DEV_SWITCH, kOnOff}}},
	{"MIXER", {
		{P_OSC_BAL, "Osc Bal", DEV_BIPOLAR, nullptr}, {P_SUB_OSC, "Sub Osc", DEV_DIAL, nullptr},
		{P_OSC_VOL, "Osc Vol", DEV_BIPOLAR, nullptr}, {P_NOISE_VOL, "Noise", DEV_DIAL, nullptr},
		{P_RING_MOD, "Ring Mod", DEV_DIAL, nullptr}, {P_NOISE_COLOR, "NoiseCol", DEV_BIPOLAR, nullptr},
		{P_SUB_SHAPE, "SubShape", DEV_SWITCH, "SQUARE|TRIANGLE"}, {P_PHASE_INIT, "Ph Init", DEV_NUMBER, nullptr}}},
	{"FILTER", {
		{P_CUTOFF, "Cutoff", DEV_DIAL, nullptr}, {P_RESONANCE, "Reso", DEV_DIAL, nullptr},
		{P_ENV_AMOUNT, "Env Amt", DEV_DIAL, nullptr}, {P_KEY_FOLLOW, "Key Flw", DEV_BIPOLAR, nullptr},
		{P_FILTER_BAL, "Filt Bal", DEV_BIPOLAR, nullptr}, {P_CUTOFF2, "Cutoff 2", DEV_BIPOLAR, nullptr},
		{P_SAT_CURVE, "Satur", DEV_SWITCH,
			"OFF|LIGHT|SOFT|MIDDLE|HARD|DIGITAL|SHAPER|RECTIFY|BITREDUC|RATEREDU|RATE+FLW|LOWPASS|LOW+FLW|HIGHPASS|HIGH+FLW"},
		{P_PUNCH, "Punch", DEV_DIAL, nullptr}}},
	{"FLT ENV", {
		{P_FLT_ATTACK, "Attack", DEV_DIAL, nullptr}, {P_FLT_DECAY, "Decay", DEV_DIAL, nullptr},
		{P_FLT_SUSTAIN, "Sustain", DEV_DIAL, nullptr}, {P_FLT_TIME, "Time", DEV_BIPOLAR, nullptr},
		{P_FLT_RELEASE, "Release", DEV_DIAL, nullptr}, {P_FILT1_MODE, "Filt 1", DEV_SWITCH, kFilter},
		{P_FILT2_MODE, "Filt 2", DEV_SWITCH, kFilter}, {P_ROUTING, "Routing", DEV_SWITCH, "SER 4|SER 6|PAR 4|SPLIT"}}},
	{"AMP", {
		{P_AMP_ATTACK, "Attack", DEV_DIAL, nullptr}, {P_AMP_DECAY, "Decay", DEV_DIAL, nullptr},
		{P_AMP_SUSTAIN, "Sustain", DEV_DIAL, nullptr}, {P_AMP_TIME, "Time", DEV_BIPOLAR, nullptr},
		{P_AMP_RELEASE, "Release", DEV_DIAL, nullptr}, {P_PATCH_VOL, "PatchVol", DEV_DIAL, nullptr},
		{P_PANORAMA, "Pan", DEV_BIPOLAR, nullptr}, {P_MASTER_VOL, "Master", DEV_DIAL, nullptr}}},
	{"FILTER 2", {
		{P_FILT_SELECT, "Select", DEV_SWITCH, "FILT 1+2|FILT 1"}, {P_RESONANCE2, "Reso 2", DEV_DIAL, nullptr},
		{P_ENV_AMOUNT2, "Env Amt2", DEV_DIAL, nullptr}, {P_KEY_FOLLOW2, "KeyFlw 2", DEV_BIPOLAR, nullptr},
		{P_ENV_POL1, "Env Pol1", DEV_SWITCH, kPolarity}, {P_ENV_POL2, "Env Pol2", DEV_SWITCH, kPolarity},
		{P_CUTOFF_LINK, "Cut Link", DEV_SWITCH, kOnOff}, {P_KEY_BASE, "Key Base", DEV_NUMBER, nullptr}}},
	{"OSC MENU", {
		{P_OSC1_WAVE, "Wave 1", DEV_SWITCH, kWave}, {P_OSC1_SEMI, "Semi 1", DEV_NUMBER, nullptr},
		{P_OSC2_WAVE, "Wave 2", DEV_SWITCH, kWave}, {P_FM_MODE, "FM Mode", DEV_SWITCH, "POSTRI|TRI|WAVE|NOISE"},
		{P_FENV_PITCH, "Env>Ptch", DEV_BIPOLAR, nullptr}, {P_FENV_FM, "Env>FM", DEV_BIPOLAR, nullptr},
		{P_OSC3_MODE, "Osc3Mode", DEV_SWITCH, "OFF|SLAVE|SAW|PULSE|SINE|TRIANGLE|OWN 3|OWN 4|OWN 5|OWN 6|OWN 7|OWN 8"},
		{P_OSC3_VOL, "Osc3 Vol", DEV_DIAL, nullptr}}},
	{"OSC3+KEYS", {
		{P_OSC3_SEMI, "Semi 3", DEV_NUMBER, nullptr}, {P_OSC3_DETUNE, "Detune 3", DEV_DIAL, nullptr},
		{P_KEY_MODE, "Key Mode", DEV_SWITCH, "POLY|MONO 1|MONO 2|MONO 3|MONO 4"}, {P_PORTAMENTO, "Porta", DEV_DIAL, nullptr},
		{P_UNISON_MODE, "Unison", DEV_SWITCH, "OFF|TWIN|3|4|5|6|7|8|9|10|11|12|13|14|15|16"},
		{P_UNISON_DETUNE, "Uni Det", DEV_DIAL, nullptr}, {P_UNISON_SPREAD, "Uni Sprd", DEV_DIAL, nullptr},
		{P_TRANSPOSE, "Transpos", DEV_SWITCH, "-2|-1|0|+1|+2"}}},
	{"LFO 1", {
		{P_LFO1_RATE, "Rate", DEV_DIAL, nullptr}, {P_LFO1_SHAPE, "Shape", DEV_SWITCH, kLfoShape},
		{P_LFO1_ENV_MODE, "Env Mode", DEV_SWITCH, kOnOff}, {P_LFO1_TRIG, "Trig Ph", DEV_NUMBER, nullptr},
		{P_LFO1_OSC1, ">Osc 1", DEV_BIPOLAR, nullptr}, {P_LFO1_OSC2, ">Osc 2", DEV_BIPOLAR, nullptr},
		{P_LFO1_PW, ">PW", DEV_BIPOLAR, nullptr}, {P_LFO1_RESO, ">Reso", DEV_BIPOLAR, nullptr}}},
	{"LFO 2", {
		{P_LFO2_RATE, "Rate", DEV_DIAL, nullptr}, {P_LFO2_SHAPE, "Shape", DEV_SWITCH, kLfoShape},
		{P_LFO2_ENV_MODE, "Env Mode", DEV_SWITCH, kOnOff}, {P_LFO2_TRIG, "Trig Ph", DEV_NUMBER, nullptr},
		{P_LFO2_SHAPE12, ">Shape", DEV_BIPOLAR, nullptr}, {P_LFO2_FILT1, ">Filt 1", DEV_BIPOLAR, nullptr},
		{P_LFO2_FILT2, ">Filt 2", DEV_BIPOLAR, nullptr}, {P_LFO2_PAN, ">Pan", DEV_BIPOLAR, nullptr}}},
	{"VEL+WHEEL", {
		{P_VEL_VOL, "Vel>Vol", DEV_BIPOLAR, nullptr}, {P_VEL_FILT, "Vel>FEnv", DEV_BIPOLAR, nullptr},
		{P_MOD_DEST, "Whl Dest", DEV_SWITCH, "OFF|CUTOFF|CUTOFF 2|RESO|ENV AMT|FM AMT|OSC VOL|PW|SHAPE|DETUNE 2|FILT BAL"},
		{P_MOD_AMOUNT, "Whl Amt", DEV_BIPOLAR, nullptr},
		kDeviceNone, kDeviceNone, kDeviceNone, kDeviceNone}},
};
constexpr DeviceMap kMap = {kPages, sizeof(kPages) / sizeof(kPages[0])};

}  // namespace device

}  // namespace pushvirus
