#pragma once
// Push CZ-101 — the Casio CZ-101 played from the Push: chords and notes, or
// one voice for a bass. Pure C++17, no Rack dependency: tests/test_cz101.cpp
// drives it with the host compiler.
//
// The sound is the engine of the CZ 101 replica. Upd933.hpp, Tone.hpp, Cz.hpp,
// Params.hpp and Panel.hpp in this folder are copies of
// "Desktop\machines vcv\CZ101\src\dsp\", unchanged, and must be kept in sync
// with it (see ../README.txt, `make machines-check`). presets.hpp is its
// tools/presets.hpp, unchanged too: the eleven factory tones (dsp/Params.hpp
// only sends that file to the engine one folder up). cz101::Engine runs whole:
// the sound chip at 40 kHz, the envelopes step by step, the output stage, the
// resampler, and the replica's own way of reading a polyphonic cable.
//
// The replica is played by a cable: channel n of GATE is note n, eight notes
// on one line and four on two. Here the surface is that cable (`key`): the
// pads, the keys of the front panel, the cable in the module's own GATE jack
// and a Push Chords next door all press its channels, and the engine reads
// them as it reads its jacks. A new note takes the channel let go the longest
// ago, so that releases ring on; with none free, the oldest one held.
//
// The pads follow SOLO (row 0 = bottom):
//   SOLO off  rows 7-4 chords of the mood (column = degree I..VII then I
//             above, row = plain, wide, seventh, ninth from the bottom), voice
//             led from the previous chord (theory::buildChord / voiceLead);
//             rows 3-0 a polyphonic keyboard in the mood, laid out like Keys
//             (pad = degree col + 3 * row, roots lit), from the root in octave 3
//   SOLO on   the 64 pads are one keyboard in the mood, from the root in
//             octave 1: a bass. The engine's own priority decides (the last
//             key; letting it go gives the note back to the one still held,
//             without a new attack), and PORTAMENTO glides between tied notes
//   velocity     of the pad, as the VELOCITY jack: it acts once VEL>AMP or
//                VEL>WAVE are open (page VELOCITY); the machine has none
//   lower row    1 the line the pages edit (1 / 2) | 2-4 its envelope: DCO,
//                DCW, DCA | 5 VIBRATO on/off | 6 PORTAMENTO on/off | 7 SOLO |
//                8 latch
//     + Shift    1 LINE SELECT (1, 2, 1+2', 1+1') | 2 RING | 3 NOISE |
//                4 COMPARE/RECALL
//   scene        the first eight sounds of the Browse list (Shift: 9-16)
//     + Repeat   held: the rate of the roll, 1/4 to 1/32t (as on Keys)
//   encoders     of the line chosen: wave form, DCW level 1, rate 2, level 2,
//                DCA rate 1, rate 2, level 2, rate 3 (line 1: the knobs of the
//                replica's strip)
//   touch strip  the pitch bend wheel (springs back); Shift + strip = the depth
//                of the tone's vibrato, as the wheel of the larger CZs (stays
//                where it is left; full in a new module, as the replica has it
//                with no cable in VIBRATO)
//   pressure     pushes that depth up from where the strip left it
//   Repeat       held: ROLL, the keys held are struck again on every step of
//                Push Core's clock, the gate half a step long. Let go with
//                Shift down, the roll stays on (Repeat again stops it).
//   Octave -/+   the pads by octaves
//
// The module shows the front panel of the replica (facades/CZ101Facade.hpp). A
// Rack param is a parameter of the tone, whoever turned it: `knob` holds them
// all, in the replica's own numbering (cz101::ParamId, Params.hpp). The keys
// of the panel, its display, its indicators and its memory of 32 tones are the
// replica's own panel logic, cz101::Panel, run by panelPass(); the surface is
// its host (cz101::PanelHost), so a tone recalled with the keys of the panel
// and one called from the Push go the same way, and the envelope the lower row
// chooses is the one the DCO / DCW / DCA ENV keys choose (a button of the row
// presses that key). The keys of the panel's keyboard play like the pads
// (`panelKeys`), and the panel draws every key that is held (`shownKeys`):
// those and the display are atomics, the panel is drawn and clicked from the
// UI thread.
//
// The roll and the latch are the surface's, as on the Virus B: the roll only
// opens and closes the gates the engine reads, on the swung sixteenths of
// every instrument; the keys the latch kept are let go a few samples after the
// new ones went down, so that SOLO hears tied notes.
#include "../Machine.hpp"
#include "../TwinLevel.hpp"
#include "../../core/Device.hpp"
#include "../../core/Guide.hpp"
#include "../../core/NoteLink.hpp"
#include "Panel.hpp"
#include "presets.hpp"
#include "GenCZ.hpp"  // (lot 0812D repliques) GEN / MUTATE of the sound

#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <vector>

namespace pushcz101 {

using machine::Context;

// Every control of the replica is one Rack param of the module, with the
// replica's own id: cz101::ParamId (the 128 of a tone, the EFFECT section, the
// volume, what Rack adds, then the wheel and the keys of the panel).
constexpr int P_COUNT = cz101::PARAMS_TOTAL;
constexpr int kSlots = cz101::kSlots;
// The memory, as the replica's module has it: 16 internal tones, 16 of the
// cartridge.
constexpr int kBankPlaces = 16;
constexpr int kPlaces = 2 * kBankPlaces;

enum Lower { L_LINE, L_DCO, L_DCW, L_DCA, L_VIBRATO, L_PORTA, L_SOLO, L_LATCH };
// With Shift.
constexpr int kLowerLineSelect = L_LINE, kLowerRing = L_DCO, kLowerNoise = L_DCW, kLowerCompare = L_DCA;

/// What encoder `i` of the first page turns: a control of the line the lower
/// row has chosen. For line 1 these are knobs 1 and 3 to 9 of the replica's
/// strip (its wave form, three of its wave envelope, four of its amplitude).
inline int encoderParam(int i, int line) {
	using namespace cz101;
	switch (i) {
		case 0: return waveParam(line, 0);
		case 1: return levelParam(line, ENV_DCW, 0);
		case 2: return rateParam(line, ENV_DCW, 1);
		case 3: return levelParam(line, ENV_DCW, 1);
		case 4: return rateParam(line, ENV_DCA, 0);
		case 5: return rateParam(line, ENV_DCA, 1);
		case 6: return levelParam(line, ENV_DCA, 1);
		default: return rateParam(line, ENV_DCA, 2);
	}
}
constexpr const char* kEncoderLabels[push::kEncoders] = {"Wave", "DCW Lv1", "DCW Rt2", "DCW Lv2", "DCA Rt1", "DCA Rt2", "DCA Lv2", "DCA Rt3"};
constexpr int kStepMax = 99, kWaveMax = 8;

// Where the VOLUME slider is in a new module. The replica opens at 8, where one
// note on one line is +/-5 V: its oscillators start together, so a triad of the
// initialized tone begins at 15 V and the factory tones on two lines go
// higher, well beyond the +/-12 V the module (like the replica's) clips at. At
// 5 (8 dB less, the law of the slider is a square) a triad is 3 to 6 V, what
// the other machines hand to Push Core's mixer. The slider is the replica's:
// at 8 the level is the replica's.
constexpr float kOpeningVolume = 0.5f;

constexpr int kKeyRows = 4;         // SOLO off: rows 0-3 are the keyboard
constexpr int kRowDegrees = 3;      // degrees between two keyboard rows, as in Keys
constexpr int kChordNotes = theory::kMaxChordSize;
constexpr int kMaxOctave = 2;
// The octave of the bottom left pad, from C4: a bass with SOLO on (the root in
// octave 1), the middle of the keyboard with SOLO off (octave 3, as on the
// DX7, the Juno and the Polysix).
constexpr int kSoloOctave = -3, kPolyOctave = -1;
constexpr int kDefaultRate = 4;     // of the roll: a sixteenth (core::kRepeatRateTicks)
constexpr int kSceneSounds = 2 * push::kSceneButtons;  // the scene buttons reach the first sixteen of the list
constexpr int kNameLen = push::kDisplayColumnWidth;    // a name under a button of the display
constexpr int kMaxFactory = 24;     // names kept for the list (the replica has eleven tones)
// How long the keys the latch kept stay down after a new gesture, in samples:
// the engine starts a note two samples after its gate rose (three when the
// channel had to come down first), and SOLO ties two notes only when the first
// is still held then.
constexpr int kLeaveSamples = 3;
constexpr push::PushColor kHue = push::PushColor::Sky;
// The keyboard of the front panel: 49 keys from C2 (MIDI 36).
constexpr int kPanelKeys = cz101::kKeys;
constexpr int kPanelLowestKey = cz101::kLowestKey;
// Chord rows, from row 4 up.
constexpr theory::ChordFlavor kFlavors[4] = {
	theory::ChordFlavor::Basic, theory::ChordFlavor::Wide, theory::ChordFlavor::Seventh, theory::ChordFlavor::Ninth,
};
constexpr const char* kKindNames[3] = {"DCO", "DCW", "DCA"};
constexpr const char* kLineNames[4] = {"1", "2", "1+2'", "1+1'"};
// The eight wave forms of the panel (0: no second wave), in a column of the
// display, and in three letters for a tone on two lines.
constexpr const char* kWaveNames[9] = {"NONE", "SAW", "SQUARE", "PULSE", "DBL SINE", "SAW-PULS", "RESO 1", "RESO 2", "RESO 3"};
constexpr const char* kWaveCodes[9] = {"-", "SAW", "SQR", "PLS", "DSN", "SPL", "RS1", "RS2", "RS3"};

/// True on the tick where a step of the roll starts; `rate` is its length in
/// ticks (core::kRepeatRateTicks). As on the Virus B: the sixteenths are those
/// of every instrument (machine::stepStarts: the off-beat ones delayed by the
/// global swing), a thirty-second is each sixteenth and the middle of the way
/// to the next one; the other values are counted from the bar and never move.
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

/// The name of a factory tone as the replica's table has it for Rack's preset
/// menu, without its "NN_": "01_Rolling bass 1 saw" is "Rolling bass 1 saw".
inline const char* plainName(const char* file) {
	const char* p = file;
	while (*p >= '0' && *p <= '9')
		p++;
	return *p == '_' ? p + 1 : file;
}

/// That name in the eight characters of a display column. As it is when it
/// fits. Else the words lose their spaces and take a capital, and of them are
/// kept: up to the number that tells a tone from its sisters when it has one
/// ("Rolling bass 1 saw" = RollBas1), else the first and the last ("Deep long
/// bass sweep" = DeepSwee). A number stays whole; the other words share what
/// is left, the first ones served first ("Evolving pad" = EvolvPad).
inline void shortName(const char* name, char* out, size_t size) {
	constexpr int kWords = 8;
	const char* word[kWords] = {};
	int len[kWords] = {};
	int words = 0;
	for (const char* p = name; *p && words < kWords;) {
		while (*p == ' ')
			p++;
		if (!*p)
			break;
		word[words] = p;
		while (*p && *p != ' ') {
			p++;
			len[words]++;
		}
		words++;
	}
	if (static_cast<int>(std::strlen(name)) <= kNameLen) {
		std::snprintf(out, size, "%s", name);
		return;
	}
	int number = -1;
	for (int w = 1; w < words && number < 0; w++) {
		bool digits = true;
		for (int i = 0; i < len[w]; i++)
			digits = digits && word[w][i] >= '0' && word[w][i] <= '9';
		if (digits)
			number = w;
	}
	int kept[kWords] = {}, take[kWords] = {};
	int count = 0;
	if (number >= 0)
		for (int w = 0; w <= number; w++)
			kept[count++] = w;
	else if (words > 2) {
		kept[count++] = 0;
		kept[count++] = words - 1;
	}
	else
		for (int w = 0; w < words; w++)
			kept[count++] = w;
	int room = kNameLen, sharers = count;
	if (number >= 0) {
		sharers = count - 1;
		take[sharers] = len[number] < room ? len[number] : room;
		room -= take[sharers];
	}
	int share = sharers > 0 ? room / sharers : 0;
	for (int i = 0; i < sharers; i++) {
		take[i] = len[kept[i]] < share ? len[kept[i]] : share;
		room -= take[i];
	}
	for (int i = 0; i < sharers && room > 0; i++) {
		int more = len[kept[i]] - take[i] < room ? len[kept[i]] - take[i] : room;
		take[i] += more;
		room -= more;
	}
	char buf[kNameLen + 1];
	int n = 0;
	for (int i = 0; i < count; i++)
		for (int j = 0; j < take[i] && n < kNameLen; j++) {
			char ch = word[kept[i]][j];
			buf[n++] = j == 0 && ch >= 'a' && ch <= 'z' ? static_cast<char>(ch - 'a' + 'A') : ch;
		}
	buf[n] = 0;
	std::snprintf(out, size, "%s", buf);
}

/// The jacks of the module, as the replica's module reads them.
struct In {
	int channels = 0;               // of the cable in GATE, 0 = no cable
	float pitch[kSlots] = {};       // V/OCT, 1 V/oct, 0 V = C4
	float gate[kSlots] = {};        // a note is held above 1 V
	float velocity[kSlots] = {};    // VELOCITY, 0..10 V
	bool velocityOn = false;        // a cable is in VELOCITY
	float bend = 0.f;               // BEND, -1..1 for +/-5 V: added to the wheel
	bool wheelOn = false;           // a cable is in VIBRATO: it has the depth of the vibrato
	float wheel = 1.f;              // VIBRATO, 0..1 for 0-10 V
	// A Push Chords next door (core/NoteLink.hpp), while it plays this synth.
	bool linked = false;
	core::NoteFrame link;
};

struct Out {
	float audio = 0.f;  // volts
};

// (lot 0812B, niveaux) The level of each factory tone, tenths of dB on the
// output. A triad of pads held 3 s at velocity 100, a bass (its name) one pad
// (tools/lot0812b_niveaux.cpp): -25.9 .. -11.0 LUFS, 15 LU apart, median -19.9;
// brought to +-2 LU of it, the timbre untouched.
constexpr twinlevel::Entry kSoundLevels[] = {
	{"RollBas2", 16}, {"RollBas3", 29}, {"DeepHoll", -25}, {"DeepSwee", -37}, {"LaserZap", 40}, {"SawLead", -69},
};

struct Surface : cz101::PanelHost {
	cz101::Engine engine;
	float knob[P_COUNT];
	float sampleRate = 48000.f;

	// The tone heard is the params; this is the rest of the instrument, as the
	// replica's module holds it (Cz101.cpp).
	cz101::Tone memory[kPlaces];         // 16 internal tones, 16 of the cartridge
	cz101::Tone reference;               // the tone as it was recalled or written
	cz101::Tone other;                   // what COMPARE/RECALL brings back
	bool comparing = false;
	std::vector<cz101::Preset> factory;  // the replica's own tones, read once here
	char factoryShort[kMaxFactory][kNameLen + 1] = {};
	cz101::Panel panel;                  // keys, display, indicators and the envelope chosen
	int sound = -1;                      // the sound of the list called last, -1 = none
	twinlevel::Trim level;               // (lot 0812B) the level of that factory tone (kSoundLevels)

	// What the engine was last given: the tone, and the values it was made from.
	cz101::Tone current;
	float applied[cz101::PARAM_BEND];
	bool heldFollows = false;  // (lot 7) the next edit is heard on the notes held (CANOPEE's)

	// The cable the engine reads: who holds each of its eight channels.
	enum Source : uint8_t { K_FREE, K_PAD, K_CABLE, K_LINK };
	struct Key {
		uint8_t source = K_FREE;
		bool down = false;
		bool joined = false;    // rolling: it was down when the step started
		bool retrig = false;    // one sample low before it goes up (again)
		int id = 0;             // a pad key: its MIDI note; else the channel of the cable or of the link
		float volts = 0.f;      // 1 V/oct, 0 V = C4
		float velocity = 10.f;  // 0..10 V, as the VELOCITY jack
		uint32_t stamp = 0;     // when it went down, or when it was let go
	};
	Key key[kSlots];
	uint32_t stamp = 0;
	bool cableDown[kSlots] = {};
	bool linkDown[core::kLinkVoices] = {};

	// What each pad plays while it is down (MIDI notes, -1 = nothing).
	int8_t padNotes[push::kPadCount][kChordNotes];
	bool padDown[push::kPadCount] = {};
	uint8_t padPressure[push::kPadCount] = {};
	uint8_t refs[128] = {};       // pads, keys of the panel (or the latch) holding each note
	bool latchedNote[128] = {};   // kept by the latch
	bool leaving[128] = {};       // kept until now: let go a few samples after the new keys
	bool anyLeaving = false;
	int leaveWait = 0;
	bool latch = false;
	theory::Chord lastChord;      // for the voice leading
	int litRow = -1, litCol = -1; // the chord pad played last
	int octave = 0;
	float bend = 0.f;             // the strip, added to the wheel of the panel
	float vibWheel = 1.f;         // Shift + strip: the depth of the vibrato, 0..1, where it was left
	float channelPressure = 0.f;  // 0..1, when the device sends one pressure for all the pads
	bool stripTouched = false, stripWheel = false;
	float stripRest;

	// The roll, on Core's clock.
	bool roll = false, repeatHeld = false;
	int rollRate = kDefaultRate;  // index in core::kRepeatRateTicks
	bool rollGate = false;        // the open half of a step
	int rollSince = 0;            // ticks since the step started

	// The front panel (UI thread on the other side).
	std::atomic<uint64_t> panelKeys{0};    // keys held with the mouse, bit 0 = the lowest C
	std::atomic<uint64_t> shownKeys{0};    // keys held, pads and mouse together
	std::atomic<char> lcd[2][16];          // the two lines of the display
	std::atomic<int> cursorLine{-1}, cursorColumn{0};
	std::atomic<uint64_t> leds{0};         // the indicators, cz101::Led
	std::atomic<float> bendShown{0.f};     // where the pitch wheel is, strip included
	uint64_t panelDown = 0;                // the keys of the panel as the surface has them
	bool panelMoved = false;               // the panel logic changed a param in this pass

	// What Select and Shift show, and the two-second messages (core/Guide.hpp).
	core::Guide guide;

	// One level of undo: everything a sound called, a tone written, initialized
	// or loaded from a file replaces (the tone with its retouches, what COMPARE
	// holds, the place it came from and the 32 tones of the memory). A second
	// Undo redoes.
	struct Undo {
		uint32_t serial = 0;  // one more each time something is kept (Instrument::undoStamp)
		bool armed = false, undone = false;
		float knob[cz101::VOICE_PARAMS] = {};
		int sound = -1;
		cz101::Tone reference, other;
		int genLabel = -1;  // (lot 0812D repliques)
		bool comparing = false;
		int bank = cz101::Panel::MEMORY_INTERNAL, number = 0;
		bool select = false;
		cz101::Tone memory[kPlaces];
		char what[32] = {};
	} undo;

	Surface() {
		factory = cz101::factoryPresets();
		for (int i = 0; i < factoryCount() && i < kMaxFactory; i++)
			shortName(plainName(factory[static_cast<size_t>(i)].file), factoryShort[i], sizeof(factoryShort[i]));
		// A blank instrument: the initialized tone and the EFFECT section as the
		// replica opens (the defaults of its params), the volume apart.
		for (int id = 0; id < P_COUNT; id++)
			knob[id] = id < cz101::PARAM_BUTTON ? cz101::paramSpec(id).def : 0.f;
		knob[cz101::PARAM_VOLUME] = kOpeningVolume;
		std::memcpy(applied, knob, sizeof(applied));
		cz101::valuesToSettings(knob, engine.core.fx);
		for (auto& pad : padNotes)
			for (int8_t& n : pad)
				n = -1;
		for (int l = 0; l < 2; l++)
			for (int i = 0; i < 16; i++)
				lcd[l][i].store(panel.lcd[l][i]);
		stripRest = push::stripValue(8192);
	}

	void setSampleRate(float sr) {
		if (sr != sampleRate) {
			sampleRate = sr;
			engine.setSampleRate(sr);
		}
	}

	// --- the tone -----------------------------------------------------------------
	int whole(int id) const { return static_cast<int>(std::lround(knob[id])); }
	bool on(int id) const { return knob[id] >= 0.5f; }
	int lineSelect() const { return cz101::clampi(whole(cz101::PARAM_LINE_SELECT), 0, 3); }
	bool twoLines() const { return lineSelect() >= cz101::LINE_1_2; }
	bool solo() const { return on(cz101::PARAM_SOLO); }
	/// Line `line` (0 or 1) of the tone sounds with the LINE SELECT chosen.
	bool lineHeard(int line) const {
		int ls = lineSelect();
		return line == 0 ? ls != cz101::LINE_2 : (ls == cz101::LINE_2 || ls == cz101::LINE_1_2);
	}
	/// The envelope the two ENV pages of the Device button show (and the keys of
	/// the panel chose last).
	int line() const { return cz101::clampi(panel.line, 0, 1); }
	int kind() const { return cz101::clampi(panel.kind, 0, 2); }
	/// Step `step` (0-7) of an envelope still does something: its rate up to the
	/// end point, its level before it (the end point has level 0).
	bool stepUsed(int ln, int kd, int step, bool level) const {
		int end = cz101::clampi(whole(cz101::endParam(ln, kd)), 1, cz101::kSteps);
		return level ? step < end - 1 : step < end;
	}
	bool vibratoActs() const { return on(cz101::PARAM_VIBRATO_ON) && whole(cz101::PARAM_VIBRATO_DEPTH) > 0; }

	/// The 128 values of a tone, into the params and out of them.
	void applyTone(const cz101::Tone& t) { cz101::toneToValues(t, knob); }
	cz101::Tone readTone() const {
		cz101::Tone t;
		cz101::valuesToTone(knob, t);
		return t;
	}
	/// As the replica's module compares two tones (Cz101.cpp): by the 128 bytes
	/// the machine keeps of them.
	static bool same(const cz101::Tone& a, const cz101::Tone& b) {
		uint8_t x[cz101::kToneBytes], y[cz101::kToneBytes];
		cz101::toneToBytes(a, x);
		cz101::toneToBytes(b, y);
		return std::memcmp(x, y, cz101::kToneBytes) == 0;
	}
	/// The tone is no more the one that was recalled or written.
	bool retouched() const { return !same(readTone(), reference); }
	/// What the COMPARE indicator of the panel says (the replica's module): the
	/// tone was retouched, or COMPARE/RECALL holds the one a recall replaced.
	bool edited() const { return comparing || retouched(); }
	/// The params into the engine, when one of them moved: the tone (only when it
	/// is another one, as the replica's module does) and the EFFECT section.
	void applyPanel() {
		const bool follow = heldFollows;
		heldFollows = false;
		if (std::memcmp(knob, applied, sizeof(applied)) == 0)
			return;
		std::memcpy(applied, knob, sizeof(applied));
		cz101::Tone t = readTone();
		if (!same(t, current)) {
			const cz101::Tone was = current;
			current = t;
			engine.setTone(t);
			if (follow)
				engine.core.refreshSteps(was);
		}
		cz101::valuesToSettings(knob, engine.core.fx);
	}
	/// The engine still sees a gate up somewhere.
	bool engineHolds() const {
		for (uint8_t s : engine.cvState)
			if (s)
				return true;
		return false;
	}

	// --- the sounds: the factory tones, then the 32 of the memory ---------------------
	int factoryCount() const { return static_cast<int>(factory.size()); }
	int soundCount() const { return factoryCount() + kPlaces; }
	/// The place of a sound as the list writes it: "F3" a factory tone, "INT12" a
	/// tone of the internal memory, "CART5" one of the cartridge.
	void soundId(int n, char* buf, size_t size) const {
		int place = n - factoryCount();
		if (place < 0)
			std::snprintf(buf, size, "F%d", n + 1);
		else if (place < kBankPlaces)
			std::snprintf(buf, size, "INT%d", place + 1);
		else
			std::snprintf(buf, size, "CART%d", place - kBankPlaces + 1);
	}
	/// A tone of the memory has no name on the machine: `init` when it is the
	/// initialized tone, else the wave form of the line that sounds, or of both
	/// ("SAW+RS2", "SQRx2" for 1+1').
	static void describe(const cz101::Tone& t, char* buf, size_t size) {
		int a = cz101::clampi(t.line[0].first, 1, 8), b = cz101::clampi(t.line[1].first, 1, 8);
		if (same(t, cz101::Tone()))
			std::snprintf(buf, size, "init");
		else if (t.lineSelect == cz101::LINE_1)
			std::snprintf(buf, size, "%s", kWaveNames[a]);
		else if (t.lineSelect == cz101::LINE_2)
			std::snprintf(buf, size, "%s", kWaveNames[b]);
		else if (t.lineSelect == cz101::LINE_1_2)
			std::snprintf(buf, size, "%s+%s", kWaveCodes[a], kWaveCodes[b]);
		else
			std::snprintf(buf, size, "%sx2", kWaveCodes[a]);
	}
	/// Its name, in the eight characters of a column.
	void soundName(int n, char* buf, size_t size) const {
		if (size)
			buf[0] = 0;
		if (n >= 0 && n < factoryCount())
			std::snprintf(buf, size, "%s", n < kMaxFactory ? factoryShort[n] : "");
		else if (n >= factoryCount() && n < soundCount())
			describe(memory[n - factoryCount()], buf, size);
	}
	/// Its name in full, for a message: the replica's own for a factory tone.
	void soundFullName(int n, char* buf, size_t size) const {
		if (n >= 0 && n < factoryCount())
			std::snprintf(buf, size, "%s", plainName(factory[static_cast<size_t>(n)].file));
		else
			soundId(n, buf, size);
	}
	/// What the tone heard is called: the sound called last (a factory tone by
	/// its short name, a place of the memory by its number), `INIT TONE` on a
	/// blank instrument, `FILE TONE` for one that came from a file or a preset of
	/// Rack. `*`: retouched since.
	void label(char* buf, size_t size) const {
		char name[16];
		if (sound >= 0 && sound < factoryCount())
			soundName(sound, name, sizeof(name));
		else if (sound >= 0)
			soundId(sound, name, sizeof(name));
		else if (genLabel >= 0)  // (lot 0812D repliques)
			std::snprintf(name, sizeof(name), "GEN %s", gencz::kStyleNames[genLabel]);
		else
			std::snprintf(name, sizeof(name), "%s", same(reference, cz101::Tone()) ? "INIT TONE" : "FILE TONE");
		std::snprintf(buf, size, "%s%s", name, retouched() ? "*" : "");
	}
	/// What the eight sounds of a page of the list are.
	void pageName(int page, char* buf, size_t size) const {
		static const char* const kGroup[3] = {"factory", "internal", "cartridge"};
		static const char* const kTag[3] = {"F", "INT", "CART"};
		int f = factoryCount();
		int first = page * push::kRowButtons, last = first + push::kRowButtons - 1;
		if (last >= soundCount())
			last = soundCount() - 1;
		auto group = [&](int n) { return n < f ? 0 : (n < f + kBankPlaces ? 1 : 2); };
		auto number = [&](int n) { return n < f ? n + 1 : (n - f) % kBankPlaces + 1; };
		int a = group(first), b = group(last);
		if (a == b)
			std::snprintf(buf, size, "%s %d-%d", kGroup[a], number(first), number(last));
		else {
			// Two kinds on the page: the last of the first, the first of the second.
			int edge = b == 1 ? f : f + kBankPlaces;
			char both[40];
			std::snprintf(both, sizeof(both), "%s%d-%d + %s1-%d", kTag[a], number(first), number(edge - 1), kTag[b], number(last));
			if (std::strlen(both) > 16)
				std::snprintf(both, sizeof(both), "%s%d-%d+%s1-%d", kTag[a], number(first), number(edge - 1), kTag[b], number(last));
			std::snprintf(buf, size, "%s", both);
		}
	}

	/// What is about to be replaced, for Undo.
	void keep(const char* fmt, ...) {
		std::memcpy(undo.knob, knob, sizeof(undo.knob));
		undo.sound = sound;
		undo.genLabel = genLabel;
		undo.reference = reference;
		undo.other = other;
		undo.comparing = comparing;
		undo.bank = panel.memory;
		undo.number = panel.number;
		undo.select = panel.select;
		for (int i = 0; i < kPlaces; i++)
			undo.memory[i] = memory[i];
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
		k.styles = gencz::ST_COUNT;
		return k;
	}();
	float anchorKnob[cz101::VOICE_PARAMS] = {};
	bool anchorSet = false;
	int genLabel = -1;         // the role of the GEN heard (its name), -1 = none
	bool genChanged = false;   // the module writes the params back (CZ101.cpp)
	void genSoundNow() {
		keep("GEN %s", gencz::kStyleNames[genKeys.style]);
		sgen::Dice d(genKeys.nextSeed());
		recallTone(gencz::genTone(genKeys.style, d));
		comparing = false;
		sound = -1;
		genLabel = genKeys.style;
		std::memcpy(anchorKnob, knob, sizeof(anchorKnob));
		anchorSet = true;
		guide.say("GEN %s", gencz::kStyleNames[genKeys.style]);
	}
	void mutateSoundNow() {
		if (!anchorSet) {
			std::memcpy(anchorKnob, knob, sizeof(anchorKnob));
			anchorSet = true;
		}
		keep("MUTATE");
		std::memcpy(knob, anchorKnob, sizeof(anchorKnob));
		sgen::Dice d(genKeys.nextSeed());
		gencz::mutateValues(genKeys.style, d, knob);
		guide.say("MUTATE %s  Del+New=back", gencz::kStyleNames[genKeys.style]);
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
		for (int i = 0; i < cz101::VOICE_PARAMS; i++)
			std::swap(knob[i], undo.knob[i]);
		std::swap(sound, undo.sound);
		std::swap(genLabel, undo.genLabel);
		std::swap(reference, undo.reference);
		std::swap(other, undo.other);
		std::swap(comparing, undo.comparing);
		std::swap(panel.memory, undo.bank);
		std::swap(panel.number, undo.number);
		std::swap(panel.select, undo.select);
		for (int i = 0; i < kPlaces; i++)
			std::swap(memory[i], undo.memory[i]);
		undo.undone = !undo.undone;
		guide.say("%s: %s", undo.undone ? "UNDO" : "REDO", undo.what);
	}

	/// A tone onto the panel as a tone selector recalls one (the replica's
	/// module, Cz101.cpp): the tone that was being edited stays within reach of
	/// COMPARE/RECALL.
	void recallTone(const cz101::Tone& t) {
		cz101::Tone was = readTone();
		comparing = !same(was, reference);
		if (comparing)
			other = was;
		reference = t;
		applyTone(reference);
	}
	/// The display of the panel on a place of the memory (0-31).
	void showPlace(int place) {
		panel.memory = place >= kBankPlaces ? cz101::Panel::MEMORY_CARTRIDGE : cz101::Panel::MEMORY_INTERNAL;
		panel.number = place % kBankPlaces;
		panel.select = panel.number >= 8;
		panel.page = cz101::Panel::PAGE_TONE;
	}
	/// A sound of the list onto the panel: the 128 values of the tone. The
	/// volume, the EFFECT section, the tuning and the memory do not move, as when
	/// a tone is recalled on the machine. Undo brings the tone it replaces back,
	/// retouches included.
	void callSound(int n) {
		if (n < 0 || n >= soundCount())
			return;
		char was[16], now[16];
		label(was, sizeof(was));
		if (n < factoryCount())
			soundName(n, now, sizeof(now));
		else
			soundId(n, now, sizeof(now));
		keep("%s over %s", now, was);
		if (n < factoryCount())
			recallTone(factory[static_cast<size_t>(n)].tone);
		else {
			recallTone(memory[n - factoryCount()]);
			showPlace(n - factoryCount());
		}
		sound = n;
	}
	/// The initialized tone (the module's menu).
	void callInit() {
		keep("tone initialized");
		genLabel = -1;
		reference = cz101::Tone();
		comparing = false;
		applyTone(reference);
		sound = -1;
	}
	/// A .syx file, as the replica's module takes it: one tone is played and the
	/// memory is left as it is; several go into the memory, the first sixteen
	/// internal and the next sixteen in the cartridge, and the first is recalled.
	void loadTones(const cz101::Tone* tones, int count) {
		if (count <= 0)
			return;
		genLabel = -1;
		if (count == 1) {
			keep("tone loaded");
			reference = tones[0];
			comparing = false;
			applyTone(reference);
			sound = -1;
			return;
		}
		keep("%d tones loaded", count < kPlaces ? count : kPlaces);
		for (int i = 0; i < kPlaces && i < count; i++)
			memory[i] = tones[i];
		recallTone(memory[0]);
		comparing = false;
		showPlace(0);
		sound = factoryCount();
	}

	// --- what the panel logic asks its host (cz101::PanelHost) -----------------------
	float get(int param) override { return param >= 0 && param < P_COUNT ? knob[param] : 0.f; }
	void set(int param, float value) override {
		if (param < 0 || param >= P_COUNT)
			return;
		knob[param] = value;
		panelMoved = true;
	}
	void recall(int place) override {
		callSound(factoryCount() + cz101::clampi(place, 0, kPlaces - 1));
		panelMoved = true;
	}
	void store(int place) override {
		place = cz101::clampi(place, 0, kPlaces - 1);
		char id[16];
		soundId(factoryCount() + place, id, sizeof(id));
		keep("%s written", id);
		reference = readTone();
		memory[place] = reference;
		comparing = false;
		sound = factoryCount() + place;
	}
	void compare() override {
		cz101::Tone was = readTone();
		if (comparing) {
			applyTone(other);
			comparing = false;
			panelMoved = true;
		}
		else if (!same(was, reference)) {
			other = was;
			applyTone(reference);
			comparing = true;
			panelMoved = true;
		}
	}
	bool altered() override { return edited(); }

	// --- the keys of the cable -------------------------------------------------------
	/// How many channels the engine reads: its eight notes, four on two lines;
	/// with SOLO all eight, of which the last one gated sounds.
	int keys() const { return engine.core.fx.solo ? kSlots : engine.core.slots(); }
	int find(uint8_t source, int id) const {
		for (int k = 0; k < kSlots; k++)
			if (key[k].down && key[k].source == source && key[k].id == id)
				return k;
		return -1;
	}
	/// The key at `k` loses its channel (it was taken, or the tone went to two lines).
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
		if (k >= n) {  // on a channel the engine reads no more: it takes another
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
		// The engine still sees a gate there (the key that had the channel, or
		// this very key struck again): one sample low and the note starts again.
		x.retrig = engine.cvState[k] != 0;
		// Rolling: a key that comes within the first tick of a step is in time
		// for it (a hand a hair late, a chord of the module next door that
		// changes on the beat); later, it waits for the next step.
		x.joined = roll && rollGate && rollSince == 0 && source != K_CABLE;
		if (x.joined && engine.core.fx.solo)
			for (int i = 0; i < kSlots; i++)
				if (i != k && key[i].source != K_CABLE)
					key[i].joined = false;  // SOLO rolls the last key alone
	}
	void lift(uint8_t source, int id) {
		int k = find(source, id);
		if (k < 0)
			return;
		key[k].down = false;
		key[k].source = K_FREE;
		key[k].stamp = ++stamp;
	}
	int heldKeys() const {
		int n = 0;
		for (const Key& x : key)
			n += x.down;
		return n;
	}

	// --- notes of the pads and of the panel's keyboard ----------------------------------
	static float noteVolts(int note) { return static_cast<float>(note - 60) / 12.f; }
	/// The velocity of a pad (1-127) as the VELOCITY jack has it.
	static float velocityVolts(int velocity) {
		return 10.f * static_cast<float>(velocity < 1 ? 1 : (velocity > 127 ? 127 : velocity)) / 127.f;
	}
	void noteOn(int note, float velocity) {
		if (note < 0 || note > 127)
			return;
		if (latchedNote[note] || leaving[note]) {  // struck again under the latch: it is the pad's now
			latchedNote[note] = leaving[note] = false;
			refs[note]--;
		}
		// A key that sounds already is struck again: the tones of the machine
		// die away, and the oscillators start again with every note.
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
			if (latchedNote[n] || leaving[n]) {
				latchedNote[n] = leaving[n] = false;
				noteOff(n);
			}
		anyLeaving = false;
	}
	/// A new gesture under the latch: what was kept goes, but only once the
	/// engine has started the new keys beside it (process() lets it go).
	void leaveLatched() {
		for (int n = 0; n < 128; n++)
			if (latchedNote[n]) {
				latchedNote[n] = false;
				leaving[n] = true;
				anyLeaving = true;
				leaveWait = kLeaveSamples;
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
	/// Notes the engine holds a gate for.
	int gatedNotes() const {
		int n = 0;
		for (int s = 0; s < engine.core.slots(); s++)
			n += engine.core.slot[s].gate ? 1 : 0;
		return n;
	}
	/// The hardest pad, 0..1.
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
		bool one = solo();
		if (!one && row >= kKeyRows)
			return -1;
		int note = theory::degreePitch(*c.scale, c.root, col + kRowDegrees * row, octave + (one ? kSoloOctave : kPolyOctave)) + 60;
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
		if (solo() || row < kKeyRows) {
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
		padPressure[index] = 0;
		float volts = velocityVolts(velocity);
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
			if (latch && !latchedNote[note] && !leaving[note] && refs[note] == 1)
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
					bend = 0.f;  // the pitch wheel springs back, the depth of the vibrato stays
				else if (stripWheel && whole(cz101::PARAM_VIBRATO_DEPTH) == 0)
					guide.say("VIBRATO: depth 0 (page VIB+WAVE)");
				else if (stripWheel && !on(cz101::PARAM_VIBRATO_ON))
					guide.say("VIBRATO: off (button 5)");
				break;
			case T::Strip:
				if (stripWheel) {  // Shift + strip: the depth of the vibrato, from the bottom up
					vibWheel = e.strip < 0.f ? 0.f : (e.strip > 1.f ? 1.f : e.strip);
					if (vibratoActs())
						guide.say("VIBRATO DEPTH %d%%", static_cast<int>(std::lround(vibWheel * 100.f)));
				}
				else  // the pitch wheel, around the rest position of the strip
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
				int id = encoderParam(i, line());
				int v = whole(id);
				if (i == 0)  // the wave form: a choice, one position per turn event
					v = machine::nudgeStepped(v, e.delta, 1, kWaveMax);
				else {
					// A rate or a level, 0 to 99: a fast turn counts more (the delta is
					// accelerated), Shift goes one step at a time.
					v += c.shift ? (e.delta > 0 ? 1 : e.delta < 0 ? -1 : 0) : e.delta;
					v = cz101::clampi(v, 0, kStepMax);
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
				break;
			}
			default:
				break;
		}
	}

	/// The envelope of the ENV pages: the DCO, DCW or DCA ENV key of that line,
	/// pressed on the panel (its indicator lights, its display shows the steps).
	void chooseEnvelope(int ln, int kd) { panel.press(cz101::B_LINE + 6 * ln + 1 + 2 * kd, *this); }

	void lowerDown(int index, bool shift) {
		using namespace cz101;
		// Shift gives buttons 1-4 another meaning; 5-8 are the same with it (the
		// latch pedal works whatever is held).
		if (shift && index <= kLowerCompare) {
			if (index == kLowerLineSelect)
				panel.press(B_LINE_SELECT, *this);  // 1, 2, 1+2', 1+1' and round again
			else if (index == kLowerRing || index == kLowerNoise) {
				// Only with two lines, and never both: the keys of the panel see to it.
				if (!twoLines())
					guide.say("%.7s: two lines only (LINE SEL)", index == kLowerRing ? "RING" : "NOISE");
				else
					panel.press(index == kLowerRing ? B_RING : B_NOISE, *this);
			}
			else if (index == kLowerCompare) {
				bool was = comparing;
				panel.press(B_COMPARE, *this);
				if (was == comparing)
					guide.say("COMPARE: the tone was not edited");
			}
			return;
		}
		switch (index) {
			case L_LINE:
				chooseEnvelope(1 - line(), kind());
				if (!lineHeard(line()))
					guide.say("LINE %d: not heard (LINE SEL %.5s)", line() + 1, kLineNames[lineSelect()]);
				break;
			case L_DCO:
			case L_DCW:
			case L_DCA:
				chooseEnvelope(line(), index - L_DCO);
				break;
			case L_VIBRATO:
				// The key does nothing while the depth of the vibrato is 0 [Manual, p. 7].
				if (whole(PARAM_VIBRATO_DEPTH) == 0)
					guide.say("VIBRATO: depth 0 (page VIB+WAVE)");
				else
					panel.press(B_VIBRATO_ON, *this);
				break;
			case L_PORTA:
				panel.press(B_PORTAMENTO_ON, *this);
				if (on(PARAM_PORTAMENTO_ON) && whole(PARAM_PORTAMENTO_TIME) == 0)
					guide.say("PORTA on: time 0 (page EFFECT)");
				break;
			case L_SOLO: panel.press(B_SOLO, *this); break;
			default:
				latch = !latch;
				if (!latch)
					releaseLatched();
				break;
		}
	}

	void sceneDown(int index, bool shift) {
		if (repeatHeld) {  // the rate of the roll, as on Keys
			rollRate = index;
			return;
		}
		callSound(index + (shift ? push::kSceneButtons : 0));
	}

	// --- clock --------------------------------------------------------------------
	int rollTicks() const { return core::kRepeatRateTicks[rollRate < 0 ? 0 : (rollRate >= push::kSceneButtons ? push::kSceneButtons - 1 : rollRate)]; }
	void clearRoll() {
		rollGate = false;
		rollSince = 0;
		for (Key& x : key)
			x.joined = false;
	}
	/// A step starts: the keys held are struck. With SOLO the last one alone.
	void joinStep() {
		bool one = engine.core.fx.solo;
		int newest = -1;
		for (int k = 0; k < kSlots; k++) {
			Key& x = key[k];
			x.joined = x.down && x.source != K_CABLE && !one;
			if (x.down && x.source != K_CABLE && one && (newest < 0 || x.stamp > key[newest].stamp))
				newest = k;
		}
		if (newest >= 0)
			key[newest].joined = true;
		for (int k = 0; k < kSlots; k++)
			if (key[k].joined && engine.cvState[k] != 0)
				key[k].retrig = true;  // still up from the step before: struck again all the same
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

	// --- front panel ------------------------------------------------------------
	/// The machine's front panel, read a hundred times a second (its messages
	/// stay a second and a half): `buttons` are its B_COUNT keys. Returns true
	/// when the pass changed the params (VALUE, a tone recalled or compared, an
	/// indicator key): the module then moves them.
	bool panelPass(const bool* buttons) {
		panelMoved = false;
		panel.update(buttons, *this);
		for (int l = 0; l < 2; l++)
			for (int i = 0; i < 16; i++)
				lcd[l][i].store(panel.lcd[l][i], std::memory_order_relaxed);
		cursorLine.store(panel.cursorLine, std::memory_order_relaxed);
		cursorColumn.store(panel.cursorColumn, std::memory_order_relaxed);
		leds.store(panel.leds, std::memory_order_relaxed);
		uint64_t shown = 0;
		for (int i = 0; i < kPanelKeys; i++)
			if (refs[kPanelLowestKey + i] > 0)
				shown |= uint64_t(1) << i;
		shownKeys.store(shown, std::memory_order_relaxed);
		bendShown.store(cz101::clampf(knob[cz101::PARAM_BEND] + bend, -1.f, 1.f), std::memory_order_relaxed);
		return panelMoved;
	}

	/// The keys of the panel play like the pads (the machine has no velocity:
	/// they are struck in full).
	void readPanelKeys() {
		uint64_t want = panelKeys.load(std::memory_order_relaxed);
		uint64_t changed = want ^ panelDown;
		if (!changed)
			return;
		for (int i = 0; i < kPanelKeys; i++) {
			uint64_t bit = uint64_t(1) << i;
			if (!(changed & bit))
				continue;
			if (want & bit)
				noteOn(kPanelLowestKey + i, 10.f);
			else
				noteOff(kPanelLowestKey + i);
		}
		panelDown = want;
	}

	/// The keys of the panel let go (a reset of the module).
	void releasePanelKeys() { panelKeys.store(0, std::memory_order_relaxed); }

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

	/// The instrument as a new module has it: silence, nothing held, the memory
	/// blank, the panel as it opens. The params are the module's to reset.
	void reset() {
		engine.core.silence();
		engine.forget();
		for (Key& x : key)
			x = Key();
		for (int n = 0; n < 128; n++) {
			refs[n] = 0;
			latchedNote[n] = leaving[n] = false;
		}
		for (bool& d : padDown)
			d = false;
		for (uint8_t& p : padPressure)
			p = 0;
		for (bool& d : cableDown)
			d = false;
		for (bool& d : linkDown)
			d = false;
		anyLeaving = false;
		latch = false;
		lastChord = theory::Chord();
		litRow = litCol = -1;
		bend = channelPressure = 0.f;
		vibWheel = 1.f;
		stripTouched = stripWheel = false;
		roll = repeatHeld = false;
		clearRoll();
		releasePanelKeys();
		panelDown = 0;
		for (cz101::Tone& t : memory)
			t = cz101::Tone();
		reference = other = cz101::Tone();
		comparing = false;
		panel = cz101::Panel();
		sound = -1;
		undo.armed = false;
		guide.release();
	}

	// --- audio --------------------------------------------------------------------
	static float sane(float v) { return std::isfinite(v) ? v : 0.f; }
	/// The cable in GATE and the Chords next door: their notes are keys beside
	/// the pads'. A key is down at 1 V, as the engine reads its cable; while it
	/// is held its pitch follows.
	void outside(const In& in) {
		for (int ch = 0; ch < kSlots; ch++) {
			bool now = ch < in.channels && in.gate[ch] >= 1.f;
			if (now && !cableDown[ch])
				strike(K_CABLE, ch, sane(in.pitch[ch]), in.velocityOn ? sane(in.velocity[ch]) : 10.f);
			else if (!now && cableDown[ch])
				lift(K_CABLE, ch);
			else if (now) {
				int k = find(K_CABLE, ch);
				if (k >= 0)
					key[k].volts = sane(in.pitch[ch]);
			}
			cableDown[ch] = now;
		}
		// The chord, a key per voice; SOLO has one voice and takes the bass: the
		// lowest note of the chord an octave down, as the BASS jack of Chords and
		// the mono synths have it, followed under a held gate.
		bool one = engine.core.fx.solo;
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
		genAct(genKeys.stopped(c.running));  // (lot 0812D) the clock stopped: what waits, now
		guide.advance(1.f / sampleRate);
		readPanelKeys();
		if (!voiceOn) {
			// The engine does not run: its gates come down, so that nothing it was
			// playing is found still held when the voice comes back.
			if (engineHolds())
				engine.readCables(cz101::CvIn());
			applyPanel();
			letGo();
			return out;
		}
		// SOLO moved while the engine holds notes: they are let go first, for one
		// sample, the way they were started (the engine would leave a note of the
		// other way of playing held for ever); the keys still down start again.
		bool flush = solo() != engine.core.fx.solo && engineHolds();
		if (!flush)
			applyPanel();
		// Fewer channels than before (a tone on two lines): the keys beyond are let go.
		int n = keys();
		for (int k = n; k < kSlots; k++)
			if (key[k].down)
				drop(k);
		outside(in);

		cz101::CvIn cv;
		cv.channels = n;
		cv.velocityOn = true;
		bool rolling = roll && c.running;
		for (int k = 0; k < n; k++) {
			Key& x = key[k];
			bool up = x.down && !x.retrig && !flush;
			// Rolling: up from the start of a step to its middle, for the keys
			// that were down when it started. A cable keeps its own gates.
			if (up && rolling && x.source != K_CABLE)
				up = x.joined && rollGate;
			x.retrig = false;
			cv.gate[k] = up ? 10.f : 0.f;
			cv.pitch[k] = x.volts;
			cv.velocity[k] = x.velocity;
		}
		// As the replica's module hands its controls over (Cz101.cpp); the strip
		// moves the wheel from where the panel holds it, and the depth of the
		// vibrato is the cable's, or where Shift + strip left it, pushed up by
		// the pressure of the pads.
		cz101::Controls ctl;
		ctl.volume = knob[cz101::PARAM_VOLUME];
		ctl.bend = cz101::clampf(knob[cz101::PARAM_BEND] + bend + sane(in.bend), -1.f, 1.f);
		float depth = in.wheelOn ? cz101::clampf(sane(in.wheel), 0.f, 1.f) : vibWheel;
		float pressed = pressure();
		ctl.wheel = pressed > depth ? pressed : depth;
		out.audio = engine.process(ctl, cv) * level.step(sound, kSoundLevels, [this](int n, char* buf, size_t size) {
			if (n < 0 || n >= factoryCount())
				return false;
			soundName(n, buf, size);
			return true;
		});  // (lot 0812B)
		if (anyLeaving && --leaveWait <= 0)
			letGo();
		return out;
	}

	/// The note SOLO plays, when a pad holds it: -1 = none.
	int soundingNote() const {
		if (!engine.core.fx.solo || engine.soloCount <= 0)
			return -1;
		int k = engine.soloStack[engine.soloCount - 1];
		return k >= 0 && k < kSlots && key[k].down && key[k].source == K_PAD ? key[k].id : -1;
	}

	// --- Push view ----------------------------------------------------------------
	void render(core::Canvas& cv, const Context& c) const {
		using push::PushColor;
		using push::Led;
		using push::ButtonColor;
		using namespace cz101;
		bool one = solo();
		int sounding = one ? soundingNote() : -1;
		int rows = one ? push::kPadRows : kKeyRows;
		for (int row = 0; row < rows; row++)
			for (int col = 0; col < push::kPadCols; col++) {
				int degree = theory::floorMod(col + kRowDegrees * row, c.scale->size);
				int note = keyNote(row, col, c);
				bool held = note >= 0 && refs[note] > 0;
				PushColor pc = note < 0 ? PushColor::Off
				             : note == sounding || (!one && held) ? PushColor::White  // the note that sounds
				             : held ? PushColor::Grey                                // held under it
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

		// The line the pages edit: green = line 1, yellow = line 2, red = a line
		// that LINE SELECT leaves silent; its envelope chosen is the bright one.
		int ln = line(), kd = kind(), ls = lineSelect();
		auto sw = [&](int i, bool lit, ButtonColor color = ButtonColor::Green) {
			cv.setLower(i, lit ? color : ButtonColor::Amber, lit ? Led::Full : Led::Dim);
		};
		if (c.shift) {
			static const ButtonColor kFour[4] = {ButtonColor::Green, ButtonColor::Yellow, ButtonColor::Amber, ButtonColor::Red};
			for (int i = 0; i <= kLowerCompare; i++)
				cv.setLower(i, ButtonColor::Off, Led::Dim);
			cv.setLower(kLowerLineSelect, kFour[ls], Led::Full);
			if (twoLines()) {
				sw(kLowerRing, on(PARAM_RING));
				sw(kLowerNoise, on(PARAM_NOISE));
			}
			if (edited())
				sw(kLowerCompare, comparing);
		}
		else {
			ButtonColor lineColor = !lineHeard(ln) ? ButtonColor::Red : ln == 0 ? ButtonColor::Green : ButtonColor::Yellow;
			cv.setLower(L_LINE, lineColor, Led::Full);
			for (int k = 0; k < 3; k++)
				cv.setLower(L_DCO + k, k == kd ? lineColor : ButtonColor::Amber, k == kd ? Led::Full : Led::Dim);
		}
		sw(L_VIBRATO, vibratoActs());
		sw(L_PORTA, on(PARAM_PORTAMENTO_ON));
		sw(L_SOLO, one);
		sw(L_LATCH, latch);
		// Sounds: the eight shown are those Shift would call. Repeat held: the
		// eight rates of the roll.
		int first = c.shift ? push::kSceneButtons : 0;
		for (int i = 0; i < push::kSceneButtons; i++) {
			int n = i + first;
			if (repeatHeld)
				cv.setScene(i, i == rollRate ? ButtonColor::Green : ButtonColor::Amber, i == rollRate ? Led::Full : Led::Dim);
			else if (n >= soundCount())
				cv.setScene(i, ButtonColor::Off, Led::Off);
			else
				cv.setScene(i, n == sound ? ButtonColor::Green : ButtonColor::Amber, n == sound ? Led::Full : Led::Dim);
		}
		machine::drawHeld(cv, push::Button::Shift, c.shift);
		machine::drawHeld(cv, push::Button::OctaveDown, octave < 0);
		machine::drawHeld(cv, push::Button::OctaveUp, octave > 0);
		machine::drawHeld(cv, push::Button::Repeat, roll);
		cv.setButton(push::Button::Undo, undo.armed ? Led::Dim : Led::Off);
		genKeys.draw(cv, c.shift);  // (lot 0812D repliques)

		char buf[48], name[24];
		cv.setBlock(0, 0, "CZ-101");
		label(name, sizeof(name));
		std::snprintf(buf, sizeof(buf), "%s%s", name, latch ? " latch" : "");
		cv.setBlock(0, 1, buf);
		// The envelope chosen, with its two points: what the ENV pages show.
		int sustain = clampi(whole(sustainParam(ln, kd)), 0, kSteps), end = clampi(whole(endParam(ln, kd)), 1, kSteps);
		if (sustain > 0)
			std::snprintf(buf, sizeof(buf), "L%d %s sus%d end%d", ln + 1, kKindNames[kd], sustain, end);
		else
			std::snprintf(buf, sizeof(buf), "L%d %s sus- end%d", ln + 1, kKindNames[kd], end);
		cv.setBlock(0, 2, buf);
		if (roll)
			std::snprintf(buf, sizeof(buf), "oct%+d roll %s", octave, core::kRepeatRateNames[rollRate & 7]);
		else if (one && sounding >= 0)
			std::snprintf(buf, sizeof(buf), "solo %s%d oct%+d", theory::noteName(sounding), sounding / 12 - 1, octave);
		else if (one)
			std::snprintf(buf, sizeof(buf), "%s oct%+d solo", kLineNames[ls], octave);
		else
			std::snprintf(buf, sizeof(buf), "%s oct%+d %d/%d", kLineNames[ls], octave, gatedNotes(), twoLines() ? kSlots / 2 : kSlots);
		buf[push::kDisplayBlockWidth - 1] = 0;
		cv.setBlock(0, 3, buf);
		// The values are those of the display of the machine; in brackets, a step
		// the envelope does not reach (after its end point; the end point itself
		// has level 0).
		static const int8_t kOf[push::kEncoders][3] = {{-1, 0, 0}, {ENV_DCW, 0, 1}, {ENV_DCW, 1, 0}, {ENV_DCW, 1, 1},
			{ENV_DCA, 0, 0}, {ENV_DCA, 1, 0}, {ENV_DCA, 1, 1}, {ENV_DCA, 2, 0}};
		for (int i = 0; i < push::kEncoders; i++) {
			int v = whole(encoderParam(i, ln));
			cv.setColumn(1, i, kEncoderLabels[i]);
			if (i == 0)
				std::snprintf(buf, sizeof(buf), "%s", kWaveNames[clampi(v, 1, kWaveMax)]);
			else
				std::snprintf(buf, sizeof(buf), stepUsed(ln, kOf[i][0], kOf[i][1], kOf[i][2] != 0) ? "%d" : "(%d)", v);
			cv.setColumn(2, i, buf);
		}
		guide.apply(cv, c.shift, [&](core::Legend& l, bool shiftLayer) { legend(l, shiftLayer); });
	}

	/// The names of the buttons (Select held, Shift held: core/Guide.hpp).
	void legend(core::Legend& l, bool shiftLayer) const {
		using namespace cz101;
		char text[16];
		int first = shiftLayer ? push::kSceneButtons : 0;
		for (int i = 0; i < push::kSceneButtons; i++) {
			int n = i + first;
			if (repeatHeld) {
				l.setScene(i, "ROLL", core::kRepeatRateNames[i]);
				continue;
			}
			if (n >= soundCount())
				continue;
			if (n < factoryCount())
				soundName(n, text, sizeof(text));
			else  // a place of the memory: the machine gives it a number, no name
				soundId(n, text, sizeof(text));
			l.setScene(i, text, n == sound ? "on" : "");
		}
		// Buttons 5 to 8 are the same on both layers.
		if (shiftLayer) {
			l.setLower(kLowerLineSelect, "LINE SEL", kLineNames[lineSelect()]);
			l.setLower(kLowerRing, "RING", !twoLines() ? "-" : on(PARAM_RING) ? "on" : "off");
			l.setLower(kLowerNoise, "NOISE", !twoLines() ? "-" : on(PARAM_NOISE) ? "on" : "off");
			l.setLower(kLowerCompare, "COMPARE", comparing ? "original" : retouched() ? "edited" : "-");
			l.sceneCompact = true;
			l.setHint("SHIFT + scene = sounds 9-16  + strip = vibrato depth");
			l.setHint2("Shift+New = GEN %s  held + pad 1-5 = role  New = MUTATE", gencz::kStyleNames[genKeys.style]);
		}
		else {
			int ln = line(), kd = kind();
			l.setLower(L_LINE, "LINE", ln == 0 ? (lineHeard(0) ? "1" : "1 silent") : (lineHeard(1) ? "2" : "2 silent"));
			static const char* const kEnv[3] = {"DCO ENV", "DCW ENV", "DCA ENV"};
			for (int k = 0; k < 3; k++)
				l.setLower(L_DCO + k, kEnv[k], k == kd ? (ln == 0 ? ">L1" : ">L2") : "");
		}
		if (whole(PARAM_VIBRATO_DEPTH) == 0)
			l.setLower(L_VIBRATO, "VIBRATO", "depth 0");
		else if (!on(PARAM_VIBRATO_ON))
			l.setLower(L_VIBRATO, "VIBRATO", "off");
		else if (vibWheel < 0.995f)
			l.setLowerF(L_VIBRATO, "VIBRATO", "on %d%%", static_cast<int>(std::lround(vibWheel * 100.f)));
		else
			l.setLower(L_VIBRATO, "VIBRATO", "on");
		l.setLower(L_PORTA, "PORTA", on(PARAM_PORTAMENTO_ON) ? "on" : "off");
		l.setLower(L_SOLO, "SOLO", solo() ? "on" : "off");
		l.setLower(L_LATCH, "LATCH", latch ? "on" : "off");
	}

	void status(char* buf, size_t size) const {
		char name[24];
		label(name, sizeof(name));
		std::snprintf(buf, size, "%s  %s%s  %d notes%s%s", name, kLineNames[lineSelect()], solo() ? " solo" : "", gatedNotes(),
		              latch ? "  latch" : "", roll ? "  roll" : "");
	}
};


// --- the Device button: the pages of controls after the first one ---------------
// Plain data (core/Device.hpp): for each encoder of a page, the Rack param of
// the module it turns, a name of eight characters at most and how the value
// reads. The values of the machine are whole numbers and read as its display
// shows them (0-99, 0-9...), or by the name of their position. The first page
// is the one above.
namespace device {

using namespace core;
constexpr int kRackParams = cz101::PARAMS_TOTAL;  // the module's params are the replica's list (CZ101.cpp)
// Not one param: a rate or a level of the envelope the lower row has chosen
// (line 1 or 2; DCO, DCW or DCA), and a control of the line it has chosen,
// which the module turns into the param of that envelope or of that line
// (paramOf()). So the six envelopes of sixteen values are two pages and four
// buttons, not twelve pages.
constexpr int X_ENV = kRackParams;    // + 0-7 the rates, + 8-15 the levels
constexpr int X_LINE = X_ENV + 16;    // + 0-7: key follows, sustain and end points
constexpr int X_END = X_LINE + 8;
constexpr int xrate(int step) { return X_ENV + step; }
constexpr int xlevel(int step) { return X_ENV + 8 + step; }
constexpr int xline(int which) { return X_LINE + which; }
/// The param of a control of the envelope `kind` of line `line`, or of that
/// line. Anything else is itself.
constexpr int paramOf(int id, int line, int kind) {
	return id >= X_ENV && id < X_LINE ? cz101::PARAM_ENV + 48 * line + 16 * kind + (id - X_ENV)
	     : id >= X_LINE && id < X_END ? cz101::PARAM_LINE + 8 * line + (id - X_LINE) : id;
}

constexpr const char* kOnOff = "OFF|ON";
constexpr const char* kWave = "SAW|SQUARE|PULSE|DBL SINE|SAW-PULS|RESO 1|RESO 2|RESO 3";
constexpr const char* kSecond = "NONE|SAW|SQUARE|PULSE|DBL SINE|SAW-PULS|RESO 1|RESO 2|RESO 3";
constexpr const char* kSustain = "NONE|STEP 1|STEP 2|STEP 3|STEP 4|STEP 5|STEP 6|STEP 7|STEP 8";
constexpr const char* kEnd = "STEP 1|STEP 2|STEP 3|STEP 4|STEP 5|STEP 6|STEP 7|STEP 8";
// KEY TRANSPOSE, as the display of the panel names it: G (-5) to F# (+6).
constexpr const char* kTranspose = "G|G#|A|A#|B|C|C#|D|D#|E|F|F#";

// The envelope chosen first (its eight rates, its eight levels), then the line
// chosen (key follows, sustain and end points of its three envelopes), then
// the tone as a whole, the vibrato and the wave forms, the EFFECT section with
// the tuning and the volume, and the two velocity amounts Rack adds.
constexpr DevicePage kPages[] = {
	{"ENV RATES", {
		{xrate(0), "Rate 1", DEV_NUMBER, nullptr}, {xrate(1), "Rate 2", DEV_NUMBER, nullptr},
		{xrate(2), "Rate 3", DEV_NUMBER, nullptr}, {xrate(3), "Rate 4", DEV_NUMBER, nullptr},
		{xrate(4), "Rate 5", DEV_NUMBER, nullptr}, {xrate(5), "Rate 6", DEV_NUMBER, nullptr},
		{xrate(6), "Rate 7", DEV_NUMBER, nullptr}, {xrate(7), "Rate 8", DEV_NUMBER, nullptr}}},
	{"ENV LEVELS", {
		{xlevel(0), "Level 1", DEV_NUMBER, nullptr}, {xlevel(1), "Level 2", DEV_NUMBER, nullptr},
		{xlevel(2), "Level 3", DEV_NUMBER, nullptr}, {xlevel(3), "Level 4", DEV_NUMBER, nullptr},
		{xlevel(4), "Level 5", DEV_NUMBER, nullptr}, {xlevel(5), "Level 6", DEV_NUMBER, nullptr},
		{xlevel(6), "Level 7", DEV_NUMBER, nullptr}, {xlevel(7), "Level 8", DEV_NUMBER, nullptr}}},
	{"LINE", {
		{xline(0), "DCW KFlw", DEV_NUMBER, nullptr}, {xline(1), "DCAKFlw", DEV_NUMBER, nullptr},
		{xline(2), "DCO Sus", DEV_SWITCH, kSustain}, {xline(3), "DCO End", DEV_SWITCH, kEnd},
		{xline(4), "DCW Sus", DEV_SWITCH, kSustain}, {xline(5), "DCW End", DEV_SWITCH, kEnd},
		{xline(6), "DCA Sus", DEV_SWITCH, kSustain}, {xline(7), "DCA End", DEV_SWITCH, kEnd}}},
	{"TONE", {
		{cz101::PARAM_LINE_SELECT, "Line Sel", DEV_SWITCH, "1|2|1+2'|1+1'"}, {cz101::PARAM_OCTAVE, "Octave", DEV_SWITCH, "-1|0|+1"},
		{cz101::PARAM_DETUNE_SIGN, "Det Sign", DEV_SWITCH, "+|-"}, {cz101::PARAM_DETUNE_OCTAVE, "Det Oct", DEV_NUMBER, nullptr},
		{cz101::PARAM_DETUNE_NOTE, "Det Note", DEV_NUMBER, nullptr}, {cz101::PARAM_DETUNE_FINE, "DetFine", DEV_NUMBER, nullptr},
		{cz101::PARAM_RING, "Ring", DEV_SWITCH, kOnOff}, {cz101::PARAM_NOISE, "Noise", DEV_SWITCH, kOnOff}}},
	{"VIB+WAVE", {
		{cz101::PARAM_VIBRATO_WAVE, "Vib Wave", DEV_SWITCH, "TRIANGLE|SAW UP|SAW DOWN|SQUARE"},
		{cz101::PARAM_VIBRATO_DELAY, "VibDely", DEV_NUMBER, nullptr},
		{cz101::PARAM_VIBRATO_RATE, "Vib Rate", DEV_NUMBER, nullptr}, {cz101::PARAM_VIBRATO_DEPTH, "VibDpth", DEV_NUMBER, nullptr},
		{cz101::PARAM_WAVE + 0, "L1 Wave", DEV_SWITCH, kWave}, {cz101::PARAM_WAVE + 1, "L1Wave2", DEV_SWITCH, kSecond},
		{cz101::PARAM_WAVE + 2, "L2 Wave", DEV_SWITCH, kWave}, {cz101::PARAM_WAVE + 3, "L2Wave2", DEV_SWITCH, kSecond}}},
	{"EFFECT", {
		{cz101::PARAM_BEND_RANGE, "Bend Rng", DEV_NUMBER, nullptr}, {cz101::PARAM_PORTAMENTO_TIME, "Porta T", DEV_NUMBER, nullptr},
		{cz101::PARAM_PORTAMENTO_ON, "Porta", DEV_SWITCH, kOnOff}, {cz101::PARAM_VIBRATO_ON, "Vibrato", DEV_SWITCH, kOnOff},
		{cz101::PARAM_SOLO, "Solo", DEV_SWITCH, kOnOff}, {cz101::PARAM_TRANSPOSE, "Transp", DEV_SWITCH, kTranspose},
		{cz101::PARAM_MASTER_TUNE, "Tune", DEV_BIPOLAR, nullptr}, {cz101::PARAM_VOLUME, "Volume", DEV_DIAL, nullptr}}},
	{"VELOCITY", {
		{cz101::PARAM_VELOCITY_AMP, "Vel>Amp", DEV_DIAL, nullptr}, {cz101::PARAM_VELOCITY_WAVE, "Vel>Wave", DEV_DIAL, nullptr},
		kDeviceNone, kDeviceNone, kDeviceNone, kDeviceNone, kDeviceNone, kDeviceNone}},
};
constexpr DeviceMap kMap = {kPages, sizeof(kPages) / sizeof(kPages[0])};

}  // namespace device

}  // namespace pushcz101
