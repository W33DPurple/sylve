#pragma once
// Push DX7 — the DX7 played from the Push, notes and chords. Pure C++17, no
// Rack dependency: tests/test_dx7.cpp drives it with the host compiler.
//
// The sound is the engine of the DX7 replica ("FM 7"). Tables.hpp, Patch.hpp,
// Egs.hpp, Ops.hpp, Fm7.hpp, Params.hpp and Panel.hpp in this folder are
// copies of "Desktop\machines vcv\DX7\src\dsp\", unchanged, and must be kept in
// sync with it (see ../README.txt, `make machines-check`). presets.hpp is its
// tools/presets.hpp, unchanged too: the twelve factory voices (dsp/Params.hpp
// only sends that file to the engine one folder up). fm7::Engine runs whole:
// sixteen voices of six operators at the rate of the machine, its output
// stage, its own way of giving a voice to a key (the next one that no cable
// and no key holds; a seventeenth key is not played).
//
// One view, split like the Juno-106 (row 0 = bottom):
//   rows 7-4  chords of the mood: column = degree I..VII then I above, row =
//             flavour (plain, wide, seventh, ninth, from the bottom), voice
//             led from the previous chord (theory::buildChord / voiceLead)
//   rows 3-0  a polyphonic keyboard in the mood, laid out like Keys
//             (pad = degree col + 3 * row, roots lit)
//   velocity     of the pad, to the note: it acts on the operators whose KEY
//                VELOCITY SENSITIVITY is not 0, as on the machine
//   pressure     aftertouch (the hardest pad), added to the AFTER jack
//   lower row    operators 1-6: a press chooses the operator the OPERATOR
//                pages of the Device button edit (and the display of the
//                panel shows); Shift + press switches it on or off |
//                7 oscillator key sync | 8 latch
//   scene        the first eight sounds of the Browse list (Shift: 9-16)
//   encoders     output level of operators 1-6 (each over its button),
//                algorithm, feedback
//   touch strip  the pitch bend wheel (springs back); Shift + strip = the
//                modulation wheel (stays where it is left)
//   Octave -/+   keyboard and chords by octaves
//
// The module shows the front panel of the replica (facades/DX7Facade.hpp). A
// Rack param is a parameter of the voice, whoever turned it: `knob` holds
// them all, in the replica's own numbering (fm7::ParamId, Params.hpp). The
// buttons of the panel, its two displays, its operator select and its 32
// voices are the replica's own panel logic, fm7::Panel, run by panelPass(); the
// surface is its host (fm7::PanelHost), so a voice recalled with the buttons
// of the panel and one called from the Push go the same way, and the operator
// the lower row chooses is the one OPERATOR SELECT steps through. The keys of
// the panel play the same voices as the pads (`panelKeys`), and the panel
// draws every key that is held (`shownKeys`): those and the displays are
// atomics, the panel is drawn and clicked from the UI thread.
#include "../Machine.hpp"
#include "../TwinLevel.hpp"
#include "../../core/Device.hpp"
#include "../../core/Guide.hpp"
#include "../../core/NoteLink.hpp"
#include "Panel.hpp"
#include "presets.hpp"
#include "GenDX7.hpp"  // (lot 0812D repliques) GEN / MUTATE of the sound

#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <vector>

namespace pushdx7 {

using machine::Context;

// Every control of the replica is one Rack param of the module, with the
// replica's own id: fm7::ParamId (the six operators, the voice, the FUNCTION
// settings, then the sliders, the wheels and the buttons of the panel).
constexpr int P_COUNT = fm7::PARAMS_TOTAL;
constexpr int kOps = fm7::kOps;
/// fm7::opParam, where a constant is needed.
constexpr int opId(int op, int which) { return fm7::PARAM_OP + op * fm7::OP_PARAMS + which; }

constexpr int kEncoderParam[push::kEncoders] = {
	opId(0, fm7::OP_OUTPUT_LEVEL), opId(1, fm7::OP_OUTPUT_LEVEL), opId(2, fm7::OP_OUTPUT_LEVEL), opId(3, fm7::OP_OUTPUT_LEVEL),
	opId(4, fm7::OP_OUTPUT_LEVEL), opId(5, fm7::OP_OUTPUT_LEVEL), fm7::PARAM_ALGORITHM, fm7::PARAM_FEEDBACK,
};
constexpr int kLevelMax = 99, kAlgorithmMax = 31, kFeedbackMax = 7;
enum Lower { L_OP1, L_OP2, L_OP3, L_OP4, L_OP5, L_OP6, L_KEYSYNC, L_LATCH };
// Where the VOLUME slider is in a new module. The replica opens at 7.5, where
// one carrier is +/-5 V: a triad of a factory voice then peaks at 10 to 16 V,
// two or three times what the other machines hand to Push Core's mixer. At 5
// (7 dB less, the law of the slider is a square) it is 4 to 7 V. The slider is
// the replica's: at 7.5 the level is the replica's.
constexpr float kOpeningVolume = 0.5f;

constexpr int kKeyRows = 4;         // rows 0-3: the keyboard
constexpr int kRowDegrees = 3;      // degrees between two keyboard rows, as in Keys
constexpr int kChordNotes = theory::kMaxChordSize;
constexpr int kMaxOctave = 3;
constexpr int kSceneSounds = 2 * push::kSceneButtons;  // the scene buttons reach the first sixteen of the list
constexpr int kNameLen = 8;         // a name under a button of the display
constexpr push::PushColor kHue = push::PushColor::Green;
// The keyboard of the front panel: 61 keys from C1 (Yamaha's name; MIDI 36).
constexpr int kPanelKeys = 61;
constexpr int kPanelLowestKey = 36;
// Chord rows, from row 4 up.
constexpr theory::ChordFlavor kFlavors[4] = {
	theory::ChordFlavor::Basic, theory::ChordFlavor::Wide, theory::ChordFlavor::Seventh, theory::ChordFlavor::Ninth,
};

/// The operators of an algorithm (0-31) that are heard, the carriers: bit n is
/// operator n + 1. Read from the algorithm ROM of the engine (Tables.hpp): the
/// voice is what the memory register holds after operator 1, so an operator is
/// a carrier when it is added to that register and every later step keeps it.
inline uint8_t carriers(int algorithm) {
	fm7::AlgStep step[fm7::kOps];
	fm7::decodeAlgorithm(algorithm, step);
	uint8_t mask = 0;
	for (int i = 0; i < fm7::kOps; i++) {
		bool kept = step[i].add != 0;
		for (int j = i + 1; j < fm7::kOps; j++)
			kept = kept && step[j].hold != 0;
		if (kept)
			mask = static_cast<uint8_t>(mask | (1u << (fm7::kOps - 1 - i)));  // the ROM starts with operator 6
	}
	return mask;
}

/// The ten characters of a voice name in the eight of a display column. The
/// machine pads its names with spaces and ends many of them with a number
/// ("BRASS   1 ", "E.PIANO 1 "): cutting them at eight would make them all the
/// same. So: the spaces at both ends go and a run of spaces is one; then, as
/// long as it is too long, from the right: a space goes, a doubled consonant
/// loses one, a vowel that is not the first letter goes, and at last the
/// character before the last one ("ROLL BASS1" is "ROLLBAS1", "E.PIANO 1"
/// "E.PIANO1", "HARPSICH 1" "HARPSCH1").
inline void shortName(const char* name, char* out, size_t size) {
	char s[24];
	int n = 0;
	for (const char* p = name; *p && n < static_cast<int>(sizeof(s)) - 1; p++) {
		char c = *p >= 32 && *p < 127 ? *p : ' ';
		if (c == ' ' && (n == 0 || s[n - 1] == ' '))
			continue;
		s[n++] = c;
	}
	while (n > 0 && s[n - 1] == ' ')
		n--;
	auto cut = [&](int at) {
		for (int i = at; i + 1 < n; i++)
			s[i] = s[i + 1];
		n--;
	};
	auto vowel = [](char c) { return std::strchr("AEIOUaeiou", c) != nullptr; };
	auto consonant = [&](char c) { return ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) && !vowel(c); };
	while (n > kNameLen) {
		int at = -1;
		for (int i = n - 1; i > 0 && at < 0; i--)
			if (s[i] == ' ')
				at = i;
		for (int i = n - 1; i > 0 && at < 0; i--)
			if (s[i] == s[i - 1] && consonant(s[i]))
				at = i;
		for (int i = n - 1; i > 0 && at < 0; i--)
			if (vowel(s[i]))
				at = i;
		cut(at < 0 ? n - 2 : at);
	}
	s[n] = 0;
	std::snprintf(out, size, "%s", s);
}

/// The jacks of the module, as the replica's module reads them.
struct In {
	fm7::CvIn cv;  // V/OCT, GATE and VELOCITY: channel n plays voice n
	float wheel = 0.f, foot = 0.f, breath = 0.f, after = 0.f;  // 0..1 for 0-10 V
};

struct Out {
	float audio = 0.f;  // volts
};

/// A Chords next door (core/NoteLink.hpp) in the place of the V/OCT, GATE and
/// VELOCITY cables: its voices are the first channels, with the velocity its
/// pads were hit with. The pads of the surface take the other voices.
inline void linkToCables(const core::NoteFrame& nf, fm7::CvIn& cv) {
	cv.channels = nf.channels < 0 ? 0 : (nf.channels > core::kLinkVoices ? core::kLinkVoices : nf.channels);
	cv.velocityOn = true;
	for (int v = 0; v < cv.channels; v++) {
		cv.gate[v] = nf.gate[v];
		cv.pitch[v] = nf.pitch[v];
		cv.velocity[v] = 10.f * nf.vel[v];
	}
}

// (lot 0812B, niveaux) The level of each factory voice, tenths of dB on the
// output. A triad of pads held 3 s at velocity 100, a bass (its name) one pad
// (tools/lot0812b_niveaux.cpp): -30.9 .. -10.8 LUFS, 20 LU apart, median -21.3;
// brought to +-2 LU of it, the timbre untouched.
constexpr twinlevel::Entry kSoundLevels[] = {
	{"ROLLBAS1", 76}, {"ROLLBAS2", 45}, {"ROLLBAS3", 24}, {"SUB SINE", -11}, {"HOLOWLOG", 74}, {"CRICKET", -84}, {"SAW LEAD", -42},
};

struct Surface : fm7::PanelHost {
	fm7::Engine engine;
	float knob[P_COUNT];
	float sampleRate = 48000.f;

	// The voice heard is the params; this is the rest of the instrument.
	fm7::Bank bank;                    // the internal memory: 32 voices
	char name[11] = "INIT VOICE";      // of the voice heard
	std::vector<fm7::Preset> factory;  // the replica's own voices, read once here
	fm7::Panel panel;                  // buttons, displays and the operator selected
	int sound = -1;                    // the sound of the list called last, -1 = none
	twinlevel::Trim level;             // (lot 0812B) the level of that factory voice (kSoundLevels)

	// What the engine was last given: the voice, and the values it was made from.
	fm7::Patch current;
	float applied[fm7::PARAM_VOLUME];

	// What each pad plays while it is down (MIDI notes, -1 = nothing).
	int8_t padNotes[push::kPadCount][kChordNotes];
	bool padDown[push::kPadCount] = {};
	uint8_t padPressure[push::kPadCount] = {};
	uint8_t refs[128] = {};       // pads, keys of the panel (or the latch) holding each note
	bool latchedNote[128] = {};   // kept by the latch
	bool latch = false;
	theory::Chord lastChord;      // for the voice leading
	int litRow = -1, litCol = -1; // the chord pad played last
	int octave = 0;
	float bend = 0.f;             // the strip, added to the wheel of the panel
	float channelPressure = 0.f;  // 0..1, when the device sends one pressure for all the pads
	bool stripTouched = false, stripWheel = false;
	float stripRest;
	int cvChannels = 0;           // voices a cable (or a Chords next door) holds

	// The front panel (UI thread on the other side).
	std::atomic<uint64_t> panelKeys{0};    // keys held with the mouse, bit 0 = the lowest C
	std::atomic<int> panelVelocity{fm7::Engine::kDefaultVelocity};
	std::atomic<uint64_t> shownKeys{0};    // keys held, pads and mouse together
	std::atomic<char> lcd[2][16];          // the two lines of the display
	std::atomic<int> ledNumber{1};         // the two red digits
	std::atomic<float> bendShown{0.f};     // where the pitch wheel is, strip included
	uint64_t panelDown = 0;                // the keys of the panel as the engine has them
	bool panelMoved = false;               // the panel logic changed a param in this pass

	// What Select and Shift show, and the two-second messages (core/Guide.hpp).
	core::Guide guide;

	// One level of undo: everything a sound called, VOICE INIT, STORE or a file
	// loaded replaces (the voice with its retouches, its name, the place it came
	// from and the 32 voices of the memory). A second Undo redoes.
	struct Undo {
		uint32_t serial = 0;  // one more each time something is kept (Instrument::undoStamp)
		bool armed = false, undone = false;
		float knob[fm7::VOICE_PARAMS] = {};
		char name[11] = {};
		int sound = -1, voice = 0;
		fm7::Bank bank;
		char what[32] = {};
	} undo;

	Surface() {
		factory = fm7::factoryPresets();
		// A blank instrument: the INIT VOICE and the FUNCTION settings as the
		// replica opens (the defaults of its params), the volume apart.
		for (float& k : knob)
			k = 0.f;
		fm7::patchToValues(fm7::Patch(), knob);
		knob[fm7::PARAM_MASTER_TUNE] = 128.f;
		knob[fm7::PARAM_BEND_RANGE] = 2.f;
		knob[fm7::PARAM_VOLUME] = kOpeningVolume;
		std::memcpy(applied, knob, sizeof(applied));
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

	// --- the voice ----------------------------------------------------------------
	int algorithm() const { return fm7::clampi(static_cast<int>(std::lround(knob[fm7::PARAM_ALGORITHM])), 0, kAlgorithmMax); }
	bool opOn(int op) const { return knob[opId(op, fm7::OP_ON)] >= 0.5f; }
	bool keySync() const { return knob[fm7::PARAM_OSC_SYNC] >= 0.5f; }
	/// "car", "mod" or "off": what operator `op` is in the algorithm chosen.
	const char* role(int op) const { return !opOn(op) ? "off" : (carriers(algorithm()) >> op) & 1 ? "car" : "mod"; }
	/// The frequency of an operator as its two knobs give it: "x3.51" of the
	/// note, or "38.02Hz" in fixed mode (what the display of the panel shows).
	void frequencyText(int op, char* buf, size_t size) const {
		int coarse = static_cast<int>(std::lround(knob[opId(op, fm7::OP_COARSE)]));
		int fine = static_cast<int>(std::lround(knob[opId(op, fm7::OP_FINE)]));
		if (knob[opId(op, fm7::OP_MODE)] >= 0.5f)
			std::snprintf(buf, size, "%.4gHz", std::pow(10.0, (coarse & 3) + fine / 100.0));
		else
			std::snprintf(buf, size, "x%.2f", (coarse == 0 ? 0.5 : coarse) * (1.0 + fine / 100.0));
	}

	/// A voice into the params: its 151 values and its name.
	void applyPatch(const fm7::Patch& p) {
		fm7::patchToValues(p, knob);
		std::memcpy(name, p.name, sizeof(name));
		name[10] = 0;
	}
	/// The voice heard, as the params hold it.
	fm7::Patch readPatch() const {
		fm7::Patch p;
		fm7::valuesToPatch(knob, p);
		std::memcpy(p.name, name, sizeof(name));
		return p;
	}
	/// As the replica's module compares two voices (Fm7.cpp): the name apart.
	static bool samePatch(const fm7::Patch& a, const fm7::Patch& b) {
		uint8_t x[fm7::kVoiceBytes], y[fm7::kVoiceBytes];
		fm7::toVoiceBytes(a, x);
		fm7::toVoiceBytes(b, y);
		if (std::memcmp(x, y, 145) != 0)
			return false;
		for (int i = 0; i < kOps; i++)
			if (a.op[i].on != b.op[i].on)
				return false;
		return true;
	}
	/// The params into the engine, when one of them moved: the voice (only when
	/// it is another one, as the replica's module does) and the FUNCTION settings.
	void applyPanel() {
		fm7::monoPortaFromValues(knob, engine.core.fn);  // (lot 0812D repliques) after `applied`'s ids
		if (std::memcmp(knob, applied, sizeof(applied)) == 0)
			return;
		std::memcpy(applied, knob, sizeof(applied));
		fm7::Patch p = current;
		fm7::valuesToPatch(knob, p);
		if (!samePatch(p, current)) {
			current = p;
			engine.setPatch(p);
		}
		fm7::valuesToFunction(knob, engine.core.fn);
	}

	// --- the sounds: the factory voices, then the 32 of the internal memory ----------
	int factoryCount() const { return static_cast<int>(factory.size()); }
	int soundCount() const { return factoryCount() + fm7::kBankVoices; }
	/// The place of a sound as the list writes it: "F3" a factory voice, "INT12"
	/// a voice of the internal memory (the number on the two red digits).
	void soundId(int n, char* buf, size_t size) const {
		if (n < factoryCount())
			std::snprintf(buf, size, "F%d", n + 1);
		else
			std::snprintf(buf, size, "INT%d", n - factoryCount() + 1);
	}
	/// Its name as the machine writes it, ten characters.
	void soundFullName(int n, char* full) const {
		full[0] = 0;
		if (n >= 0 && n < factoryCount())
			std::snprintf(full, 11, "%s", factory[n].patch.name);
		else if (n >= factoryCount() && n < soundCount())
			bank.name(n - factoryCount(), full);
	}
	/// Its name, in the eight characters of a column.
	void soundName(int n, char* buf, size_t size) const {
		char full[11];
		soundFullName(n, full);
		shortName(full, buf, size);
	}
	/// A name of the machine without the spaces it is padded with.
	static void plainName(const char* name, char* buf, size_t size) {
		int n = static_cast<int>(std::strlen(name));
		while (n > 0 && name[n - 1] == ' ')
			n--;
		std::snprintf(buf, size, "%.*s", n, name);
	}
	/// What the eight sounds of a page of the list are.
	void pageName(int page, char* buf, size_t size) const {
		int first = page * push::kRowButtons, last = first + push::kRowButtons - 1, f = factoryCount();
		if (last >= soundCount())
			last = soundCount() - 1;
		if (last < f)
			std::snprintf(buf, size, "factory %d-%d", first + 1, last + 1);
		else if (first >= f)
			std::snprintf(buf, size, "internal %d-%d", first - f + 1, last - f + 1);
		else
			std::snprintf(buf, size, "F%d-%d + INT1-%d", first + 1, f, last - f + 1);
	}

	/// What is about to be replaced, for Undo.
	void keep(const char* fmt, ...) {
		std::memcpy(undo.knob, knob, sizeof(undo.knob));
		std::memcpy(undo.name, name, sizeof(undo.name));
		undo.sound = sound;
		undo.voice = panel.voice;
		undo.bank = bank;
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
		k.styles = gendx7::ST_COUNT;
		return k;
	}();
	float anchorKnob[fm7::VOICE_PARAMS] = {};
	bool anchorSet = false;
	void genName(const char* what) {
		std::snprintf(name, sizeof(name), "%-10.10s", what);
		sound = -1;
	}
	void genSoundNow() {
		keep("GEN %s", gendx7::kStyleNames[genKeys.style]);
		sgen::Dice d(genKeys.nextSeed());
		gendx7::genVoice(genKeys.style, d, knob);
		char n[12];
		std::snprintf(n, sizeof(n), "GEN %s", gendx7::kStyleNames[genKeys.style]);
		genName(n);
		std::memcpy(anchorKnob, knob, sizeof(anchorKnob));
		anchorSet = true;
		guide.say("GEN %s", gendx7::kStyleNames[genKeys.style]);
	}
	void mutateSoundNow() {
		if (!anchorSet) {
			std::memcpy(anchorKnob, knob, sizeof(anchorKnob));
			anchorSet = true;
		}
		keep("MUTATE");
		std::memcpy(knob, anchorKnob, sizeof(anchorKnob));
		sgen::Dice d(genKeys.nextSeed());
		gendx7::mutateVoice(genKeys.style, d, knob);
		sound = -1;
		guide.say("MUTATE %s  Del+New=back", gendx7::kStyleNames[genKeys.style]);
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
	bool genChanged = false;  // the module writes the params back (DX7.cpp)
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
	void genTick(int64_t tick) { genAct(genKeys.land(tick)); }

	void undoPress() {
		if (genKeys.bar.cancel()) {  // (lot 0812D repliques) what waits for the bar
			guide.say("GEN / MUTATE cancelled");
			return;
		}
		if (!undo.armed) {
			guide.say("UNDO: nothing to undo");
			return;
		}
		for (int i = 0; i < fm7::VOICE_PARAMS; i++)
			std::swap(knob[i], undo.knob[i]);
		for (size_t i = 0; i < sizeof(name); i++)
			std::swap(name[i], undo.name[i]);
		std::swap(sound, undo.sound);
		std::swap(panel.voice, undo.voice);
		std::swap(bank, undo.bank);
		undo.undone = !undo.undone;
		guide.say("%s: %s", undo.undone ? "UNDO" : "REDO", undo.what);
	}

	/// A sound of the list onto the panel: the 151 values of the voice and its
	/// name. The volume, the FUNCTION settings and the memory do not move, as
	/// when a voice is recalled on the machine. Undo brings the voice it
	/// replaces back, retouches included.
	void callSound(int n) {
		if (n < 0 || n >= soundCount())
			return;
		char full[11], was[11], now[11];
		plainName(name, was, sizeof(was));
		soundFullName(n, full);
		plainName(full, now, sizeof(now));
		keep("%s over %s", now, was);
		fm7::Patch p;
		if (n < factoryCount())
			p = factory[n].patch;
		else {
			// A voice of the memory: the two red digits show its number.
			panel.voice = n - factoryCount();
			bank.get(panel.voice, p);
		}
		applyPatch(p);
		sound = n;
	}
	/// The INIT VOICE (the VOICE INIT function of the panel, or the menu).
	void callInit() {
		keep("VOICE INIT");
		applyPatch(fm7::Patch());
		sound = -1;
	}
	/// A file of 32 voices: the memory is replaced and its first voice is
	/// recalled, the panel in PLAY mode (as the replica's module does).
	void loadBank(const fm7::Bank& b) {
		keep("32 voices loaded");
		bank = b;
		panel.voice = 0;
		panel.mode = fm7::Panel::PLAY;
		fm7::Patch p;
		bank.get(0, p);
		applyPatch(p);
		sound = factoryCount();
	}
	/// A file of one voice: onto the panel, the memory is left alone.
	void loadVoiceFile(const fm7::Patch& p) {
		keep("voice loaded");
		applyPatch(p);
		sound = -1;
	}

	// --- what the panel logic asks its host (fm7::PanelHost) -------------------------
	float get(int param) override { return param >= 0 && param < P_COUNT ? knob[param] : 0.f; }
	void set(int param, float value) override {
		if (param < 0 || param >= P_COUNT)
			return;
		knob[param] = value;
		panelMoved = true;
	}
	void loadVoice(int n) override {
		callSound(factoryCount() + n);
		panelMoved = true;
	}
	void storeVoice(int n) override {
		keep("INT%d stored", n + 1);
		bank.set(n, readPatch());
		sound = factoryCount() + n;
	}
	void initVoice() override {
		callInit();
		panelMoved = true;
	}
	const char* voiceName() override { return name; }

	// --- notes --------------------------------------------------------------------
	void noteOn(int note, int velocity) {
		if (note < 0 || note > 127)
			return;
		if (latchedNote[note]) {  // struck again under the latch: it is the pad's now
			latchedNote[note] = false;
			refs[note]--;
		}
		// A key that sounds already is struck again: FM voices die away, and the
		// new stroke has its own velocity.
		if (refs[note] > 0)
			engine.keyUp(note);
		refs[note]++;
		engine.keyDown(note, velocity < 1 ? 1 : (velocity > 127 ? 127 : velocity), cvChannels);
	}
	void noteOff(int note) {
		if (note < 0 || note > 127 || refs[note] == 0)
			return;
		if (--refs[note] == 0)
			engine.keyUp(note);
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
	int gatedVoices() const {
		int n = 0;
		for (const fm7::Core::Voice& v : engine.core.voice)
			n += v.gate ? 1 : 0;
		return n;
	}
	/// Aftertouch, 0..1: the pad pressed hardest.
	float pressure() const {
		int most = 0;
		for (int i = 0; i < push::kPadCount; i++)
			if (padDown[i] && padPressure[i] > most)
				most = padPressure[i];
		float p = static_cast<float>(most) / 127.f;
		return p > channelPressure ? p : channelPressure;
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
			int pitch = theory::degreePitch(*c.scale, c.root, col + kRowDegrees * row, octave - 1);
			notes[0] = static_cast<int8_t>(pitch + 60 < 0 ? -1 : (pitch + 60 > 127 ? -1 : pitch + 60));
		}
		else {
			theory::Chord chord = theory::buildChord(*c.scale, c.root, col, kFlavors[row - kKeyRows], octave);
			chord = theory::voiceLead(lastChord, chord);
			lastChord = chord;
			litRow = row;
			litCol = col;
			for (int i = 0; i < chord.size && i < kChordNotes; i++) {
				int note = chord.pitches[i] + 60;
				notes[i] = static_cast<int8_t>(note < 0 || note > 127 ? -1 : note);
			}
		}
		padDown[index] = true;
		padPressure[index] = 0;
		for (int i = 0; i < kChordNotes; i++)
			noteOn(notes[i], velocity);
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
					bend = 0.f;  // the pitch wheel springs back, the modulation wheel stays
				else if (stripWheel && !wheelActs())
					guide.say("WHEEL: set it on page WHEEL+FOOT");
				break;
			case T::Strip:
				if (stripWheel)  // Shift + strip: the modulation wheel, from the bottom up
					knob[fm7::PARAM_WHEEL] = e.strip < 0.f ? 0.f : (e.strip > 1.f ? 1.f : e.strip);
				else  // the pitch wheel, around the rest position of the strip
					bend = e.strip < stripRest ? (e.strip - stripRest) / stripRest : (e.strip - stripRest) / (1.f - stripRest);
				break;
			case T::LowerButton:
				if (e.down)
					lowerDown(e.index, c.shift);
				break;
			case T::SceneButton:
				if (e.down)
					callScene(e.index + (c.shift ? push::kSceneButtons : 0));
				break;
			case T::Encoder: {
				int i = static_cast<int>(e.encoder);
				if (i >= push::kEncoders)
					break;
				int v = static_cast<int>(std::lround(knob[kEncoderParam[i]]));
				if (i < kOps) {
					// A level, 0.75 dB a step: a fast turn counts more (the delta is
					// accelerated), Shift goes one step at a time.
					v += c.shift ? (e.delta > 0 ? 1 : e.delta < 0 ? -1 : 0) : e.delta;
					v = fm7::clampi(v, 0, kLevelMax);
				}
				else  // the algorithm, the feedback: a choice, one position per turn event
					v = machine::nudgeStepped(v, e.delta, 0, i == kOps ? kAlgorithmMax : kFeedbackMax);
				knob[kEncoderParam[i]] = static_cast<float>(v);
				break;
			}
			case T::Button: {
				sgen::Act a;
				if (genKeys.button(e.button, e.down, c.shift, c.running, a)) {  // (lot 0812D) New
					genAct(a);
					break;
				}
				if (e.button == push::Button::OctaveDown && e.down)
					octave = octave > -kMaxOctave ? octave - 1 : octave;
				else if (e.button == push::Button::OctaveUp && e.down)
					octave = octave < kMaxOctave ? octave + 1 : octave;
				else if (e.button == push::Button::Undo && e.down)
					undoPress();
				break;
			}
			default:
				break;
		}
	}

	/// The modulation wheel does something: FUNCTION gives it a range and sends
	/// it somewhere (both are 0 on a machine that was just switched on).
	bool wheelActs() const {
		return knob[fm7::PARAM_SOURCE_RANGE + fm7::SRC_WHEEL] >= 0.5f
		    && (knob[fm7::PARAM_SOURCE_PITCH + fm7::SRC_WHEEL] >= 0.5f || knob[fm7::PARAM_SOURCE_AMP + fm7::SRC_WHEEL] >= 0.5f
		        || knob[fm7::PARAM_SOURCE_BIAS + fm7::SRC_WHEEL] >= 0.5f);
	}

	void lowerDown(int index, bool shift) {
		auto flip = [&](int id) { knob[id] = knob[id] >= 0.5f ? 0.f : 1.f; };
		if (index < kOps) {
			if (shift)
				flip(opId(index, fm7::OP_ON));
			else
				panel.op = index;  // what OPERATOR SELECT steps through on the panel
		}
		else if (index == L_KEYSYNC)
			flip(fm7::PARAM_OSC_SYNC);
		else if (index == L_LATCH) {
			latch = !latch;
			if (!latch)
				releaseLatched();
		}
	}

	/// A scene button: one of the first sixteen sounds of the list.
	void callScene(int n) {
		if (n >= 0 && n < kSceneSounds)
			callSound(n);
	}

	// --- front panel ------------------------------------------------------------
	/// The machine's front panel, read about a hundred times a second (its
	/// messages stay 150 passes): `buttons` are its B_COUNT buttons, `data` the
	/// DATA ENTRY slider. Returns true when the pass changed the params (NO or
	/// YES, the slider, a voice recalled or initialised): the module then moves
	/// them.
	bool panelPass(const bool* buttons, float data) {
		panelMoved = false;
		panel.update(buttons, data, *this);
		for (int l = 0; l < 2; l++)
			for (int i = 0; i < 16; i++)
				lcd[l][i].store(panel.lcd[l][i], std::memory_order_relaxed);
		ledNumber.store(panel.voice + 1, std::memory_order_relaxed);
		uint64_t shown = panelDown;
		for (int i = 0; i < kPanelKeys; i++)
			if (refs[kPanelLowestKey + i] > 0)
				shown |= uint64_t(1) << i;
		shownKeys.store(shown, std::memory_order_relaxed);
		bendShown.store(fm7::clampf(knob[fm7::PARAM_BEND] + bend, -1.f, 1.f), std::memory_order_relaxed);
		return panelMoved;
	}

	/// The keys of the panel play the voices of the pads.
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
				noteOn(kPanelLowestKey + i, panelVelocity.load(std::memory_order_relaxed));
			else
				noteOff(kPanelLowestKey + i);
		}
		panelDown = want;
	}

	/// The keys of the panel let go (a reset of the module).
	void releasePanelKeys() { panelKeys.store(0, std::memory_order_relaxed); }

	/// The Push went to another instrument: the pads are released, what the
	/// latch keeps stays.
	void releaseAll() {
		for (int row = 0; row < push::kPadRows; row++)
			for (int col = 0; col < push::kPadCols; col++)
				padRelease(row, col);
		bend = 0.f;
		channelPressure = 0.f;
		stripTouched = stripWheel = false;
		genKeys.release();
		guide.release();
	}

	/// The instrument as a new module has it: the memory blank, the panel as it
	/// opens, every key let go. The params are the module's to reset.
	void reset() {
		releaseAll();
		releaseLatched();
		releasePanelKeys();
		bank.clear();
		std::snprintf(name, sizeof(name), "INIT VOICE");
		panel = fm7::Panel();
		sound = -1;
		undo.armed = false;
	}

	// --- audio --------------------------------------------------------------------
	Out process(const In& in, const Context& ctx, bool voiceOn = true) {
		Out out;
		genAct(genKeys.stopped(ctx.running));  // (lot 0812D) the clock stopped: what waits, now
		guide.advance(1.f / sampleRate);
		cvChannels = in.cv.channels;
		readPanelKeys();
		applyPanel();
		if (!voiceOn)
			return out;
		// As the replica's module hands its controls over (Fm7.cpp).
		fm7::Controls c;
		c.volume = knob[fm7::PARAM_VOLUME];
		c.bend = fm7::clampf(knob[fm7::PARAM_BEND] + bend, -1.f, 1.f);  // the strip moves the wheel from where the panel holds it
		c.source[fm7::SRC_WHEEL] = fm7::clampf(knob[fm7::PARAM_WHEEL] + in.wheel, 0.f, 1.f);
		c.source[fm7::SRC_FOOT] = fm7::clampf(in.foot, 0.f, 1.f);
		c.source[fm7::SRC_BREATH] = fm7::clampf(in.breath, 0.f, 1.f);
		c.source[fm7::SRC_AFTER] = fm7::clampf(in.after + pressure(), 0.f, 1.f);
		out.audio = engine.process(c, in.cv) * level.step(sound, kSoundLevels, [this](int n, char* buf, size_t size) {
			if (n < 0 || n >= factoryCount())
				return false;
			soundName(n, buf, size);
			return true;
		});  // (lot 0812B)
		return out;
	}

	// --- Push view ----------------------------------------------------------------
	void render(core::Canvas& cv, const Context& c) const {
		using push::PushColor;
		using push::Led;
		using push::ButtonColor;
		for (int row = 0; row < kKeyRows; row++)
			for (int col = 0; col < push::kPadCols; col++) {
				int degree = theory::floorMod(col + kRowDegrees * row, c.scale->size);
				int note = theory::degreePitch(*c.scale, c.root, col + kRowDegrees * row, octave - 1) + 60;
				bool on = note >= 0 && note <= 127 && refs[note] > 0;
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

		// The operators: green = a carrier (heard), yellow = a modulator, red =
		// switched off; the bright one is the operator the OPERATOR pages edit.
		uint8_t heard = carriers(algorithm());
		for (int i = 0; i < kOps; i++)
			cv.setLower(i, !opOn(i) ? ButtonColor::Red : (heard >> i) & 1 ? ButtonColor::Green : ButtonColor::Yellow,
			            i == panel.op ? Led::Full : Led::Dim);
		auto sw = [&](int i, bool on) { cv.setLower(i, on ? ButtonColor::Green : ButtonColor::Amber, on ? Led::Full : Led::Dim); };
		sw(L_KEYSYNC, keySync());
		sw(L_LATCH, latch);
		// Sounds: the eight shown are those Shift would call.
		int first = c.shift ? push::kSceneButtons : 0;
		for (int i = 0; i < push::kSceneButtons; i++) {
			int n = i + first;
			if (n >= soundCount())
				cv.setScene(i, ButtonColor::Off, Led::Off);
			else
				cv.setScene(i, n == sound ? ButtonColor::Green : ButtonColor::Amber, n == sound ? Led::Full : Led::Dim);
		}
		machine::drawHeld(cv, push::Button::Shift, c.shift);
		machine::drawHeld(cv, push::Button::OctaveDown, octave < 0);
		machine::drawHeld(cv, push::Button::OctaveUp, octave > 0);
		cv.setButton(push::Button::Undo, undo.armed ? Led::Dim : Led::Off);
		genKeys.draw(cv, c.shift);  // (lot 0812D repliques)

		char buf[40], freq[16], voice[11];
		cv.setBlock(0, 0, "DX7");
		plainName(name, voice, sizeof(voice));
		std::snprintf(buf, sizeof(buf), "%s%s", voice, latch ? " latch" : "");
		cv.setBlock(0, 1, buf);
		// The operator chosen: what it is in the algorithm, and its frequency.
		frequencyText(panel.op, freq, sizeof(freq));
		std::snprintf(buf, sizeof(buf), "OP%d %s %s", panel.op + 1, role(panel.op), freq);
		cv.setBlock(0, 2, buf);
		std::snprintf(buf, sizeof(buf), "oct %+d  %d voices", octave, gatedVoices());
		cv.setBlock(0, 3, buf);
		for (int i = 0; i < push::kEncoders; i++) {
			int v = static_cast<int>(std::lround(knob[kEncoderParam[i]]));
			if (i < kOps)
				std::snprintf(buf, sizeof(buf), "OP%d %s", i + 1, role(i));
			else
				std::snprintf(buf, sizeof(buf), "%s", i == kOps ? "Algo" : "Fdback");
			cv.setColumn(1, i, buf);
			std::snprintf(buf, sizeof(buf), "%d", i == kOps ? v + 1 : v);  // the algorithms are numbered from 1
			cv.setColumn(2, i, buf);
		}
		guide.apply(cv, c.shift, [&](core::Legend& l, bool shiftLayer) { legend(l, shiftLayer); });
	}

	/// The names of the buttons (Select held, Shift held: core/Guide.hpp).
	void legend(core::Legend& l, bool shiftLayer) const {
		char text[16], value[16];
		int first = shiftLayer ? push::kSceneButtons : 0;
		for (int i = 0; i < push::kSceneButtons; i++) {
			int n = i + first;
			if (n >= soundCount())
				continue;
			soundName(n, text, sizeof(text));
			if (!text[0])  // a voice with a blank name: its place
				soundId(n, text, sizeof(text));
			l.setScene(i, text, n == sound ? "on" : "");
		}
		l.setLower(L_KEYSYNC, "KEY SYNC", keySync() ? "on" : "off");
		l.setLower(L_LATCH, "LATCH", latch ? "on" : "off");
		if (shiftLayer) {
			for (int i = 0; i < kOps; i++) {
				std::snprintf(text, sizeof(text), "OP%d ON", i + 1);
				l.setLower(i, text, opOn(i) ? "on" : "off");
			}
			l.sceneCompact = true;
			l.setHint("SHIFT + scene = sounds 9-16  + OP button = on/off  + strip = wheel");
			l.setHint2("Shift+New = GEN %s  held + pad 1-5 = role  New = MUTATE", gendx7::kStyleNames[genKeys.style]);
			return;
		}
		static const char* const kRoles[3] = {"off", "carrier", "modul."};
		uint8_t heard = carriers(algorithm());
		for (int i = 0; i < kOps; i++) {
			std::snprintf(text, sizeof(text), "OP%d", i + 1);
			std::snprintf(value, sizeof(value), "%s%s", i == panel.op ? ">" : "", kRoles[!opOn(i) ? 0 : (heard >> i) & 1 ? 1 : 2]);
			l.setLower(i, text, value);
		}
	}

	void status(char* buf, size_t size) const {
		char voice[11];
		plainName(name, voice, sizeof(voice));
		std::snprintf(buf, size, "%s  %d voices%s", voice, gatedVoices(), latch ? "  latch" : "");
	}
};


// --- the Device button: the pages of controls after the first one ---------------
// Plain data (core/Device.hpp): for each encoder of a page, the Rack param of
// the module it turns, a name of eight characters at most and how the value
// reads. The values of the machine are whole numbers and read as such (0-99,
// 0-7...), or by the name of their position. The first page is the one above.
namespace device {

using namespace core;
constexpr int kRackParams = fm7::PARAMS_TOTAL;  // the module's params are the replica's list (DX7.cpp)
// Not one param: a control of the operator the lower row has chosen, which the
// module turns into the param of that operator (paramOf()). So an operator is
// three pages whatever their number, and the six are a button away.
constexpr int X_OP = kRackParams;  // + fm7::OpParam
constexpr int X_END = X_OP + fm7::OP_PARAMS;
constexpr int xop(int which) { return X_OP + which; }
/// The param of a control of the chosen operator `op`. Anything else is itself.
constexpr int paramOf(int id, int op) { return id >= X_OP && id < X_END ? opId(op, id - X_OP) : id; }

constexpr const char* kOnOff = "OFF|ON";
constexpr const char* kDetune = "-7|-6|-5|-4|-3|-2|-1|0|+1|+2|+3|+4|+5|+6|+7";
constexpr const char* kCurve = "-LIN|-EXP|+EXP|+LIN";
constexpr const char* kLfoWave = "TRIANGLE|SAW DOWN|SAW UP|SQUARE|SINE|S/HOLD";
constexpr const char* kAlgorithm = "1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|16|17|18|19|20|21|22|23|24|25|26|27|28|29|30|31|32";
// KEY TRANSPOSE, in semitones around its centre (the machine names the key
// that middle C becomes).
constexpr const char* kTranspose =
	"-24|-23|-22|-21|-20|-19|-18|-17|-16|-15|-14|-13|-12|-11|-10|-9|-8|-7|-6|-5|-4|-3|-2|-1|0"
	"|+1|+2|+3|+4|+5|+6|+7|+8|+9|+10|+11|+12|+13|+14|+15|+16|+17|+18|+19|+20|+21|+22|+23|+24";
// The break point of the keyboard scaling, as the display of the panel names
// it: A-1 (0) to C8 (99); 39 is C3, the C in the middle.
constexpr const char* kBreakPoint =
	"A-1|A#-1|B-1|C0|C#0|D0|D#0|E0|F0|F#0|G0|G#0|A0|A#0|B0|C1|C#1|D1|D#1|E1|F1|F#1|G1|G#1|A1|A#1|B1"
	"|C2|C#2|D2|D#2|E2|F2|F#2|G2|G#2|A2|A#2|B2|C3|C#3|D3|D#3|E3|F3|F#3|G3|G#3|A3|A#3|B3"
	"|C4|C#4|D4|D#4|E4|F4|F#4|G4|G#4|A4|A#4|B4|C5|C#5|D5|D#5|E5|F5|F#5|G5|G#5|A5|A#5|B5"
	"|C6|C#6|D6|D#6|E6|F6|F#6|G6|G#6|A6|A#6|B6|C7|C#7|D7|D#7|E7|F7|F#7|G7|G#7|A7|A#7|B7|C8";

// The chosen operator first (its level, its frequency and the four rates of
// its envelope on one page; the levels of the envelope, its sensitivities and
// its switches; its keyboard scaling), then the voice: LFO, pitch envelope,
// what is common to the six operators, and the FUNCTION settings.
constexpr DevicePage kPages[] = {
	{"OPERATOR", {
		{xop(fm7::OP_OUTPUT_LEVEL), "Level", DEV_NUMBER, nullptr}, {xop(fm7::OP_COARSE), "Coarse", DEV_NUMBER, nullptr},
		{xop(fm7::OP_FINE), "Fine", DEV_NUMBER, nullptr}, {xop(fm7::OP_DETUNE), "Detune", DEV_SWITCH, kDetune},
		{xop(fm7::OP_RATE + 0), "Rate 1", DEV_NUMBER, nullptr}, {xop(fm7::OP_RATE + 1), "Rate 2", DEV_NUMBER, nullptr},
		{xop(fm7::OP_RATE + 2), "Rate 3", DEV_NUMBER, nullptr}, {xop(fm7::OP_RATE + 3), "Rate 4", DEV_NUMBER, nullptr}}},
	{"OP EG+SENS", {
		{xop(fm7::OP_LEVEL + 0), "EG Lvl1", DEV_NUMBER, nullptr}, {xop(fm7::OP_LEVEL + 1), "EG Lvl2", DEV_NUMBER, nullptr},
		{xop(fm7::OP_LEVEL + 2), "EG Lvl3", DEV_NUMBER, nullptr}, {xop(fm7::OP_LEVEL + 3), "EG Lvl4", DEV_NUMBER, nullptr},
		{xop(fm7::OP_VELOCITY_SENS), "Vel Sens", DEV_NUMBER, nullptr}, {xop(fm7::OP_AMP_MOD_SENS), "AM Sens", DEV_NUMBER, nullptr},
		{xop(fm7::OP_MODE), "Mode", DEV_SWITCH, "RATIO|FIXED"}, {xop(fm7::OP_ON), "On", DEV_SWITCH, kOnOff}}},
	{"OP SCALING", {
		{xop(fm7::OP_BREAK_POINT), "Brk Pt", DEV_SWITCH, kBreakPoint}, {xop(fm7::OP_LEFT_DEPTH), "L Depth", DEV_NUMBER, nullptr},
		{xop(fm7::OP_LEFT_CURVE), "L Curve", DEV_SWITCH, kCurve}, {xop(fm7::OP_RIGHT_DEPTH), "R Depth", DEV_NUMBER, nullptr},
		{xop(fm7::OP_RIGHT_CURVE), "R Curve", DEV_SWITCH, kCurve}, {xop(fm7::OP_RATE_SCALING), "Rate Scl", DEV_NUMBER, nullptr},
		kDeviceNone, kDeviceNone}},
	{"LFO", {
		{fm7::PARAM_LFO_SPEED, "Speed", DEV_NUMBER, nullptr}, {fm7::PARAM_LFO_DELAY, "Delay", DEV_NUMBER, nullptr},
		{fm7::PARAM_LFO_PITCH_DEPTH, "PM Depth", DEV_NUMBER, nullptr}, {fm7::PARAM_LFO_AMP_DEPTH, "AM Dpth", DEV_NUMBER, nullptr},
		{fm7::PARAM_LFO_WAVE, "Wave", DEV_SWITCH, kLfoWave}, {fm7::PARAM_LFO_SYNC, "LFOSync", DEV_SWITCH, kOnOff},
		{fm7::PARAM_PITCH_MOD_SENS, "PM Sens", DEV_NUMBER, nullptr}, kDeviceNone}},
	{"PITCH EG", {
		{fm7::PARAM_PITCH_RATE + 0, "Rate 1", DEV_NUMBER, nullptr}, {fm7::PARAM_PITCH_RATE + 1, "Rate 2", DEV_NUMBER, nullptr},
		{fm7::PARAM_PITCH_RATE + 2, "Rate 3", DEV_NUMBER, nullptr}, {fm7::PARAM_PITCH_RATE + 3, "Rate 4", DEV_NUMBER, nullptr},
		{fm7::PARAM_PITCH_LEVEL + 0, "Level 1", DEV_NUMBER, nullptr}, {fm7::PARAM_PITCH_LEVEL + 1, "Level 2", DEV_NUMBER, nullptr},
		{fm7::PARAM_PITCH_LEVEL + 2, "Level 3", DEV_NUMBER, nullptr}, {fm7::PARAM_PITCH_LEVEL + 3, "Level 4", DEV_NUMBER, nullptr}}},
	{"VOICE", {
		{fm7::PARAM_ALGORITHM, "Algo", DEV_SWITCH, kAlgorithm}, {fm7::PARAM_FEEDBACK, "Fdback", DEV_NUMBER, nullptr},
		{fm7::PARAM_OSC_SYNC, "Key Sync", DEV_SWITCH, kOnOff}, {fm7::PARAM_TRANSPOSE, "Transp", DEV_SWITCH, kTranspose},
		{fm7::PARAM_VOLUME, "Volume", DEV_DIAL, nullptr}, {fm7::PARAM_MASTER_TUNE, "Tune", DEV_BIPOLAR, nullptr},
		{fm7::PARAM_BEND_RANGE, "Bend Rng", DEV_NUMBER, nullptr}, {fm7::PARAM_WHEEL, "ModWheel", DEV_DIAL, nullptr}}},
	{"WHEEL+FOOT", {
		{fm7::PARAM_SOURCE_RANGE + fm7::SRC_WHEEL, "Whl Rnge", DEV_NUMBER, nullptr}, {fm7::PARAM_SOURCE_PITCH + fm7::SRC_WHEEL, "WhlPtch", DEV_SWITCH, kOnOff},
		{fm7::PARAM_SOURCE_AMP + fm7::SRC_WHEEL, "Whl Amp", DEV_SWITCH, kOnOff}, {fm7::PARAM_SOURCE_BIAS + fm7::SRC_WHEEL, "WhlBias", DEV_SWITCH, kOnOff},
		{fm7::PARAM_SOURCE_RANGE + fm7::SRC_FOOT, "Ft Range", DEV_NUMBER, nullptr}, {fm7::PARAM_SOURCE_PITCH + fm7::SRC_FOOT, "Ft Ptch", DEV_SWITCH, kOnOff},
		{fm7::PARAM_SOURCE_AMP + fm7::SRC_FOOT, "Foot Amp", DEV_SWITCH, kOnOff}, {fm7::PARAM_SOURCE_BIAS + fm7::SRC_FOOT, "Ft Bias", DEV_SWITCH, kOnOff}}},
	{"BRTH+AFTER", {
		{fm7::PARAM_SOURCE_RANGE + fm7::SRC_BREATH, "Br Range", DEV_NUMBER, nullptr}, {fm7::PARAM_SOURCE_PITCH + fm7::SRC_BREATH, "Br Ptch", DEV_SWITCH, kOnOff},
		{fm7::PARAM_SOURCE_AMP + fm7::SRC_BREATH, "Brth Amp", DEV_SWITCH, kOnOff}, {fm7::PARAM_SOURCE_BIAS + fm7::SRC_BREATH, "Br Bias", DEV_SWITCH, kOnOff},
		{fm7::PARAM_SOURCE_RANGE + fm7::SRC_AFTER, "AT Range", DEV_NUMBER, nullptr}, {fm7::PARAM_SOURCE_PITCH + fm7::SRC_AFTER, "AT Ptch", DEV_SWITCH, kOnOff},
		{fm7::PARAM_SOURCE_AMP + fm7::SRC_AFTER, "AT Amp", DEV_SWITCH, kOnOff}, {fm7::PARAM_SOURCE_BIAS + fm7::SRC_AFTER, "AT Bias", DEV_SWITCH, kOnOff}}},
	// (lot 0812D repliques) Functions 2, 5, 6, 7 of the real DX7: a mono lead
	// or bass that glides.
	{"FUNCTION", {
		{fm7::PARAM_POLY_MONO, "Mode", DEV_SWITCH, "POLY|MONO"}, {fm7::PARAM_PORTA_TIME, "PortTim", DEV_NUMBER, nullptr},
		{fm7::PARAM_PORTA_MODE, "PortMode", DEV_SWITCH, "RETAIN|FOLLOW"}, {fm7::PARAM_GLISSANDO, "Gliss", DEV_SWITCH, kOnOff},
		kDeviceNone, kDeviceNone, kDeviceNone, kDeviceNone}},
};
constexpr DeviceMap kMap = {kPages, sizeof(kPages) / sizeof(kPages[0])};

}  // namespace device

}  // namespace pushdx7
