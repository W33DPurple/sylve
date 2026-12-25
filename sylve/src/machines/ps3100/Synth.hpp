// The PS-3100 as a whole: the keyboard, the twelve oscillators and their
// dividers, the 48 keys, what follows their mixture, the sources of control
// voltage and the built-in patch that ties them together. Free of <rack.hpp>.
//
// The built-in patch [Manual 2-2, fig. 33; Sch p23, the diagram printed on the
// patch panel]. A plug in a jack takes the place of what is written after
// "else":
//   MG1 (the chosen waveform) -> S/H IN, else the plug
//   S/H or MG1 (switch) -> modulation VCA -> "MG1 OUT" jack, the MG1 INT knob
//       of the signal generators, the MG1 INT knob of the filters, the
//       amplitude modulator
//   MVCA jack -> gain of the modulation VCA, else full
//   MG2 -> PWM INT knob, else the PWM jack; MG2 -> the resonators ("by MG2")
//   general envelope generator, switchable output -> the GEG or EXT INT knobs
//       of the signal generators (else the f jack) and of the filters (else
//       the fc jack)
//   general envelope generator, 0 to +5 V output -> VCA 1, else the VCA1 jack
//   voltage processor 1 -> VCA 2, else the VCA2 jack
//   the keyboard -> trigger of the general envelope generator (KBD TRIG
//       SELECT), and the TRIG IN jack beside it
// The control wheel and the momentary switch are wired to nothing but their
// jacks.
//
// Pitch. One exponential converter for the whole instrument [Sch p2, KLM-62D,
// X-1214]: COARSE (R402 820k), FINE (R403 4.7M) and the two modulation inputs
// (100k each, 100k back, then 5.1k over 100 ohm: 19.2 mV per volt, about one
// octave) make one voltage that feeds the twelve current sinks, each through
// its TEMPERAMENT ADJUST pot. "The maximum input sensitivity for frequency
// modulation is a 1 octave variation per 1 volt input" [Manual33 1-1]: one
// octave per volt at INT 10 here. COARSE is +/- half an octave and FINE
// +/-100 cents [Manual33 1-1]. The N/R switch sends the modulation through
// the inverter of the same sheet. The twelve TEMPERAMENT knobs are marked -5
// to +5 without a unit; the tables of [Manual 1-1] ask for as much as -71
// cents: +/-100 cents here (est.).
//
// The keyboard in Rack. A key is one of 48 fixed notes: V/OCT is rounded to
// the nearest semitone, 0 V being the C twenty keys above the lowest F (C4
// on 8'), and a note outside the four octaves is played by the key of the
// same name in the nearest octave of the keyboard. What is left of the
// voltage after rounding is ignored: the machine cannot bend one note. It can
// bend all of them together: the f jack and its intensity knob.
//   A gate is a key held. The key is read one sample after the gate rises,
// for the sequencers that set the pitch one sample late. If the pitch moves
// to another semitone under a held gate, the first key is let go and the
// other pressed: each has its own envelope, so the new note always has its
// attack. Two channels on the same key are one key.
#pragma once
#include "../../core/FastMathD.hpp"  // (corrlis) per sample: the library's floats without its x87
#include "Key.hpp"
#include "Total.hpp"

namespace ps3100 {

static constexpr int kMaxChannels = 16;
static constexpr float kTemperCents = 100.f;      // (est.)
static constexpr float kCoarseOctaves = 0.5f;     // [Manual33 1-1]
static constexpr float kFineOctaves = 1.f / 12.f; // [Manual33 1-1]
static constexpr float kFmOctPerVolt = 1.f;       // [Manual33 1-1]
static constexpr float kKeyVolts = 5.f;           // one key, sawtooth: +/-5 V (Rack)
// The high-pass of the resonator board makes a sawtooth of +/-5 V peak at 8 V:
// what follows it is brought back to about +/-5.6 V for one key.
static constexpr float kFinalTrim = 0.7f;
static constexpr float kMultipleSeconds = 0.018f; // C203 0.068 uF, 270k [Sch p16]
static constexpr float kGateVolts = 10.f;
// DRIFT, added for Rack: how far the twelve oscillators wander at 10.
static constexpr float kDriftOffsetCents = 4.f, kDriftWanderCents = 5.f;

struct Params {
	float temper[12] = {};  // C, C#, ... B: -1..1
	int wave = WAVE_SAW;
	float pwmInt = 0.f, fine = 0.f, coarse = 0.f;
	int scale = 1;          // 16', 8', 4', 2'
	bool fmReverse = false, fmOn = false;
	float fmMg1 = 0.f, fmExt = 0.f;
	float cutoff = 1.f, peak = 0.f, filterBalance = 0.f, expand = 0.f;
	bool fcmOn = false;
	float fcmMg1 = 0.f, fcmExt = 0.f;
	float attack = 0.f, decay = 0.f, sustain = 1.f;
	int release = RELEASE_DAMPED;
	bool hold = false;
	float resoInt = 0.f, reso[3] = {0.5f, 0.5f, 0.5f};
	bool resoByMg2 = false;
	float resoExt = 0.f;
	float am = 0.f;
	bool amOn = false, ensemble = false, vca1On = false, vca2On = false;
	float volumeBalance = 0.f, finalVolume = 0.5f, phoneVolume = 0.5f, directVolume = 0.5f;
	int mg1Wave = MG1_TRI;
	float mg1Freq = 0.f, mg2Freq = 0.f;
	float shClock = 0.f;
	bool shSynchro = false, mvcaFromSh = false;
	int kbdTrig = 0;        // OFF, 1 .. 5 keys
	float gegDelay = 0.f, gegAttack = 0.f, gegRelease = 0.f;
	bool gegAuto = false, gegFalling = false;
	float vp1A = 0.f, vp1B = 0.f, vp2A = 0.f, vp2B = 0.f;  // -1..1 for -5..+5 V
	bool vp2FromVp1 = false;
	float wheel = 0.f;      // -1..1
	bool momentary = false;
	bool phaseReset = false;
	float drift = 0.f;
};

// The jacks of the patch panel.
enum InputId {
	IN_FREQ, IN_PWM, IN_FC, IN_ATTACK, IN_RELEASE, IN_PEAK, IN_VCA1, IN_VCA2,
	IN_MVCA, IN_SH, IN_MG1_FREQ, IN_GEG_TRIG, IN_VP1, IN_VP2, IN_JUNCTION,
	IN_COUNT
};
enum OutputId {
	OUT_FINAL, OUT_PHONES, OUT_DIRECT, OUT_MG1, OUT_SH, OUT_MG2, OUT_GEG, OUT_GEG2,
	OUT_VP1, OUT_VP2, OUT_TRIG_SINGLE, OUT_TRIG_MULTIPLE, OUT_WHEEL, OUT_MOMENTARY,
	OUT_JUNCTION_1, OUT_JUNCTION_2, OUT_JUNCTION_3,
	OUT_COUNT
};
enum LedId { LED_MG1, LED_MG2, LED_SH, LED_COUNT };

struct Inputs {
	int channels = 0;
	float pitch[kMaxChannels] = {};
	float gate[kMaxChannels] = {};
	bool on[IN_COUNT] = {};
	float v[IN_COUNT] = {};
};

struct Outputs {
	float v[OUT_COUNT] = {};
	bool leds[LED_COUNT] = {};
};

/** The key a voltage plays, and the semitone it was rounded to. */
inline int keyOfSemitone(int semitone) {
	int key = semitone + 60 - kLowestMidi;
	while (key < 0)
		key += 12;
	while (key >= kKeys)
		key -= 12;
	return key;
}
inline int keyOfVolts(float volts) {
	return keyOfSemitone((int) std::lround(12.f * clampf(volts, -10.f, 10.f)));
}

struct Engine {
	ToneGenerator tones;
	Key keys[kKeys];
	KeyBus bus;
	NoiseSource noise;
	Mg1 mg1;
	Mg2 mg2;
	SampleHold sampleHold;
	Geg geg;
	Resonators resonators;
	AmplitudeModulator am;
	Ensemble ensemble;
	PhotoVca vca1, vca2;
	OnePole cutoffLag, finalLag, phoneLag, directLag;

	float sampleRate = 48000.f;
	// Keyboard
	int channelSemitone[kMaxChannels];
	bool channelGate[kMaxChannels] = {};
	bool channelArmed[kMaxChannels] = {};
	int holders[kKeys] = {};
	int keysDown = 0;
	float multiple = 0.f;
	// Tuning
	float noteTune[kNotes];
	float ratio[kNotes];
	float wander[kNotes] = {};
	float driftOffset[kNotes];
	float wanderHz[kNotes];
	int control = 0;
	bool ensembleWasOn = false;
	bool primed = false;

	Engine() {
		// Fixed "trimmer errors" and wandering rates for DRIFT.
		Noise rng;
		rng.seed(0x7A31C5u);
		for (int i = 0; i < kNotes; i++) {
			driftOffset[i] = rng.next();
			wanderHz[i] = 0.05f + 0.07f * (0.5f + 0.5f * rng.next()) + 0.011f * i;
			wander[i] = 0.5f + 0.5f * rng.next();
			noteTune[i] = ratio[i] = 1.f;
		}
		for (int ch = 0; ch < kMaxChannels; ch++)
			channelSemitone[ch] = INT32_MIN;
		setSampleRate(48000.f);
		reset();
	}

	void setSampleRate(float sr) {
		sampleRate = sr;
		tones.sampleRate = sr;
		mg1.sampleRate = mg2.sampleRate = sampleHold.sampleRate = geg.sampleRate = sr;
		resonators.setSampleRate(sr);
		am.setSampleRate(sr);
		ensemble.setSampleRate(sr);
		vca1.setSampleRate(sr);
		vca2.setSampleRate(sr);
		cutoffLag.setTau(0.003f, sr);
		finalLag.setTau(0.005f, sr);
		phoneLag.setTau(0.005f, sr);
		directLag.setTau(0.005f, sr);
		for (Key& k : keys)
			k.coupling.setCutoff(kCouplingHz, sr);
		bus.nyquist = std::min(30000.f, 0.45f * sr);
		bus.tanScale = kPi / sr;
		control = 0;
	}

	/** Power off and on. */
	void reset() {
		tones.start();
		for (Key& k : keys)
			k.reset();
		noise.reset();
		mg1.reset();
		mg2.reset();
		sampleHold.reset();
		geg.reset();
		resonators.reset();
		am.reset();
		ensemble.reset();
		vca1.reset();
		vca2.reset();
		cutoffLag.y = 1.f;
		finalLag.y = phoneLag.y = directLag.y = 0.5f;
		for (int ch = 0; ch < kMaxChannels; ch++) {
			channelSemitone[ch] = INT32_MIN;
			channelGate[ch] = channelArmed[ch] = false;
		}
		std::memset(holders, 0, sizeof(holders));
		keysDown = 0;
		multiple = 0.f;
		control = 0;
		ensembleWasOn = false;
		primed = false;
	}

	// --- Keyboard -------------------------------------------------------------

	void pressKey(int key, const Params& p) {
		if (holders[key]++ > 0)
			return;
		if (p.phaseReset && keysDown == 0) {
			// PHASE RESET: a note played with no other key down restarts
			// the twelve oscillators and their dividers, so that it always
			// begins the same way. Notes still dying away jump with them.
			tones.restart();
			for (Key& k : keys)
				k.tone.reset();
		}
		keysDown++;
		multiple = kMultipleSeconds;
		keys[key].press(p.hold && p.attack >= kHoldArms);
	}

	void releaseKey(int key) {
		if (holders[key] <= 0)
			return;
		if (--holders[key] > 0)
			return;
		keysDown--;
		keys[key].release();
	}

	void readKeyboard(const Params& p, const Inputs& in) {
		int channels = std::min(in.channels, kMaxChannels);
		for (int ch = 0; ch < kMaxChannels; ch++) {
			bool gate = ch < channels && in.gate[ch] > 1.f;
			float semis = ch < channels ? 12.f * clampf(sane(in.pitch[ch]), -10.f, 10.f) : 0.f;
			if (!gate) {
				if (channelSemitone[ch] != INT32_MIN) {
					releaseKey(keyOfSemitone(channelSemitone[ch]));
					channelSemitone[ch] = INT32_MIN;
				}
				channelArmed[ch] = false;
			}
			else if (channelSemitone[ch] == INT32_MIN) {
				if (!channelArmed[ch])
					channelArmed[ch] = true;  // read the pitch at the next sample
				else {
					channelArmed[ch] = false;
					channelSemitone[ch] = (int) std::lround(semis);
					pressKey(keyOfSemitone(channelSemitone[ch]), p);
				}
			}
			else if (std::fabs(semis - channelSemitone[ch]) > 0.55f) {
				// Another key under the same gate.
				int next = (int) std::lround(semis);
				int from = keyOfSemitone(channelSemitone[ch]), to = keyOfSemitone(next);
				channelSemitone[ch] = next;
				if (from != to) {
					releaseKey(from);
					pressKey(to, p);
				}
			}
			channelGate[ch] = gate;
		}
	}

	// --- What moves slowly: once every 16 samples ---------------------------------

	void slow(const Params& p, const Inputs& in) {
		float dt = 16.f / sampleRate;
		float drift = clampf(p.drift, 0.f, 1.f);
		for (int i = 0; i < kNotes; i++) {
			// Note 0 is F: the knobs are in the order of the scale from C.
			float cents = kTemperCents * clampf(p.temper[(i + 5) % 12], -1.f, 1.f);
			if (drift > 0.f) {
				wander[i] += wanderHz[i] * dt;
				if (wander[i] >= 1.f)
					wander[i] -= 1.f;
				cents += drift * (kDriftOffsetCents * driftOffset[i] + kDriftWanderCents * std::sin(2.f * kPi * wander[i]));
			}
			noteTune[i] = std::exp2(cents / 1200.f);
		}
		float ext = in.on[IN_ATTACK] ? clampf(sane(in.v[IN_ATTACK]), -5.f, 5.f) : 0.f;
		bus.attackStep = 1.f / (attackSeconds(p.attack, ext) * sampleRate);
		bus.decayStep = 1.f / (decaySeconds(p.decay) * sampleRate);
		// The RELEASE jack is the contact of a pedal: closed, it is the
		// RELEASE position of the switch.
		int release = in.on[IN_RELEASE] && high(in.v[IN_RELEASE]) ? (int) RELEASE_LONG : p.release;
		float seconds = release == RELEASE_DAMPED ? kDampedSeconds : (release == RELEASE_HALF ? kHalfDampedSeconds : decaySeconds(p.decay));
		bus.releaseStep = 1.f / (seconds * sampleRate);
		bus.sustain = clampf(p.sustain, 0.f, 1.f);
		bus.damping = 1.f / peakQ(p.peak);
		bus.expand = kExpandVolts * clampf(p.expand, 0.f, 1.f);
		for (int k = 0; k < kKeys; k++) {
			keys[k].tilt = fastd::exp2F(filterBalanceOctaves(p.filterBalance, k));
			keys[k].level = volumeBalance(p.volumeBalance, k, kKeys);
		}
		// HOLD lets go when the switch is off and ATTACK below 3.
		if (!p.hold && p.attack < kHoldLetsGo)
			for (Key& k : keys)
				k.unlatch();
	}

	// --- One sample ---------------------------------------------------------------------

	void process(const Params& p, const Inputs& in, Outputs& out) {
		if (!primed) {
			// The knobs are where they are when the power comes on.
			primed = true;
			cutoffLag.y = p.cutoff;
			finalLag.y = p.finalVolume;
			phoneLag.y = p.phoneVolume;
			directLag.y = p.directVolume;
		}
		readKeyboard(p, in);
		if (control-- <= 0) {
			control = 15;
			slow(p, in);
		}
		auto jack = [&](int id, float otherwise) { return in.on[id] ? sane(in.v[id]) : otherwise; };

		// Sources of control voltage.
		noise.step();
		float wave1 = mg1.step(p.mg1Wave, p.mg1Freq, jack(IN_MG1_FREQ, 0.f), noise);
		float sh = sampleHold.step(jack(IN_SH, wave1), p.shClock, p.shSynchro);
		float mod = (p.mvcaFromSh ? sh : wave1) * mvcaGain(in.on[IN_MVCA], sane(in.v[IN_MVCA]));
		float wave2 = mg2.step(p.mg2Freq);
		bool trigger = (p.kbdTrig > 0 && keysDown >= p.kbdTrig) || (in.on[IN_GEG_TRIG] && high(in.v[IN_GEG_TRIG]));
		float e = geg.step(trigger, p.gegAuto, p.gegDelay, p.gegAttack, p.gegRelease);
		float gegOut = (p.gegFalling ? 5.f : -5.f) * (1.f - e);
		float gegOut2 = 5.f * e;
		float vp1In = jack(IN_VP1, kVpRest);
		float vp1 = voltageProcessor(vp1In, 5.f * p.vp1A, 5.f * p.vp1B);
		float vp2 = voltageProcessor(p.vp2FromVp1 ? vp1In : jack(IN_VP2, kVpRest), 5.f * p.vp2A, 5.f * p.vp2B);

		// Signal generators.
		float fm = 0.f;
		if (p.fmOn) {
			fm = p.fmMg1 * mod + p.fmExt * jack(IN_FREQ, gegOut);
			if (p.fmReverse)
				fm = -fm;
		}
		float octaves = clampf(kCoarseOctaves * p.coarse + kFineOctaves * p.fine + kFmOctPerVolt * fm, -8.f, 4.f);
		float common = fastd::exp2F(octaves);
		for (int i = 0; i < kNotes; i++)
			ratio[i] = common * noteTune[i];
		tones.scale = 3 - std::min(3, std::max(0, p.scale));
		tones.advance(ratio);

		// What the 48 keys share.
		bus.wave = p.wave;
		if (p.wave == WAVE_PWM)
			bus.duty = clampf(0.5f + kPwmPerVolt * p.pwmInt * jack(IN_PWM, wave2), 0.05f, 0.95f);
		else if (p.wave >= WAVE_REC_WIDE)
			bus.duty = kDuty[p.wave - WAVE_REC_WIDE];
		float fcm = p.fcmOn ? p.fcmMg1 * mod + p.fcmExt * jack(IN_FC, gegOut) : 0.f;
		bus.cutoff = cutoffHz(cutoffLag.lowpass(p.cutoff)) * fastd::exp2F(kFcOctPerVolt * clampf(fcm, -12.f, 12.f));

		float sum = 0.f;
		for (int k = 0; k < kKeys; k++)
			if (keys[k].sounding())
				sum += keys[k].process(tones, k, bus);
		float direct = kKeyVolts * sum;

		// Total signal modifiers.
		float peaks[3];
		float sweep = (p.resoByMg2 ? wave2 : 0.f) + p.resoExt * jack(IN_PEAK, 0.f);
		for (int i = 0; i < 3; i++)
			peaks[i] = resoPotVolts(p.reso[i]) + sweep;
		float x = resonators.process(direct, peaks, p.resoInt);
		x = am.process(x, mod, p.amOn, p.am);
		if (p.ensemble) {
			if (!ensembleWasOn)
				ensemble.reset();
			x = ensemble.process(x);
		}
		ensembleWasOn = p.ensemble;
		if (p.vca1On)
			x = vca1.process(x, jack(IN_VCA1, gegOut2));
		if (p.vca2On)
			x = vca2.process(x, jack(IN_VCA2, vp1));

		x *= kFinalTrim;
		out.v[OUT_FINAL] = x * 2.f * finalLag.lowpass(p.finalVolume);
		out.v[OUT_PHONES] = x * 2.f * phoneLag.lowpass(p.phoneVolume);
		out.v[OUT_DIRECT] = direct * 2.f * directLag.lowpass(p.directVolume);
		out.v[OUT_MG1] = mod;
		out.v[OUT_SH] = sh;
		out.v[OUT_MG2] = wave2;
		out.v[OUT_GEG] = gegOut;
		out.v[OUT_GEG2] = gegOut2;
		out.v[OUT_VP1] = vp1;
		out.v[OUT_VP2] = vp2;
		out.v[OUT_TRIG_SINGLE] = keysDown > 0 ? kGateVolts : 0.f;
		out.v[OUT_TRIG_MULTIPLE] = multiple > 0.f ? kGateVolts : 0.f;
		multiple = std::max(0.f, multiple - 1.f / sampleRate);
		out.v[OUT_WHEEL] = 5.f * clampf(p.wheel, -1.f, 1.f);
		out.v[OUT_MOMENTARY] = p.momentary ? kGateVolts : 0.f;
		float junction = jack(IN_JUNCTION, 0.f);
		out.v[OUT_JUNCTION_1] = out.v[OUT_JUNCTION_2] = out.v[OUT_JUNCTION_3] = junction;
		out.leds[LED_MG1] = mg1.led();
		out.leds[LED_MG2] = mg2.led();
		out.leds[LED_SH] = sampleHold.led();
		for (int i = 0; i < OUT_COUNT; i++)
			if (!std::isfinite(out.v[i]))
				out.v[i] = 0.f;
	}
};

}  // namespace ps3100
