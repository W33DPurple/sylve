#pragma once
// Push Solina — the ARP Solina String Ensemble played from the Push, notes
// and chords. Pure C++17, no Rack dependency: tests/test_solina.cpp drives it
// with the host compiler.
//
// The sound is the engine of the Solina replica ("String Ensemble").
// Common.hpp, Tones.hpp, Ensemble.hpp and Solina.hpp in this folder are copies
// of "Desktop\machines vcv\SOLINA\src\dsp\", unchanged, and must be kept in
// sync with it (see ../README.txt, `make machines-check`). solina::Engine runs
// whole: the divide-down tone generator, one gate per key and per footage on
// the 49 keys, the register circuit, the monophonic bass on the lowest of the
// twenty bass keys, crescendo, sustain, the three delay lines of the ensemble.
// Every key can sound: there is no voice to assign and no limit here.
//
// One view, split like Chords above Keys (row 0 = bottom):
//   rows 7-4  chords of the mood: column = degree I..VII then I above, row =
//             flavour (plain, wide, seventh, ninth, from the bottom), voice
//             led from the previous chord (theory::buildChord / voiceLead,
//             as Chords, Juno and Polysix do)
//   rows 3-0  a polyphonic keyboard in the mood, laid out like Keys
//             (pad = degree col + 3 * row, roots lit); the keys that are down
//             are white; the roots of the bass section (the twenty lowest
//             keys, C to G, the only ones Contra Bass and Cello hear) are red
//   lower row    the six tabs, as they stand on the instrument: CONTRA BASS |
//                CELLO | VIOLA | VIOLIN | TRUMPET | HORN, then MODULATION
//                (the ensemble, a switch) | latch
//   scene        nothing: the instrument has no memory
//   encoders     Volume Bass, Crescendo, Sustain Length, Volume, the four
//                sliders in the order of the panel; 5-7 empty; 8 = Tuning
//   touch strip  the expression pedal (EXPR. PED.): the bottom is closed, the
//                top open, and it stays where the finger leaves it. A cable
//                in the pedal jack takes its place.
//   Octave -/+   keyboard and chords by octaves, within the 49 keys
//
// The latch is the surface's, as in Juno: what is kept is replaced by the next
// gesture.
//
// Keys reach the engine the way the replica's module hands them over: at
// every sample each of the 49 keys is told whether something holds it (a pad,
// the latch, a key of the front panel, a cable). So the TRIGGER and GATE
// outputs, the sustain suppression and the crescendo start exactly as they do
// from the replica's keyboard. A key let go and struck again between two
// samples is let go in the engine at once, so that it is a new key there too.
//
// `knob` is the whole panel, in the order of the replica's Rack params
// (StringEnsemble.cpp, ParamId): the module binds one Rack param to each
// entry. The keys of the panel play beside the pads (`panelMouseKey`,
// `panelLatched`) and the panel draws every key that is down (`shownKeys`,
// `cabledKeys`): atomics, the panel is drawn and clicked from the UI thread.
#include "../Machine.hpp"
#include "../../core/Guide.hpp"
#include "Solina.hpp"

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace pushsolina {

using machine::Context;

// Every control of the panel, in the order of the replica's params.
enum Param {
	P_CONTRA_BASS, P_CELLO, P_VIOLA, P_VIOLIN, P_TRUMPET, P_HORN,
	P_BASS_VOLUME, P_CRESCENDO, P_SUSTAIN, P_VOLUME,
	P_MODULATION, P_TUNING,
	P_COUNT
};

constexpr int kTabs = 6;
constexpr const char* kTabNames[kTabs] = {"CB", "Ce", "Va", "Vn", "Tr", "Hn"};
// The lower row: the six tabs are the first six params.
enum Lower { L_CONTRA_BASS, L_CELLO, L_VIOLA, L_VIOLIN, L_TRUMPET, L_HORN, L_ENSEMBLE, L_LATCH };

// -1: no control there, the encoder does nothing and shows nothing.
constexpr int kEncoderParam[push::kEncoders] = {P_BASS_VOLUME, P_CRESCENDO, P_SUSTAIN, P_VOLUME, -1, -1, -1, P_TUNING};
constexpr const char* kEncoderLabels[push::kEncoders] = {"BassVol", "Cresc", "Sustain", "Volume", "", "", "", "Tuning"};
// TUNING: a semitone each way, as the replica's param.
constexpr float kTuningRange = 1.f;

constexpr int kKeyRows = 4;         // rows 0-3: the keyboard
constexpr int kRowDegrees = 3;      // degrees between two keyboard rows, as in Keys
constexpr int kChordNotes = theory::kMaxChordSize;
constexpr int kMaxOctave = 1;       // the pads stay on the 49 keys
/// Under this the expression pedal lets nothing through that can be heard: the
/// display says that the pedal is why the instrument is silent.
constexpr float kPedalClosed = 0.03f;
constexpr push::PushColor kHue = push::PushColor::Amber;
constexpr push::PushColor kBassHue = push::PushColor::Red;
// The keyboard: 49 keys from C2 (at 8').
constexpr int kPanelKeys = solina::kKeys;
constexpr int kLowestKey = solina::kLowestNote;
constexpr int kHighestKey = solina::kLowestNote + solina::kKeys - 1;
constexpr uint64_t kKeyMask = (uint64_t(1) << kPanelKeys) - 1;
// Chord rows, from row 4 up.
constexpr theory::ChordFlavor kFlavors[4] = {
	theory::ChordFlavor::Basic, theory::ChordFlavor::Wide, theory::ChordFlavor::Seventh, theory::ChordFlavor::Ninth,
};

/// (v10, pass 2) Six sounds (CANOPEE's Browse): the tabs, the sliders, the ensemble.
struct Preset {
	const char* name;
	float tab[kTabs];  // CB Ce Va Vn Tr Hn
	float bass, crescendo, sustain, ensemble;
};
constexpr int kPresetCount = 6;
constexpr Preset kPresets[kPresetCount] = {
	{"Full Strings", {0, 1, 1, 1, 0, 0}, 0.7f, 0.15f, 0.5f, 1},
	{"High Violins", {0, 0, 0, 1, 0, 0}, 0.f, 0.25f, 0.6f, 1},
	{"Low Strings", {1, 1, 1, 0, 0, 0}, 0.8f, 0.2f, 0.5f, 1},
	{"Brass Choir", {0, 1, 0, 0, 1, 0}, 0.6f, 0.05f, 0.3f, 1},
	{"Soft Horn", {0, 1, 1, 0, 0, 1}, 0.6f, 0.3f, 0.6f, 1},
	{"Dry Organ", {0, 1, 1, 1, 0, 0}, 0.7f, 0.f, 0.1f, 0},
};

struct In {
	uint64_t cableKeys = 0;     // bit k: a channel of V/OCT + GATE holds key k
	bool pedalPatched = false;  // a cable in EXPR. PED.
	float pedal = 0.f;          // its volts: 0 = closed, 10 = open
	// The replica's patch bay, with the names and the conventions of
	// solina::Controls (handed over as they are). As constructed, nothing is
	// patched and the instrument plays what it played before they existed.
	float violaLevel = 1.f, violinLevel = 1.f, trumpetLevel = 1.f, hornLevel = 1.f;
	float celloLevel = 1.f, contraLevel = 1.f;  // 0..1 after the tab, 1 = no cable
	float amp = 1.f;                            // second gain on the CRESCENDO amplifier
	float sustainCv = 0.f, crescendoCv = 0.f;   // volts added to a slider
	float pitch = 0.f;                          // 1 V/oct on the master oscillator
	float ensembleIn = 0.f;                     // audio into the ensemble
	bool modulationCv = false;                  // a gate stands in for the MODULATION switch
	float modulationGate = 0.f;
	float chorusRate = 0.f, tremoloRate = 0.f;  // V/oct on the oscillators of the ensemble
	bool allSections = false;                   // a cable is on RAW or SECTIONS
	bool linesOn = false;                       // a cable is on WET, LINES or an LFO
	bool keyTaps = false;                       // a cable is on a KEYS output: follow the keys
};

typedef solina::Out Out;

struct Surface {
	solina::Engine engine;
	solina::KeyTaps keyTaps;  // the keys on their channels, for the KEYS outputs
	float knob[P_COUNT];

	// What each pad plays while it is down (key 0 = the lowest C, -1 = nothing).
	int8_t padKeys[push::kPadCount][kChordNotes];
	bool padDown[push::kPadCount] = {};
	uint8_t refs[kPanelKeys] = {};       // pads (or the latch) holding each key
	bool latchedKey[kPanelKeys] = {};    // kept by the latch
	bool latch = false;
	theory::Chord lastChord;      // for the voice leading
	int litRow = -1, litCol = -1; // the chord pad played last
	int octave = 0;
	// The expression pedal under the strip, 1 = open. It springs back open when
	// the finger leaves the strip, unless Shift is held at that moment: a pedal
	// left down mutes the instrument, and nothing else on the Push says why.
	float pedal = 1.f;
	float pedalNow = 1.f;         // what the engine got at the last sample (strip or cable)
	bool stripTouched = false;
	float stripRest;
	bool pedalCabled = false;     // at the last sample
	uint64_t others = 0;          // keys the panel and the cables held at the last sample

	// UI thread on the other side.
	std::atomic<int> panelMouseKey{-1};       // the key under the mouse
	std::atomic<uint64_t> panelLatched{0};    // keys held with Ctrl+click
	std::atomic<uint64_t> shownKeys{0};       // keys down: pads, latch and mouse
	std::atomic<uint64_t> cabledKeys{0};      // keys down by the cables

	// What Select and Shift show, and the two-second messages (core/Guide.hpp).
	core::Guide guide;

	Surface() {
		solina::Controls init;
		knob[P_CONTRA_BASS] = init.contraBass ? 1.f : 0.f;
		knob[P_CELLO] = init.cello ? 1.f : 0.f;
		knob[P_VIOLA] = init.viola ? 1.f : 0.f;
		knob[P_VIOLIN] = init.violin ? 1.f : 0.f;
		knob[P_TRUMPET] = init.trumpet ? 1.f : 0.f;
		knob[P_HORN] = init.horn ? 1.f : 0.f;
		knob[P_BASS_VOLUME] = init.bassVolume;
		knob[P_CRESCENDO] = init.crescendo;
		knob[P_SUSTAIN] = init.sustain;
		knob[P_VOLUME] = init.volume;
		knob[P_MODULATION] = init.modulation ? 1.f : 0.f;
		knob[P_TUNING] = init.tuning;
		for (auto& pad : padKeys)
			for (int8_t& k : pad)
				k = -1;
		stripRest = push::stripValue(8192);
	}

	/// A sound of kPresets; the Tuning stays the hand's.
	void loadPreset(int i) {
		if (i < 0 || i >= kPresetCount)
			return;
		const Preset& p = kPresets[i];
		for (int t = 0; t < kTabs; t++)
			knob[P_CONTRA_BASS + t] = p.tab[t];
		knob[P_BASS_VOLUME] = p.bass;
		knob[P_CRESCENDO] = p.crescendo;
		knob[P_SUSTAIN] = p.sustain;
		knob[P_VOLUME] = solina::Controls().volume;
		knob[P_MODULATION] = p.ensemble;
	}

	void setSampleRate(float sr) {
		// The engine starts again with every key up; what is held goes down again
		// at the next sample.
		if (sr != engine.sampleRate)
			engine.setSampleRate(sr);
	}

	// --- keys ---------------------------------------------------------------------
	static bool onKeyboard(int note) { return note >= kLowestKey && note <= kHighestKey; }
	bool on(int param) const { return knob[param] > 0.5f; }

	/// The key comes up in the engine now, unless the panel or a cable holds it.
	void lift(int key) {
		if (!((others >> key) & 1))
			engine.setKey(key, false);
	}
	void keyOn(int key) {
		if (latchedKey[key]) {  // struck again under the latch: it is the pad's now
			latchedKey[key] = false;
			refs[key]--;
			lift(key);          // and a new key for the instrument
		}
		refs[key]++;
	}
	void keyOff(int key) {
		if (refs[key] == 0)
			return;
		if (--refs[key] == 0)
			lift(key);
	}
	void releaseLatched() {
		for (int k = 0; k < kPanelKeys; k++)
			if (latchedKey[k]) {
				latchedKey[k] = false;
				keyOff(k);
			}
	}
	bool anyPadDown() const {
		for (bool d : padDown)
			if (d)
				return true;
		return false;
	}

	/// The MIDI note of a keyboard pad, -1 when it is off the 49 keys.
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
				// Released: the pedal springs back open, unless Shift keeps it
				// where it is (as MORPH on the TR-1000).
				if (!e.down && stripTouched && !c.shift)
					pedal = 1.f;
				stripTouched = e.down;
				break;
			case T::Strip:
				// The strip reports its rest position when the finger leaves it:
				// that one is not a gesture.
				if (stripTouched && std::fabs(e.strip - stripRest) > 1e-4f)
					pedal = e.strip < 0.f ? 0.f : (e.strip > 1.f ? 1.f : e.strip);
				break;
			case T::LowerButton:
				if (e.down)
					lowerDown(e.index);
				break;
			case T::Encoder: {
				int i = static_cast<int>(e.encoder);
				if (i >= push::kEncoders || kEncoderParam[i] < 0)
					break;
				int id = kEncoderParam[i];
				machine::KnobDef k{"", 0.f, 1.f, 0.f, false};
				if (id == P_TUNING) {
					k.min = -kTuningRange;
					k.max = kTuningRange;
				}
				knob[id] = machine::nudge(k, knob[id], e.delta, c.shift);
				break;
			}
			case T::Button:
				if (e.button == push::Button::OctaveDown && e.down)
					octave = octave > -kMaxOctave ? octave - 1 : octave;
				else if (e.button == push::Button::OctaveUp && e.down)
					octave = octave < kMaxOctave ? octave + 1 : octave;
				break;
			default:
				break;
		}
	}

	void lowerDown(int index) {
		if (index < kTabs)
			knob[index] = on(index) ? 0.f : 1.f;  // a tab, tipped
		else if (index == L_ENSEMBLE)
			knob[P_MODULATION] = on(P_MODULATION) ? 0.f : 1.f;
		else if (index == L_LATCH) {
			latch = !latch;
			if (!latch)
				releaseLatched();
		}
	}

	// --- front panel ------------------------------------------------------------
	/// The keys of the panel let go (a reset of the module, its menu).
	void releasePanelKeys() {
		panelMouseKey.store(-1, std::memory_order_relaxed);
		panelLatched.store(0, std::memory_order_relaxed);
	}

	/// The module was reset: nothing held, the pedal open. The params go back
	/// to their defaults by themselves.
	void reset() {
		releasePanelKeys();
		engine.reset();
		keyTaps.reset();
		for (int k = 0; k < kPanelKeys; k++) {
			refs[k] = 0;
			latchedKey[k] = false;
		}
		for (bool& d : padDown)
			d = false;
		latch = false;
		lastChord = theory::Chord();
		litRow = litCol = -1;
		pedal = 1.f;
		stripTouched = false;
	}

	/// The Push went to another instrument: the pads are released, what the
	/// latch keeps stays. A finger still on the strip is taken off it (the pedal
	/// opens); a pedal kept with Shift stays where it is.
	void releaseAll() {
		for (int row = 0; row < push::kPadRows; row++)
			for (int col = 0; col < push::kPadCols; col++)
				padRelease(row, col);
		if (stripTouched)
			pedal = 1.f;
		stripTouched = false;
		guide.release();
	}

	/// Keys the pads and the latch hold.
	uint64_t padMask() const {
		uint64_t m = 0;
		for (int k = 0; k < kPanelKeys; k++)
			if (refs[k] > 0)
				m |= uint64_t(1) << k;
		return m;
	}

	// --- audio --------------------------------------------------------------------
	Out process(const In& in, const Context&, bool voiceOn = true) {
		// Keys: the pads, the drawing and the cables, as the replica's module
		// hands its own to the engine.
		int mouse = panelMouseKey.load(std::memory_order_relaxed);
		uint64_t panel = panelLatched.load(std::memory_order_relaxed);
		if (mouse >= 0 && mouse < kPanelKeys)
			panel |= uint64_t(1) << mouse;
		uint64_t cable = in.cableKeys & kKeyMask;
		others = (panel | cable) & kKeyMask;
		uint64_t held = padMask();
		uint64_t down = held | others;
		for (int k = 0; k < kPanelKeys; k++)
			engine.setKey(k, (down >> k) & 1);
		uint64_t shown = (held | panel) & kKeyMask;
		if (shown != shownKeys.load(std::memory_order_relaxed))
			shownKeys.store(shown, std::memory_order_relaxed);
		if (cable != cabledKeys.load(std::memory_order_relaxed))
			cabledKeys.store(cable, std::memory_order_relaxed);

		solina::Controls ctl;
		ctl.contraBass = on(P_CONTRA_BASS);
		ctl.cello = on(P_CELLO);
		ctl.viola = on(P_VIOLA);
		ctl.violin = on(P_VIOLIN);
		ctl.trumpet = on(P_TRUMPET);
		ctl.horn = on(P_HORN);
		ctl.modulation = on(P_MODULATION);
		ctl.bassVolume = knob[P_BASS_VOLUME];
		ctl.crescendo = knob[P_CRESCENDO];
		ctl.sustain = knob[P_SUSTAIN];
		ctl.volume = knob[P_VOLUME];
		ctl.tuning = knob[P_TUNING];
		// A cable in the pedal jack is the pedal; without one, the strip is.
		pedalCabled = in.pedalPatched;
		ctl.pedal = in.pedalPatched ? in.pedal * 0.1f : pedal;
		pedalNow = ctl.pedal;
		guide.advance(1.f / engine.sampleRate);
		// The patch bay, as the replica's module hands it to the engine.
		ctl.violaLevel = in.violaLevel;
		ctl.violinLevel = in.violinLevel;
		ctl.trumpetLevel = in.trumpetLevel;
		ctl.hornLevel = in.hornLevel;
		ctl.celloLevel = in.celloLevel;
		ctl.contraLevel = in.contraLevel;
		ctl.amp = in.amp;
		ctl.sustainCv = in.sustainCv;
		ctl.crescendoCv = in.crescendoCv;
		ctl.pitch = in.pitch;
		ctl.ensembleIn = in.ensembleIn;
		ctl.modulationCv = in.modulationCv;
		ctl.modulationGate = in.modulationGate;
		ctl.chorusRate = in.chorusRate;
		ctl.tremoloRate = in.tremoloRate;
		ctl.allSections = in.allSections;
		ctl.linesOn = in.linesOn;

		Out out;
		engine.process(ctl, out);
		if (in.keyTaps)
			keyTaps.update(engine);
		if (!voiceOn) {
			// The keys still give their trigger, their gate and their envelopes:
			// only the sound is cut, on the outputs and on the taps that carry it.
			out.high = out.low = out.left = out.right = 0.f;
			out.dry = out.wet = out.raw[0] = out.raw[1] = 0.f;
			for (float& v : out.line)
				v = 0.f;
			for (float& v : out.section)
				v = 0.f;
		}
		return out;
	}

	// --- Push view ----------------------------------------------------------------
	void tabsText(char* buf, size_t size) const {
		buf[0] = 0;
		size_t n = 0;
		int count = 0;
		for (int i = 0; i < kTabs; i++)
			count += on(i);
		// All six fill a block of the display: no spaces then, so that a gap is
		// left before the next block.
		const char* gap = count < kTabs ? " " : "";
		for (int i = 0; i < kTabs; i++)
			if (on(i) && n + 3 < size)
				n += static_cast<size_t>(std::snprintf(buf + n, size - n, "%s%s", n ? gap : "", kTabNames[i]));
		if (!n)
			std::snprintf(buf, size, "no tab");
	}

	void render(core::Canvas& cv, const Context& c) const {
		using push::PushColor;
		using push::Led;
		using push::ButtonColor;
		for (int row = 0; row < kKeyRows; row++)
			for (int col = 0; col < push::kPadCols; col++) {
				int degree = theory::floorMod(col + kRowDegrees * row, c.scale->size);
				int note = keyNote(row, col, c);
				if (note < 0) {  // off the 49 keys
					cv.setPad(row, col, PushColor::Off);
					continue;
				}
				int key = note - kLowestKey;
				// The bass section: the keys Contra Bass and Cello listen to.
				PushColor hue = key < solina::kBassKeys ? kBassHue : kHue;
				cv.setPad(row, col, engine.down[key] ? PushColor::White : degree == 0 ? hue
				                  : theory::isThirdOrFifth(*c.scale, degree) ? push::dim(hue) : PushColor::DarkGrey);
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

		auto sw = [&](int i, bool lit, ButtonColor color) { cv.setLower(i, lit ? color : ButtonColor::Amber, lit ? Led::Full : Led::Dim); };
		// The tabs are red on the instrument.
		for (int i = 0; i < kTabs; i++)
			sw(i, on(i), ButtonColor::Red);
		sw(L_ENSEMBLE, on(P_MODULATION), ButtonColor::Yellow);
		sw(L_LATCH, latch, ButtonColor::Green);
		// The scene buttons stay dark: the instrument has no memory.
		machine::drawHeld(cv, push::Button::Shift, c.shift);
		machine::drawHeld(cv, push::Button::OctaveDown, octave < 0);
		machine::drawHeld(cv, push::Button::OctaveUp, octave > 0);

		char buf[40];
		cv.setBlock(0, 0, latch ? "Solina  latch" : "Solina");
		tabsText(buf, 18);
		cv.setBlock(0, 1, buf);
		cv.setBlock(0, 2, on(P_MODULATION) ? "ensemble on" : "ensemble off");
		if (pedalCabled)
			std::snprintf(buf, sizeof(buf), "oct %+d ped cable", octave);
		else
			std::snprintf(buf, sizeof(buf), "oct %+d ped %d%%", octave, static_cast<int>(std::lround(pedal * 100.f)));
		cv.setBlock(0, 3, buf);
		for (int i = 0; i < push::kEncoders; i++) {
			int id = kEncoderParam[i];
			if (id < 0)
				continue;
			cv.setColumn(1, i, kEncoderLabels[i]);
			if (id == P_TUNING)  // semitones
				std::snprintf(buf, sizeof(buf), "%+.2f", knob[id]);
			else
				std::snprintf(buf, sizeof(buf), "%.1f", knob[id] * 10.f);
			cv.setColumn(2, i, buf);
		}
		// The pedal is closed: that is why nothing is heard.
		if (pedalNow < kPedalClosed)
			push::writeField(cv.lines[0] + 2 * push::kDisplayBlockWidth,
			                 pedalCabled ? "PEDAL CLOSED (cable): no sound" : "PEDAL CLOSED: no sound - strip up",
			                 2 * push::kDisplayBlockWidth);
		guide.apply(cv, c.shift, [&](core::Legend& l, bool shiftLayer) { legend(l, shiftLayer); });
	}

	/// The names of the buttons (Select held, Shift held: core/Guide.hpp). The
	/// scene buttons do nothing: the instrument has no memory.
	void legend(core::Legend& l, bool shiftLayer) const {
		if (shiftLayer) {
			l.setHint("SHIFT while the strip is released = the pedal stays where it is");
			return;
		}
		static const char* const kNames[kTabs] = {"CONTRA B", "CELLO", "VIOLA", "VIOLIN", "TRUMPET", "HORN"};
		for (int i = 0; i < kTabs; i++)
			l.setLower(i, kNames[i], on(i) ? "on" : "off");
		l.setLower(L_ENSEMBLE, "ENSEMBLE", on(P_MODULATION) ? "on" : "off");
		l.setLower(L_LATCH, "LATCH", latch ? "on" : "off");
		l.setHint("strip = pedal, opens when released (SHIFT: stays)  scene = note loop");
	}

	void status(char* buf, size_t size) const {
		char tabs[18];
		tabsText(tabs, sizeof(tabs));
		char ped[16] = "";
		if (!pedalCabled && pedal < 0.995f)
			std::snprintf(ped, sizeof(ped), "  pedal %d%%", static_cast<int>(std::lround(pedal * 100.f)));
		std::snprintf(buf, size, "%s  %d keys%s%s", tabs, engine.held, latch ? "  latch" : "", ped);
	}
};

}  // namespace pushsolina
