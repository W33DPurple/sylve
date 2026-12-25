// The String Ensemble from its keys to its output jacks [SD p.6, signal flow
// diagram, and p.7, schematic diagram].
//
//   tones (Tones.hpp) -> one gate per key and per footage -> register circuit
//   (VIOLA 8', VIOLIN 4', TRUMPET and HORN from the 8'), together with
//   lowest of the 20 bass keys -> CELLO 8', CONTRA BASS 16', -> amplifier
//   controlled by CRESCENDO -> 12.6 kHz filter -> three delay lines or none
//   (MODULATION) -> output amplifier -> VOLUME -> HIGH and LOW outputs
//
// --- A key (gate circuits 021.0001) ----------------------------------------
// A key connects a 15 uF capacitor (279) to the supply rail through 820 ohm
// (296): 12.3 ms. That capacitor opens two gates of a TDA0470 through 100k
// each, one for the 8' tone and one for the 4' tone of the key. When the key
// is let go the capacitor empties
//   - through a diode and 5k6 (345, 394) into the SUSTAIN LENGTH rail, down to
//     the voltage the 10k control puts on that rail: 84 ms;
//   - and, slowly, through the two 100k of the gates: 0.75 s (est.: the input
//     of a TDA0470 gate is taken as a short to its bias).
// So the control does not stretch the release: it sets from how high the slow
// tail starts. At 0 the note stops in a quarter of a second, at 10 it takes
// two seconds to cross the threshold of the gate.
// The gate itself is taken to open in proportion to that voltage above a
// threshold of 6 % (est.: one diode against a rail of about 10 V).
//
// --- A new key (sustain suppression trigger, crescendo control) -------------
// The current that charges the capacitor of a key that goes down crosses 47
// ohm (431) and trips a comparator (709, 427). Its pulse
//   - is the TRIGGER OUTPUT (10n and 100k: 1 ms) and, with the keys held, the
//     GATE OUTPUT;
//   - pulls the sustain rail to its lowest (diode 434), which cuts the tails
//     of the notes already let go while it lasts: 40 ms here (est.);
//   - empties the crescendo capacitor (22 uF, 168) through TR9 and 100 ohm.
// That capacitor charges again through the CRESCENDO control (25k log) and
// 5k6 from a rail clamped at 15 V: 25k * 22 uF = 0.55 s. The wiper of the
// control goes to the amplifier (709, 60, with TR3 as its variable resistor):
// at one end it sees the clamped rail (no crescendo), at the other the
// capacitor. The amplifier is common to all the keys: every new key starts the
// swell again for everything that sounds.
// The gain is taken to follow the wiper voltage in proportion (est.).
//
// --- Register circuit 003.3016 ----------------------------------------------
// The gates come out in groups of ten keys, five groups per footage. Each
// group goes through a diode into 10k || C, then a series resistor to a bus:
//          8' (viola)                    4' (violin)
//   8-5  18n, 5k6: 1450 Hz, 0.391    4-5  68n, 5k6:  412 Hz, 0.327  (lowest ten keys)
//   8-4  12n, 8k2: 2054 Hz, 0.355    4-4  47n, 8k2:  553 Hz, 0.294
//   8-3  10n, 10k: 2387 Hz, 0.334    4-3  22n, 5k6: 1177 Hz, 0.399
//   8-2  4n7, 12k: 4925 Hz, 0.313    4-2  10n, 8k2: 2449 Hz, 0.363
//   8-1  2n2, 18k: 9817 Hz, 0.263    4-1  5n6, 10k: 4238 Hz, 0.341
// (cutoff with the load of the bus across the 10k, and level on the bus).
//   VIOLA:  buses 8-5/8-4 through 180n (66 Hz) and 8-3..8-1 through 270n
//           (42 Hz), 10k each, then 6k8 into the mixing node (5k6 || 2k2 =
//           1579 ohm): 0.0859.
//   VIOLIN: buses 4-5/4-4 through 47n (310 Hz) and 10k || 4n7 (rising from
//           3.4 kHz): 0.136; buses 4-3..4-1 through 47n (263 Hz) and
//           18k || 1n (rising from 8.8 kHz): 0.081.
//   TRUMPET and HORN: the two 8' buses through 120k each into two transistor
//           stages (TR4, TR5) whose feedback the HORN switch changes. Their
//           response was not worked out from the sheet: a low-pass at 5.3 kHz
//           (10n against about 3k) for the trumpet, a resonant low-pass at
//           700 Hz for the horn, and both levels, are (est.).
//
// --- Bass circuit 003.3015 ---------------------------------------------------
// The lowest key held among the first twenty selects its tone ("low-tone
// selection circuit"), a clipper squares it and a flip-flop halves it: 8' and
// 16'. Register: 6n8 (CELLO) or 10n (CONTRA BASS) into 100k || 100k, a diode,
// 10k: spikes of 0.34 and 0.5 ms; then a Sallen-Key low-pass, 47k, 47k, 47n,
// 5n6: 209 Hz, Q 1.45; VOLUME BASS (5k); 10k and 220n into the mixing node.
// Its own sustain capacitor is 22 uF (29); the times and the level against the
// strings are (est.).
#pragma once
#include "../../core/FastMathD.hpp"  // (corrlis) per sample: the library's floats without its x87
#include "Ensemble.hpp"
#include "Tones.hpp"

namespace solina {

static constexpr int kGroups = 5;
static constexpr float kGroup8Hz[kGroups] = {1450.f, 2054.f, 2387.f, 4925.f, 9817.f};
static constexpr float kGroup8Level[kGroups] = {0.391f, 0.355f, 0.334f, 0.313f, 0.263f};
static constexpr float kGroup4Hz[kGroups] = {412.f, 553.f, 1177.f, 2449.f, 4238.f};
static constexpr float kGroup4Level[kGroups] = {0.327f, 0.294f, 0.399f, 0.363f, 0.341f};
static constexpr float kViolaNode = 0.0859f;
static constexpr float kViolinLowNode = 0.1364f, kViolinHighNode = 0.0807f;
static constexpr float kBassNode = 0.1364f;
static constexpr float kBrassNode = 0.067f;      // 22k into the node
// The VIOLA and VIOLIN tabs are switches in series with their branch (V8-Va,
// V4-Vn): a branch whose tab is up is not on the mixing node at all, and one
// whose tab is down loads the node for the other. Seen from the node the
// viola branch is 6k8 plus its two 10k arms, each behind its bus: about 14k;
// the violin branch is its 10k and 18k arms, each behind its bus: about 9k
// (tools/derive.py). With both tabs down each voice is that much weaker than
// alone: the two together are 1 dB under the sum of the two alone.
// Taken resistive (est.): above a few kHz the 4n7 and 1n across the arms of
// the violin make its branch lower still, which would also dull the viola a
// little; that is not reproduced.
// The bass branch has no switch after its control and is always on the node;
// the brass goes through its own pre-amplifier (TR6) and does not load it.
static constexpr float kNodeOhm = 1579.f;        // 5k6 || 2k2
static constexpr float kViolaBranchOhm = 14e3f, kViolinBranchOhm = 9e3f;
static constexpr float kNodeBoth = 1.f / kNodeOhm + 1.f / kViolaBranchOhm + 1.f / kViolinBranchOhm;
static constexpr float kViolaLoaded = (1.f / kNodeOhm + 1.f / kViolaBranchOhm) / kNodeBoth;    // 0.864
static constexpr float kViolinLoaded = (1.f / kNodeOhm + 1.f / kViolinBranchOhm) / kNodeBoth;  // 0.912
static constexpr float kBrassGain = 1.3f;        // TR4 and TR5 (est.)
static constexpr float kHornGain = 1.35f;         // (est.)
static constexpr float kBassLevel = 1.6f;        // clipped square against a gated spike (est.)

static constexpr float kKeyAttack = 820.f * 15e-6f;
static constexpr float kReleaseFast = 5600.f * 15e-6f;
static constexpr float kReleaseSlow = 50e3f * 15e-6f;
static constexpr float kGateThreshold = 0.06f;
static constexpr float kSuppress = 0.04f;
static constexpr float kCrescendo = 25e3f * 22e-6f;
static constexpr float kCrescendoDump = 100.f * 22e-6f;
static constexpr float kCrescendoPulse = 5600.f * 680e-9f;
static constexpr float kTriggerPulse = 100e3f * 10e-9f;
static constexpr float kCelloTau = 6.8e-9f * 50e3f, kContraTau = 10e-9f * 50e3f;
static constexpr float kBassHz = 208.7f, kBassQ = 1.45f;
static constexpr float kBassAttack = 0.005f;                       // (est.)
static constexpr float kBassReleaseMin = 0.05f, kBassReleaseMax = 0.6f;   // (est.)

// Volts at the HIGH output for one unit of the mixing node.
// How loud the instrument is. The voices are added passively on one node,
// every key of every voice that is down adds to it, and nothing after it
// limits: the output amplifier (741, gain 1 + 68k / 10k, on +/-15 V) comes
// before VOLUME and the HIGH output is given as 5 V peak to peak [SD p.1],
// so that amplifier works 14 dB under its rails. A full registration with a
// chord is therefore several times louder than one voice, and the scale has
// to leave room for it. It is set (est.) so that, with VOLUME as the module
// comes up, a chord of five keys with VIOLA, VIOLIN, TRUMPET and both basses
// peaks near 8 V with the ensemble and just under 10 V without, where a chord
// of five keys of one voice peaks between 2 and 4.5 V.
static constexpr float kOutputVolts = 66.f;
// LOW output: 1.5 V against 5 V peak to peak [SD p.1, technical data].
static constexpr float kLowOutput = 0.3f;

// --- The patch points of Rack -------------------------------------------------
// Taps of what goes into the mixing node, before the tabs: volts for one unit
// of the node, the scale of the HIGH output with VOLUME at 10.
static constexpr float kSectionVolts = kOutputVolts;
// Taps of the two gate buses before the register circuit: volts for one key
// fully open, whose spike is 1 high (about 5 V for a chord of five keys). The
// spikes all point the same way: this tap is not centred on 0 V.
static constexpr float kRawVolts = 1.2f;
// Control voltages: 10 V for an envelope or a gain at its top, 5 V for the
// peak of an oscillator of the ensemble.
static constexpr float kEnvVolts = 10.f, kLfoVolts = 5.f;
// The two rate cables of the ensemble: so many octaves each way at most.
static constexpr float kRateOctaves = 5.f;
// The PITCH cable: so many volts (octaves) each way at most; with TUNING the
// master oscillator stays within one octave of A = 440 Hz.
static constexpr float kPitchVolts = 1.f;
enum Section { SEC_VIOLA, SEC_VIOLIN, SEC_TRUMPET, SEC_HORN, SEC_BASS, SEC_COUNT };

/** The panel. Sliders run from 0 to 1. */
struct Controls {
	bool viola = false, violin = true, trumpet = false, horn = false;
	bool cello = true, contraBass = false;
	bool modulation = true;
	float volume = 0.8f, bassVolume = 0.7f;
	float crescendo = 0.f, sustain = 0.4f;
	float tuning = 0.f;      // semitones
	float pedal = 1.f;       // expression pedal, 1 = fully open

	// --- The patch points of Rack. As they are here, nothing is patched and
	// the engine plays what it played before they existed. ---
	// A gain on each voice, 0..1, after its tab: the tab still has to be down
	// (and HORN still takes the place of TRUMPET). 1 = no cable.
	float violaLevel = 1.f, violinLevel = 1.f, trumpetLevel = 1.f, hornLevel = 1.f;
	float celloLevel = 1.f, contraLevel = 1.f;
	// A second gain on the amplifier that CRESCENDO controls, in front of the
	// ensemble, 0..1. 1 = no cable.
	float amp = 1.f;
	// Volts added to a slider, 0.1 per volt (10 V is its whole travel).
	float sustainCv = 0.f, crescendoCv = 0.f;
	// Volts on the master oscillator, 1 V per octave, +/-1 V, added to TUNING.
	float pitch = 0.f;
	// Volts into the ensemble with the sound of the instrument (in front of
	// the 12.6 kHz filter and the three lines): kOutputVolts for one unit of
	// the node, so that it comes out as it went in with VOLUME at 10.
	float ensembleIn = 0.f;
	// A gate on the ensemble: patched, it stands in for the MODULATION switch.
	bool modulationCv = false;
	float modulationGate = 0.f;
	// V/oct on the rate of the two oscillators of the ensemble, +/-5 octaves.
	float chorusRate = 0.f, tremoloRate = 0.f;
	// A cable is on RAW or SECTIONS: the 8' and the 4' are both made, whatever
	// the tabs say.
	bool allSections = false;
	// A cable is on WET, LINES or an oscillator of the ensemble: the lines run
	// with MODULATION off too.
	bool linesOn = false;
};

struct Out {
	float high = 0.f, low = 0.f;
	float left = 0.f, right = 0.f;
	bool gate = false, trigger = false;

	// --- Taps, in volts: read by the module, never by the sound ---
	// The sound in front of the ensemble and what the three lines make of it,
	// all at the level of the HIGH output (VOLUME and the pedal act on them).
	float dry = 0.f, wet = 0.f, line[3] = {};
	// What each voice sends to the mixing node, before its tab and its level:
	// see Section. kSectionVolts for one unit of the node.
	float section[SEC_COUNT] = {};
	// The 8' and the 4' buses before the register circuit, kRawVolts per key.
	float raw[2] = {};
	// 0..10 V: the gate of the key that is the most open; the gain of the
	// amplifier of CRESCENDO.
	float env = 0.f, swell = 0.f;
	// +/-5 V: the two oscillators of the ensemble, chorus (0.75 Hz) and
	// tremolo (6.3 Hz).
	float lfo[2] = {};
};

/** A slider moved by a control voltage: 10 V is its whole travel. */
inline float withCv(float slider, float volts) {
	return clampf(slider + 0.1f * clampf(sanitize(volts), -12.f, 12.f), 0.f, 1.f);
}

/** Key (0 = the lowest C) for a pitch in volts, 0 V = middle C. The
instrument has 49 notes and nothing between them: the pitch is rounded to a
semitone and brought into the keyboard by octaves. */
inline int keyOfVolts(float volts) {
	int note = 60 + (int) std::lround(clampf(sanitize(volts), -10.f, 10.f) * 12.f);
	while (note < kLowestNote)
		note += 12;
	while (note > kLowestNote + kKeys - 1)
		note -= 12;
	return note - kLowestNote;
}

struct Engine {
	float sampleRate = 48000.f;
	ToneGenerator tones;
	Ensemble ensemble;

	bool down[kKeys] = {};
	float env[kKeys] = {};
	int held = 0;
	// What a new key starts.
	float suppress = 0.f, dump = 0.f, trigger = 0.f;
	float swell = 1.f;          // the crescendo capacitor, 0..1

	OnePole group8[kGroups], group4[kGroups];
	OnePole violaLowHp, violaHighHp, violinLowHp, violinHighHp;
	Lead violinLowLead, violinHighLead;
	OnePole trumpetLp, brassHp;
	Biquad hornLp;
	Biquad bassLp;
	OnePole bassHp;
	float bassEnv = 0.f;
	int bassKey = 0;
	OnePole dcBlock;

	float attackCoef = 0.f, fastCoef = 0.f, slowCoef = 0.f, swellCoef = 0.f, dumpCoef = 0.f;
	float bassAttackCoef = 0.f;
	float tuning = 1e9f;
	bool modulationHigh = false;   // the ENS ON cable, after its Schmitt trigger

	Engine() {
		expTable();  // (corrlis) made here, not on the audio thread
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		sampleRate = clampf(sr, 8000.f, 768000.f);
		float dt = 1.f / sampleRate;
		tones.setSampleRate(sampleRate);
		ensemble.setSampleRate(sampleRate);
		for (int g = 0; g < kGroups; g++) {
			group8[g].set(kGroup8Hz[g], sampleRate);
			group4[g].set(kGroup4Hz[g], sampleRate);
		}
		violaLowHp.set(66.f, sampleRate);
		violaHighHp.set(42.f, sampleRate);
		violinLowHp.set(310.f, sampleRate);
		violinHighHp.set(263.f, sampleRate);
		// 10k || 4n7 into 1579 ohm: zero 3386 Hz, pole 24.8 kHz; 18k || 1n:
		// zero 8842 Hz, pole 110 kHz (held under the Nyquist frequency).
		violinLowLead.set(3386.f, 24830.f, sampleRate);
		violinHighLead.set(8842.f, 109700.f, sampleRate);
		trumpetLp.set(5300.f, sampleRate);
		brassHp.set(65.f, sampleRate);       // 100n into 22k + the node
		hornLp.setLowpass(700.f, 1.2f, sampleRate);
		bassLp.setLowpass(kBassHz, kBassQ, sampleRate);
		bassHp.set(55.f, sampleRate);        // 220n into 10k + the node + the control
		dcBlock.set(7.f, sampleRate);        // 47 uF into the amplifier, 1 uF after the lines
		attackCoef = lagCoef(kKeyAttack, dt);
		fastCoef = lagCoef(kReleaseFast, dt);
		slowCoef = lagCoef(kReleaseSlow, dt);
		swellCoef = lagCoef(kCrescendo, dt);
		dumpCoef = lagCoef(kCrescendoDump, dt);
		bassAttackCoef = lagCoef(kBassAttack, dt);
		reset();
	}

	void reset() {
		tones.reset();
		ensemble.reset();
		for (int k = 0; k < kKeys; k++) {
			down[k] = false;
			env[k] = 0.f;
		}
		held = 0;
		suppress = dump = trigger = 0.f;
		swell = 1.f;
		for (int g = 0; g < kGroups; g++) {
			group8[g].reset();
			group4[g].reset();
		}
		violaLowHp.reset();
		violaHighHp.reset();
		violinLowHp.reset();
		violinHighHp.reset();
		violinLowLead.reset();
		violinHighLead.reset();
		trumpetLp.reset();
		brassHp.reset();
		hornLp.reset();
		bassLp.reset();
		bassHp.reset();
		dcBlock.reset();
		bassEnv = 0.f;
		bassKey = 0;
		modulationHigh = false;
	}

	/** How far the gate of a key is open, 0..1. */
	float opening(int key) const {
		float open = (env[key] - kGateThreshold) * (1.f / (1.f - kGateThreshold));
		return open > 0.f ? open : 0.f;
	}

	/** A key goes down or comes up. */
	void setKey(int key, bool isDown) {
		if (key < 0 || key >= kKeys || down[key] == isDown)
			return;
		down[key] = isDown;
		held += isDown ? 1 : -1;
		if (isDown) {
			suppress = kSuppress;
			dump = kCrescendoPulse;
			trigger = kTriggerPulse;
		}
	}

	void releaseAll() {
		for (int k = 0; k < kKeys; k++)
			setKey(k, false);
	}

	/** A gain from a cable, 0..1. */
	static float unit(float v) {
		return clampf(sanitize(v), 0.f, 1.f);
	}
	/** A tap from inside the instrument: never more than the 12 V of a cable. */
	static float tap(float v) {
		return clampf(v, -12.f, 12.f);
	}

	static float softClip(float v) {
		// The output amplifier is a 741 on +/-15 V. On the instrument it is
		// never driven that far (see kOutputVolts); here it only catches what
		// a normal registration does not reach: straight up to 8 V, never
		// more than 12 V.
		float a = std::fabs(v);
		if (a <= 8.f)
			return v;
		float y = 8.f + 4.f * fastd::tanhF((a - 8.f) * 0.25f);
		return v < 0.f ? -y : y;
	}

	void process(const Controls& c, Out& out) {
		float dt = 1.f / sampleRate;
		float tune = clampf(sanitize(c.tuning), -12.f, 12.f);
		if (c.pitch != 0.f)
			tune = clampf(tune + 12.f * clampf(sanitize(c.pitch), -kPitchVolts, kPitchVolts), -12.f, 12.f);
		if (tune != tuning) {
			tuning = tune;
			if (c.pitch != 0.f)
				tones.retune(tune);
			else
				tones.setTuning(tune);
		}
		tones.advance();

		// --- What a new key started -----------------------------------------
		bool suppressing = suppress > 0.f;
		if (suppressing)
			suppress -= dt;
		if (dump > 0.f) {
			dump -= dt;
			swell -= swell * dumpCoef;
		}
		else {
			swell += (1.f - swell) * swellCoef;
		}
		out.trigger = trigger > 0.f;
		if (trigger > 0.f)
			trigger -= dt;
		out.gate = held > 0;

		// --- Keys and gates --------------------------------------------------
		// The two sliders that have a cable: the slider itself without it.
		float sustainSlider = c.sustainCv != 0.f ? withCv(c.sustain, c.sustainCv) : c.sustain;
		float crescendoSlider = c.crescendoCv != 0.f ? withCv(c.crescendo, c.crescendoCv) : c.crescendo;
		float sustain = suppressing ? 0.f : clampf(sanitize(sustainSlider), 0.f, 1.f);
		bool need8 = c.viola || c.trumpet || c.horn || c.allSections;
		bool need4 = c.violin || c.allSections;
		float bus8[kGroups] = {}, bus4[kGroups] = {};
		int lowest = -1;
		float top = 0.f;
		for (int k = 0; k < kKeys; k++) {
			float v = env[k];
			if (down[k]) {
				v += (1.f - v) * attackCoef;
				if (lowest < 0 && k < kBassKeys)
					lowest = k;
			}
			else {
				if (v <= 0.f)
					continue;
				if (v > sustain)
					v -= (v - sustain) * fastCoef;
				v -= v * slowCoef;
				if (v < kGateThreshold * 0.5f)
					v = 0.f;
			}
			env[k] = v;
			float open = (v - kGateThreshold) * (1.f / (1.f - kGateThreshold));
			if (open <= 0.f)
				continue;
			if (open > top)
				top = open;
			int g = k / 10;
			if (need8)
				bus8[g] += open * tones.wave(12 + k);
			if (need4)
				bus4[g] += open * tones.wave(24 + k);
		}

		// --- Register circuit -------------------------------------------------
		float f8[kGroups], f4[kGroups];
		for (int g = 0; g < kGroups; g++) {
			f8[g] = kGroup8Level[g] * group8[g].lowpass(bus8[g]);
			f4[g] = kGroup4Level[g] * group4[g].lowpass(bus4[g]);
		}
		float low8 = f8[0] + f8[1], high8 = f8[2] + f8[3] + f8[4];
		float low4 = f4[0] + f4[1], high4 = f4[2] + f4[3] + f4[4];
		float node = 0.f;
		// The filters run whatever the tabs say: the tabs come after them.
		float viola = kViolaNode * (violaLowHp.highpass(low8) + violaHighHp.highpass(high8));
		float violin = kViolinLowNode * violinLowLead.process(violinLowHp.highpass(low4))
			+ kViolinHighNode * violinHighLead.process(violinHighHp.highpass(high4));
		float brass = brassHp.highpass(low8 + high8);
		float trumpet = kBrassGain * trumpetLp.lowpass(brass);
		float horn = kHornGain * hornLp.process(brass);
		if (c.viola)
			node += viola * (c.violin ? kViolaLoaded : 1.f) * unit(c.violaLevel);
		if (c.violin)
			node += violin * (c.viola ? kViolinLoaded : 1.f) * unit(c.violinLevel);
		if (c.horn)
			node += kBrassNode * horn * unit(c.hornLevel);       // the HORN tab also closes the trumpet's contact
		else if (c.trumpet)
			node += kBrassNode * trumpet * unit(c.trumpetLevel);
		out.raw[0] = kRawVolts * (bus8[0] + bus8[1] + bus8[2] + bus8[3] + bus8[4]);
		out.raw[1] = kRawVolts * (bus4[0] + bus4[1] + bus4[2] + bus4[3] + bus4[4]);
		out.section[SEC_VIOLA] = tap(kSectionVolts * viola);
		out.section[SEC_VIOLIN] = tap(kSectionVolts * violin);
		out.section[SEC_TRUMPET] = tap(kSectionVolts * kBrassNode * trumpet);
		out.section[SEC_HORN] = tap(kSectionVolts * kBrassNode * horn);
		out.env = kEnvVolts * std::min(top, 1.f);

		// --- Bass ----------------------------------------------------------------
		if (lowest >= 0) {
			bassKey = lowest;
			bassEnv += (1.f - bassEnv) * bassAttackCoef;
		}
		else if (bassEnv > 0.f) {
			float release = kBassReleaseMin + (kBassReleaseMax - kBassReleaseMin) * clampf(sanitize(sustainSlider), 0.f, 1.f);
			bassEnv -= bassEnv * lagCoef(suppressing ? kBassReleaseMin : release, dt);
			if (bassEnv < 1e-4f)
				bassEnv = 0.f;
		}
		float bass = 0.f;
		if (bassEnv > 0.f) {
			if (c.cello)
				bass += tones.pulse(12 + bassKey, kCelloTau) * unit(c.celloLevel);
			if (c.contraBass)
				bass += tones.pulse(bassKey, kContraTau) * unit(c.contraLevel);
		}
		float bassVolume = clampf(sanitize(c.bassVolume), 0.f, 1.f);
		bass = bassLp.process(kBassLevel * bassEnv * bass);
		float bassNode = kBassNode * bassHp.highpass(bass);
		node += bassNode * bassVolume * bassVolume;
		out.section[SEC_BASS] = tap(kSectionVolts * bassNode);

		// --- Amplifier, lines, output ----------------------------------------------
		float crescendo = clampf(sanitize(crescendoSlider), 0.f, 1.f);
		float gain = 1.f - crescendo + crescendo * swell;
		float x = dcBlock.highpass(node) * gain * unit(c.amp);
		float dry = x;
		if (c.ensembleIn != 0.f)
			x += clampf(sanitize(c.ensembleIn), -12.f, 12.f) * (1.f / kOutputVolts);

		// ENS ON: Schmitt trigger, 0.1 V / 1 V.
		bool modulation = c.modulation;
		if (c.modulationCv) {
			float g = sanitize(c.modulationGate);
			modulationHigh = modulationHigh ? g > 0.1f : g >= 1.f;
			modulation = modulationHigh;
		}
		else {
			modulationHigh = false;
		}
		ensemble.chorusSpeed = c.chorusRate != 0.f ? fastd::exp2F(clampf(sanitize(c.chorusRate), -kRateOctaves, kRateOctaves)) : 1.f;
		ensemble.tremoloSpeed = c.tremoloRate != 0.f ? fastd::exp2F(clampf(sanitize(c.tremoloRate), -kRateOctaves, kRateOctaves)) : 1.f;
		ensemble.keep = c.linesOn;
		float sum, left, right;
		ensemble.process(x, modulation, sum, left, right);

		float volume = clampf(sanitize(c.volume), 0.f, 1.f);
		float level = kOutputVolts * volume * volume * clampf(sanitize(c.pedal), 0.f, 1.f);
		out.dry = softClip(dry * level);
		float wet = 0.f;
		for (int i = 0; i < 3; i++) {
			out.line[i] = softClip(ensemble.tapLine[i] * level);
			wet += ensemble.tapLine[i];
		}
		out.wet = softClip(wet * (1.f / 3.f) * level);
		out.swell = kEnvVolts * gain;
		out.lfo[0] = kLfoVolts * ensemble.tapLfo[0];
		out.lfo[1] = kLfoVolts * ensemble.tapLfo[1];
		out.high = softClip(sum * level);
		out.low = kLowOutput * out.high;
		out.left = softClip(left * level);
		out.right = softClip(right * level);
	}
};

/** The keys that sound, each on a channel of its own, for three polyphonic
cables: gate, pitch and envelope. A key keeps its channel from the moment it
goes down until its gate has closed again; a new key takes the lowest channel
that is free, or the one whose note has died down the most. The number of
channels only grows (up to 16), so that what follows keeps its voices. Not part
of the sound: the module only runs it while one of the three cables is there. */
struct KeyTaps {
	static constexpr int kChannels = 16;
	int key[kChannels];        // the key on the channel, -1 when it is free
	int last[kChannels] = {};  // the last key it had: its pitch stays
	int channelOf[kKeys];
	int channels = 1;

	KeyTaps() {
		reset();
	}

	void reset() {
		for (int ch = 0; ch < kChannels; ch++) {
			key[ch] = -1;
			last[ch] = 24;
		}
		for (int k = 0; k < kKeys; k++)
			channelOf[k] = -1;
		channels = 1;
	}

	void update(const Engine& e) {
		for (int ch = 0; ch < kChannels; ch++) {
			int k = key[ch];
			if (k >= 0 && !e.down[k] && e.env[k] <= 0.f) {
				channelOf[k] = -1;
				key[ch] = -1;
			}
		}
		for (int k = 0; k < kKeys; k++) {
			if (!e.down[k] || channelOf[k] >= 0)
				continue;
			int best = -1;
			for (int ch = 0; ch < kChannels && best < 0; ch++)
				if (key[ch] < 0)
					best = ch;
			if (best < 0) {
				// Sixteen notes are ringing: the faintest one that was let go.
				for (int ch = 0; ch < kChannels; ch++) {
					if (e.down[key[ch]])
						continue;
					if (best < 0 || e.env[key[ch]] < e.env[key[best]])
						best = ch;
				}
				if (best < 0)
					continue;   // sixteen keys are down: this one has no channel
				channelOf[key[best]] = -1;
			}
			key[best] = last[best] = k;
			channelOf[k] = best;
			if (best + 1 > channels)
				channels = best + 1;
		}
	}

	/** 0 or 10 V. */
	float gate(int ch, const Engine& e) const {
		return key[ch] >= 0 && e.down[key[ch]] ? 10.f : 0.f;
	}
	/** 1 V/oct, 0 V = middle C, at the pitch of the key (8'), with TUNING. */
	float pitch(int ch, const Engine& e) const {
		return (float) (kLowestNote + last[ch] - 60) * (1.f / 12.f) + e.tones.tuning * (1.f / 12.f);
	}
	/** 0..10 V: how far the gate of the key is open. */
	float envelope(int ch, const Engine& e) const {
		return key[ch] >= 0 ? kEnvVolts * e.opening(key[ch]) : 0.f;
	}
};

}  // namespace solina
