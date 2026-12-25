#pragma once
// Push Juno-106 — the Juno played from the Push, notes and chords. Pure
// C++17, no Rack dependency: tests/test_juno.cpp drives it with the host
// compiler.
//
// The sound is the engine of the Juno-106 replica. Voice.hpp, Chorus.hpp,
// Juno.hpp and Program.hpp in this folder are copies of
// "Desktop\machines vcv\JUNO106\src\dsp\", unchanged, and must be kept in
// sync with it (see ../README.txt, `make machines-check`). juno::Engine runs
// whole: six voices, its own key assigner (POLY 1: a new key takes the voice
// that has been silent the longest), LFO, high-pass filter, chorus. The
// sixteen sounds are the replica's (juno::factoryPatch).
//
// One view, split like Chords above Keys (row 0 = bottom):
//   rows 7-4  chords of the mood: column = degree I..VII then I above, row =
//             flavour (plain, wide, seventh, ninth, from the bottom), voice
//             led from the previous chord (theory::buildChord / voiceLead,
//             as Chords does)
//   rows 3-0  a polyphonic keyboard in the mood, laid out like Keys
//             (pad = degree col + 3 * row, roots lit)
//   lower row    latch | chorus I | chorus II | saw | pulse | PWM man |
//                VCA gate | portamento
//   scene        sounds 1-8 (Shift: 9-16)
//   encoders     VCF Freq, Res, Env, LFO Rate, Attack, Release, PWM, Sub
//   touch strip  the bender (springs back); Shift + strip = the LFO lever
//   Octave -/+   keyboard and chords by octaves
//
// The module shows the front panel of the replica (facades/JunoFacade.hpp).
// Its sliders and slide switches are the Rack params behind `knob`. Its
// buttons, its patch memory, its LEDs and its two digits are the replica's own
// panel logic, juno::Program, run by panelPass() on what the params hold: the
// params stay the sound (a Push encoder, a lower button and a panel slider all
// move the same value), and a sound called from the panel or from a scene
// button moves them, where the sliders of the instrument stay put. The scene
// buttons are the first sixteen places of the memory (group A, banks 1 and 2).
// The keys of the panel play the same voices as the pads (`panelMouseKey`,
// `panelLatched`), and the panel draws every key that sounds (`shownKeys`):
// those, the LEDs and the digits are atomics, the panel is drawn and clicked
// from the UI thread.
#include "../Machine.hpp"
#include "../../core/Device.hpp"
#include "../../core/Guide.hpp"
#include "../../core/Analog.hpp"
#include "Program.hpp"

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace pushjuno {

using machine::Context;

// Every control of the panel as one list: one Rack param per entry.
enum Param {
	P_SLIDER,                           // the sixteen sliders, in juno::Slider order
	P_RANGE = P_SLIDER + juno::S_COUNT, // 16', 8', 4'
	P_PULSE, P_SAW, P_PWMMAN, P_HPF, P_ENVINV, P_VCAGATE, P_CHORUS,
	P_VOLUME, P_PORTA, P_PORTAON, P_BENDDCO, P_BENDVCF, P_BENDLFO, P_POLY,
	P_COUNT
};

struct ParamDef {
	const char* name;
	float min, max;
	bool stepped;
};

constexpr ParamDef kParams[P_COUNT] = {
	{"LFO rate", 0.f, 1.f, false}, {"LFO delay", 0.f, 1.f, false}, {"DCO LFO", 0.f, 1.f, false}, {"DCO PWM", 0.f, 1.f, false},
	{"Sub oscillator", 0.f, 1.f, false}, {"Noise", 0.f, 1.f, false}, {"VCF freq", 0.f, 1.f, false}, {"VCF res", 0.f, 1.f, false},
	{"VCF env", 0.f, 1.f, false}, {"VCF LFO", 0.f, 1.f, false}, {"VCF kybd", 0.f, 1.f, false}, {"VCA level", 0.f, 1.f, false},
	{"Attack", 0.f, 1.f, false}, {"Decay", 0.f, 1.f, false}, {"Sustain", 0.f, 1.f, false}, {"Release", 0.f, 1.f, false},
	{"Range (16', 8', 4')", 0.f, 2.f, true}, {"Pulse", 0.f, 1.f, true}, {"Saw", 0.f, 1.f, true},
	{"PWM: LFO / manual", 0.f, 1.f, true}, {"HPF", 0.f, 3.f, true}, {"VCF env inverted", 0.f, 1.f, true},
	{"VCA: env / gate", 0.f, 1.f, true}, {"Chorus (off, I, II, I+II)", 0.f, 3.f, true},
	{"Volume", 0.f, 1.f, false}, {"Portamento", 0.f, 1.f, false}, {"Portamento on", 0.f, 1.f, true},
	{"Bender to DCO", 0.f, 1.f, false}, {"Bender to VCF", 0.f, 1.f, false}, {"LFO lever depth", 0.f, 1.f, false},
	{"Poly 1 / 2", 1.f, 2.f, true},
};

inline void fromPanel(const juno::Patch& p, const juno::Controls& c, float* v) {
	for (int i = 0; i < juno::S_COUNT; i++)
		v[P_SLIDER + i] = p.s[i];
	v[P_RANGE] = p.range;
	v[P_PULSE] = p.pulse;
	v[P_SAW] = p.saw;
	v[P_PWMMAN] = p.pwmManual;
	v[P_HPF] = p.hpf;
	v[P_ENVINV] = p.envInverted;
	v[P_VCAGATE] = p.vcaGate;
	v[P_CHORUS] = p.chorus;
	v[P_VOLUME] = c.volume;
	v[P_PORTA] = c.portamento;
	v[P_PORTAON] = c.portamentoOn;
	v[P_BENDDCO] = c.bendDco;
	v[P_BENDVCF] = c.bendVcf;
	v[P_BENDLFO] = c.bendLfo;
	v[P_POLY] = static_cast<float>(c.poly);
}

inline void patchFrom(const float* v, juno::Patch& p) {
	auto pos = [&](int i) { return static_cast<uint8_t>(std::lround(v[i])); };
	for (int i = 0; i < juno::S_COUNT; i++)
		p.s[i] = v[P_SLIDER + i];
	p.range = pos(P_RANGE);
	p.pulse = pos(P_PULSE);
	p.saw = pos(P_SAW);
	p.pwmManual = pos(P_PWMMAN);
	p.hpf = pos(P_HPF);
	p.envInverted = pos(P_ENVINV);
	p.vcaGate = pos(P_VCAGATE);
	p.chorus = pos(P_CHORUS);
}

inline void controlsFrom(const float* v, juno::Controls& c) {
	c.volume = v[P_VOLUME];
	c.portamento = v[P_PORTA];
	c.portamentoOn = v[P_PORTAON] >= 0.5f;
	c.bendDco = v[P_BENDDCO];
	c.bendVcf = v[P_BENDVCF];
	c.bendLfo = v[P_BENDLFO];
	c.poly = v[P_POLY] >= 1.5f ? 2 : 1;
}

constexpr int kEncoderParam[push::kEncoders] = {
	P_SLIDER + juno::S_VCF_FREQ, P_SLIDER + juno::S_VCF_RES, P_SLIDER + juno::S_VCF_ENV, P_SLIDER + juno::S_LFO_RATE,
	P_SLIDER + juno::S_ATTACK, P_SLIDER + juno::S_RELEASE, P_SLIDER + juno::S_DCO_PWM, P_SLIDER + juno::S_SUB,
};
constexpr const char* kEncoderLabels[push::kEncoders] = {"VCF Freq", "Res", "Env", "LFORate", "Attack", "Release", "PWM", "Sub"};
enum Lower { L_LATCH, L_CHORUS1, L_CHORUS2, L_SAW, L_PULSE, L_PWMMAN, L_VCAGATE, L_PORTA };

constexpr int kKeyRows = 4;         // rows 0-3: the keyboard
constexpr int kRowDegrees = 3;      // degrees between two keyboard rows, as in Keys
constexpr int kChordNotes = theory::kMaxChordSize;
constexpr int kMaxOctave = 2;
constexpr int kSounds = juno::kFactoryPatches;
constexpr push::PushColor kHue = push::PushColor::Magenta;
// The keyboard of the front panel: 61 keys from C2 (at 8').
constexpr int kPanelKeys = 61;
constexpr int kPanelLowestKey = 36;
// Chord rows, from row 4 up.
constexpr theory::ChordFlavor kFlavors[4] = {
	theory::ChordFlavor::Basic, theory::ChordFlavor::Wide, theory::ChordFlavor::Seventh, theory::ChordFlavor::Ninth,
};

struct In {
	juno::CvIn cv;
};

struct Out {
	float left = 0.f, right = 0.f;
};

struct Surface {
	juno::Engine engine;
	float knob[P_COUNT];

	// What each pad plays while it is down (MIDI notes, -1 = nothing).
	int8_t padNotes[push::kPadCount][kChordNotes];
	bool padDown[push::kPadCount] = {};
	uint8_t refs[128] = {};       // pads (or the latch) holding each note
	bool latchedNote[128] = {};   // kept by the latch
	bool latch = false;
	theory::Chord lastChord;      // for the voice leading
	int litRow = -1, litCol = -1; // the chord pad played last
	int octave = 0;
	int sound = 0;                // the sound called last
	float bend = 0.f, lever = 0.f;
	bool stripTouched = false, stripLever = false;
	float stripRest;

	// The front panel. What the module reads from its params and jacks at every
	// sample: the bender and its LFO trigger, the rear panel, the hold pedal.
	float panelBend = 0.f, panelLever = 0.f;
	float tune = 0.f;             // -1..1
	int level = 2;                // OUTPUT LEVEL switch
	bool hold = false;            // PEDAL HOLD
	juno::Program program;        // buttons, patch memory, LEDs and digits
	bool panelDown[kPanelKeys] = {};
	int8_t panelNote[kPanelKeys]; // what each key of the panel started, -1 = nothing
	// UI thread on the other side.
	std::atomic<int> panelMouseKey{-1};       // the key under the mouse
	std::atomic<uint64_t> panelLatched{0};    // keys held with Ctrl+click
	std::atomic<uint64_t> shownKeys{0};       // keys that sound, pads and mouse together
	std::atomic<bool> leds[juno::L_COUNT];
	std::atomic<char> digits[2];
	std::atomic<bool> dots{false};

	// What Select and Shift show, and the two-second messages (core/Guide.hpp).
	core::Guide guide;

	// One level of undo: the panel as it was before a sound was called over it
	// (the retouches a recall discards). A second Undo calls the sound again.
	struct Undo {
		uint32_t serial = 0;  // one more each time something is kept (Instrument::undoStamp)
		bool armed = false, undone = false;
		float knob[P_COUNT] = {};
		int sound = 0;
		char what[24] = {};
	} undo;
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
		// The two digits of the panel show the place again; the panel logic takes
		// the sliders from the params at its next pass.
		if (sound != now)
			program.load(sound);
		undo.undone = !undo.undone;
		guide.say("%s: %s", undo.undone ? "UNDO" : "REDO", undo.what);
	}

	Surface() {
		fromPanel(juno::factoryPatch(0), juno::Controls(), knob);
		for (auto& pad : padNotes)
			for (int8_t& n : pad)
				n = -1;
		for (int8_t& n : panelNote)
			n = -1;
		for (auto& l : leds)
			l.store(false);
		digits[0].store('1');
		digits[1].store('1');
		// The panel opens on the first sound of the memory.
		program.load(0);
		stripRest = push::stripValue(8192);
	}

	void setSampleRate(float sr) {
		if (sr != engine.sampleRate)
			engine.setSampleRate(sr);
	}

	// --- notes --------------------------------------------------------------------
	void noteOn(int note) {
		if (note < 0 || note > 127)
			return;
		if (latchedNote[note]) {  // struck again under the latch: it is the pad's now
			latchedNote[note] = false;
			refs[note]--;
		}
		refs[note]++;
		engine.noteOn(note, knob[P_POLY] >= 1.5f ? 2 : 1);
	}
	void noteOff(int note) {
		if (note < 0 || note > 127 || refs[note] == 0)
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
		for (int i = 0; i < kChordNotes; i++)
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
				stripLever = e.down && c.shift;
				if (!e.down)
					bend = lever = 0.f;
				break;
			case T::Strip:
				if (stripLever)  // Shift + strip: the LFO lever, from the bottom up
					lever = e.strip;
				else  // the bender, around the rest position of the strip
					bend = e.strip < stripRest ? (e.strip - stripRest) / stripRest : (e.strip - stripRest) / (1.f - stripRest);
				break;
			case T::LowerButton:
				if (e.down)
					lowerDown(e.index);
				break;
			case T::SceneButton:
				if (e.down)
					callSound(e.index + (c.shift ? push::kSceneButtons : 0));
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

	void lowerDown(int index) {
		auto flip = [&](int id) { knob[id] = knob[id] >= 0.5f ? 0.f : 1.f; };
		int chorus = static_cast<int>(std::lround(knob[P_CHORUS]));
		switch (index) {
			case L_LATCH:
				latch = !latch;
				if (!latch)
					releaseLatched();
				break;
			case L_CHORUS1: knob[P_CHORUS] = static_cast<float>(chorus ^ 1); break;
			case L_CHORUS2: knob[P_CHORUS] = static_cast<float>(chorus ^ 2); break;
			case L_SAW: flip(P_SAW); break;
			case L_PULSE: flip(P_PULSE); break;
			case L_PWMMAN: flip(P_PWMMAN); break;
			case L_VCAGATE: flip(P_VCAGATE); break;
			default: flip(P_PORTAON); break;
		}
	}

	/// One of the first sixteen places of the memory (the sixteen sounds of the
	/// replica, unless WRITE replaced them): its sliders and switches go to the
	/// panel. The performance controls (volume, bender, portamento) do not move.
	void callSound(int n) {
		if (n >= 0 && n < kSounds)
			callPlace(n);
	}
	/// Any of the 128 places of the memory (the Browse list: groups A and B,
	/// banks 1-8, numbers 1-8), the same way and with the same Undo.
	void callPlace(int n) {
		if (n < 0 || n >= juno::kPatches)
			return;
		// The panel as it is, retouches included: Undo brings it back.
		for (int i = 0; i < P_COUNT; i++)
			undo.knob[i] = knob[i];
		undo.sound = sound;
		undo.armed = true;
		undo.serial++;
		undo.undone = false;
		char was[8];
		soundName(was, sizeof(was));
		program.load(n);
		sound = n;
		takeProgram();
		char now[8];
		soundName(now, sizeof(now));
		std::snprintf(undo.what, sizeof(undo.what), "sound %s over %s", now, was);
	}

	/// The sound of the panel logic into the params.
	void takeProgram() {
		juno::Controls c;
		controlsFrom(knob, c);
		c.poly = program.poly;
		fromPanel(program.cur, c, knob);
	}

	/// The place of the memory as the two digits show it, with the group: "A14".
	static void placeName(int place, char* buf, size_t size) {
		std::snprintf(buf, size, "%c%d%d", place >= 64 ? 'B' : 'A', 1 + (place / 8) % 8, 1 + place % 8);
	}
	void soundName(char* buf, size_t size) const { placeName(sound, buf, size); }

	// --- front panel ------------------------------------------------------------
	/// The machine's front panel, read a few hundred times a second: `buttons`
	/// are its push buttons (juno::Button), `dt` the time since the last call.
	/// Returns true when the pass changed the params (a sound was called, a
	/// button of the panel changed a setting): the module then moves them.
	bool panelPass(const bool* buttons, bool protect, bool shiftPedal, float dt) {
		juno::PanelIn in;
		juno::Patch p;
		patchFrom(knob, p);
		for (int i = 0; i < juno::S_COUNT; i++)
			in.s[i] = p.s[i];
		in.hpf = p.hpf;
		in.pwmManual = p.pwmManual;
		in.envInverted = p.envInverted;
		in.vcaGate = p.vcaGate;
		for (int b = 0; b < juno::B_COUNT; b++)
			in.button[b] = buttons[b];
		in.button[juno::B_MIDI_CH] = false;  // no MIDI input here: the Push plays
		in.protect = protect;
		in.shift = shiftPedal;
		// The params are the sound: what the Push and the mouse did is in them.
		int polyBefore = knob[P_POLY] >= 1.5f ? 2 : 1;
		// A PATCH NUMBER button or the pedal calls (or writes) a place.
		bool called = in.shift && !program.last.shift;
		for (int i = 0; i < 8; i++)
			called = called || (in.button[juno::B_NUMBER + i] && !program.last.button[juno::B_NUMBER + i]);
		called = called && !program.first;
		program.cur = p;
		program.poly = polyBefore;
		program.update(in, dt);
		const juno::Patch& q = program.cur;
		bool changed = q.range != p.range || q.pulse != p.pulse || q.saw != p.saw || q.chorus != p.chorus || q.hpf != p.hpf
		            || q.pwmManual != p.pwmManual || q.envInverted != p.envInverted || q.vcaGate != p.vcaGate
		            || program.poly != polyBefore;
		for (int i = 0; i < juno::S_COUNT; i++)
			changed = changed || q.s[i] != p.s[i];
		if (changed)
			takeProgram();
		if (called && !program.manual)
			sound = program.index();

		// The keys of the panel play the voices of the pads. KEY TRANSPOSE is
		// theirs alone: the pads stay in the mood.
		int mouse = panelMouseKey.load(std::memory_order_relaxed);
		uint64_t want = panelLatched.load(std::memory_order_relaxed) | (mouse >= 0 && mouse < kPanelKeys ? uint64_t(1) << mouse : 0);
		for (int i = 0; i < kPanelKeys; i++) {
			bool down = (want >> i) & 1;
			if (down == panelDown[i])
				continue;
			panelDown[i] = down;
			if (down) {
				int note = kPanelLowestKey + i;
				if (program.keyStruck(note))
					continue;
				note += program.transpose;
				note = note < 0 ? 0 : (note > 127 ? 127 : note);
				panelNote[i] = static_cast<int8_t>(note);
				noteOn(note);
			}
			else if (panelNote[i] >= 0) {
				noteOff(panelNote[i]);
				panelNote[i] = -1;
			}
		}
		uint64_t shown = want;
		for (int i = 0; i < kPanelKeys; i++)
			if (refs[kPanelLowestKey + i] > 0)
				shown |= uint64_t(1) << i;
		shownKeys.store(shown, std::memory_order_relaxed);

		for (int i = 0; i < juno::L_COUNT; i++)
			leds[i].store(program.leds[i], std::memory_order_relaxed);
		digits[0].store(program.digits[0], std::memory_order_relaxed);
		digits[1].store(program.digits[1], std::memory_order_relaxed);
		dots.store(program.dots, std::memory_order_relaxed);
		return changed;
	}

	/// The keys of the panel let go (a reset of the module).
	void releasePanelKeys() {
		panelMouseKey.store(-1, std::memory_order_relaxed);
		panelLatched.store(0, std::memory_order_relaxed);
	}

	/// The Push went to another instrument: the pads are released, what the
	/// latch keeps stays.
	void releaseAll() {
		for (int row = 0; row < push::kPadRows; row++)
			for (int col = 0; col < push::kPadCols; col++)
				padRelease(row, col);
		bend = lever = 0.f;
		stripTouched = stripLever = false;
		guide.release();
	}

	// --- audio --------------------------------------------------------------------
	Out process(const In& in, const Context&, bool voiceOn = true) {
		Out out;
		guide.advance(1.f / engine.sampleRate);
		if (!voiceOn)
			return out;
		juno::Patch p;
		juno::Controls c;
		patchFrom(knob, p);
		controlsFrom(knob, c);
		// The strip moves the bender from where the panel holds it.
		c.bend = juno::clampf(bend + panelBend, -1.f, 1.f);
		c.lfoTrig = lever > panelLever ? lever : panelLever;
		c.tune = tune;
		c.level = level;
		c.hold = hold;
		// (2026-11-05, son) Core's "Analog character": the filters at twice the rate.
		engine.common.filter2x = core::analogOn();
		engine.process(p, c, in.cv, out.left, out.right);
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

		int chorus = static_cast<int>(std::lround(knob[P_CHORUS]));
		auto sw = [&](int i, bool on, ButtonColor color) { cv.setLower(i, on ? color : ButtonColor::Amber, on ? Led::Full : Led::Dim); };
		sw(L_LATCH, latch, ButtonColor::Green);
		sw(L_CHORUS1, chorus & 1, ButtonColor::Yellow);
		sw(L_CHORUS2, chorus & 2, ButtonColor::Yellow);
		sw(L_SAW, knob[P_SAW] >= 0.5f, ButtonColor::Green);
		sw(L_PULSE, knob[P_PULSE] >= 0.5f, ButtonColor::Green);
		sw(L_PWMMAN, knob[P_PWMMAN] >= 0.5f, ButtonColor::Green);
		sw(L_VCAGATE, knob[P_VCAGATE] >= 0.5f, ButtonColor::Green);
		sw(L_PORTA, knob[P_PORTAON] >= 0.5f, ButtonColor::Green);
		// Sounds: the bank shown is the one Shift would call.
		int bank = c.shift ? push::kSceneButtons : 0;
		for (int i = 0; i < push::kSceneButtons; i++)
			cv.setScene(i, i + bank == sound ? ButtonColor::Green : ButtonColor::Amber, i + bank == sound ? Led::Full : Led::Dim);
		machine::drawHeld(cv, push::Button::Shift, c.shift);
		machine::drawHeld(cv, push::Button::OctaveDown, octave < 0);
		machine::drawHeld(cv, push::Button::OctaveUp, octave > 0);
		cv.setButton(push::Button::Undo, undo.armed ? Led::Dim : Led::Off);

		char buf[32];
		static const char* const kChorusNames[4] = {"off", "I", "II", "I+II"};
		cv.setBlock(0, 0, "Juno-106");
		char name[8];
		soundName(name, sizeof(name));
		std::snprintf(buf, sizeof(buf), "sound %s%s", name, latch ? "  latch" : "");
		cv.setBlock(0, 1, buf);
		std::snprintf(buf, sizeof(buf), "chorus %s", kChorusNames[chorus & 3]);
		cv.setBlock(0, 2, buf);
		std::snprintf(buf, sizeof(buf), "oct %+d  %d voices", octave, engine.gatedVoices());
		cv.setBlock(0, 3, buf);
		for (int i = 0; i < push::kEncoders; i++) {
			cv.setColumn(1, i, kEncoderLabels[i]);
			std::snprintf(buf, sizeof(buf), "%.1f", knob[kEncoderParam[i]] * 10.f);
			cv.setColumn(2, i, buf);
		}
		guide.apply(cv, c.shift, [&](core::Legend& l, bool shiftLayer) { legend(l, shiftLayer); });
	}

	/// The names of the buttons (Select held, Shift held: core/Guide.hpp).
	void legend(core::Legend& l, bool shiftLayer) const {
		char name[9];
		int bank = shiftLayer ? push::kSceneButtons : 0;
		for (int i = 0; i < push::kSceneButtons; i++) {
			int n = i + bank;
			std::snprintf(name, sizeof(name), "SND %c%d%d", n >= 64 ? 'B' : 'A', 1 + (n / 8) % 8, 1 + n % 8);
			l.setScene(i, name, n == sound ? "on" : "");
		}
		if (shiftLayer) {
			char now[8];
			soundName(now, sizeof(now));
			l.sceneCompact = true;
			l.setHint("SHIFT + scene = sounds A21-A28 (now %s)   + strip = LFO lever", now);
			return;
		}
		int chorus = static_cast<int>(std::lround(knob[P_CHORUS]));
		auto on = [&](int id) { return knob[id] >= 0.5f; };
		l.setLower(L_LATCH, "LATCH", latch ? "on" : "off");
		l.setLower(L_CHORUS1, "CHORUS I", chorus & 1 ? "on" : "off");
		l.setLower(L_CHORUS2, "CHORUSII", chorus & 2 ? "on" : "off");
		l.setLower(L_SAW, "SAW", on(P_SAW) ? "on" : "off");
		l.setLower(L_PULSE, "PULSE", on(P_PULSE) ? "on" : "off");
		l.setLower(L_PWMMAN, "PWM", on(P_PWMMAN) ? "manual" : "lfo");
		l.setLower(L_VCAGATE, "VCA", on(P_VCAGATE) ? "gate" : "env");
		l.setLower(L_PORTA, "PORTA", on(P_PORTAON) ? "on" : "off");
	}

	void status(char* buf, size_t size) const {
		char name[8];
		soundName(name, sizeof(name));
		std::snprintf(buf, size, "%s  %d voices%s", name, engine.gatedVoices(), latch ? "  latch" : "");
	}
};


// --- the Device button: the pages of controls after the first one ---------------
// Plain data (core/Device.hpp): for each encoder of a page, the Rack param of
// the module it turns, a name of eight characters at most and how the value
// reads. The first page is the one above, as it always was.
namespace device {

using namespace core;
// The module's params (Juno.cpp): the list above, then the buttons of the
// panel, the bender, the lever pushed and the three controls of the rear panel.
constexpr int kButton = P_COUNT;
constexpr int kBender = kButton + juno::B_COUNT;
constexpr int kLfoTrig = kBender + 1, kTune = kBender + 2, kLevel = kBender + 3, kProtect = kBender + 4;
constexpr int kRackParams = kProtect + 1;
constexpr int S = P_SLIDER;
constexpr const char* kOnOff = "OFF|ON";

// In the order of the panel: LFO and DCO, HPF and VCF, VCA / ENV / CHORUS,
// then the left hand (portamento, bender) and the rear panel.
constexpr DevicePage kPages[] = {
	{"LFO+DCO", {
		{S + juno::S_LFO_RATE, "LFO Rate", DEV_DIAL, nullptr}, {S + juno::S_LFO_DELAY, "LFODely", DEV_DIAL, nullptr},
		{P_RANGE, "Range", DEV_SWITCH, "16'|8'|4'"}, {S + juno::S_DCO_LFO, "DCO LFO", DEV_DIAL, nullptr},
		{S + juno::S_DCO_PWM, "PWM", DEV_DIAL, nullptr}, {P_PWMMAN, "PWMMode", DEV_SWITCH, "LFO|MANUAL"},
		{S + juno::S_SUB, "Sub Osc", DEV_DIAL, nullptr}, {S + juno::S_NOISE, "Noise", DEV_DIAL, nullptr}}},
	{"HPF+VCF", {
		{P_HPF, "HPF", DEV_SWITCH, "0 BOOST|1 FLAT|2|3"}, {S + juno::S_VCF_FREQ, "VCFFreq", DEV_DIAL, nullptr},
		{S + juno::S_VCF_RES, "Res", DEV_DIAL, nullptr}, {P_ENVINV, "Env Pol", DEV_SWITCH, "NORMAL|INVERTED"},
		{S + juno::S_VCF_ENV, "Env", DEV_DIAL, nullptr}, {S + juno::S_VCF_LFO, "VCF LFO", DEV_DIAL, nullptr},
		{S + juno::S_VCF_KYBD, "Kybd", DEV_DIAL, nullptr}, kDeviceNone}},
	{"VCA+ENV", {
		{P_VCAGATE, "VCA Mode", DEV_SWITCH, "ENV|GATE"}, {S + juno::S_VCA_LEVEL, "VCA Lvl", DEV_DIAL, nullptr},
		{S + juno::S_ATTACK, "Attack", DEV_DIAL, nullptr}, {S + juno::S_DECAY, "Decay", DEV_DIAL, nullptr},
		{S + juno::S_SUSTAIN, "Sustain", DEV_DIAL, nullptr}, {S + juno::S_RELEASE, "Release", DEV_DIAL, nullptr},
		{P_CHORUS, "Chorus", DEV_SWITCH, "OFF|I|II|I+II"}, {P_VOLUME, "Volume", DEV_DIAL, nullptr}}},
	{"PERFORM", {
		{P_PORTA, "Portamnt", DEV_DIAL, nullptr}, {P_PORTAON, "PortaOn", DEV_SWITCH, kOnOff},
		{P_BENDDCO, "Bend DCO", DEV_DIAL, nullptr}, {P_BENDVCF, "BendVCF", DEV_DIAL, nullptr},
		{P_BENDLFO, "Bend LFO", DEV_DIAL, nullptr}, {P_POLY, "Assign", DEV_SWITCH, "POLY 1|POLY 2"},
		{kTune, "Tune", DEV_BIPOLAR, nullptr}, {kLevel, "Out Lvl", DEV_SWITCH, "L -30dB|M -15dB|H"}}},
};
constexpr DeviceMap kMap = {kPages, sizeof(kPages) / sizeof(kPages[0])};

}  // namespace device

}  // namespace pushjuno
