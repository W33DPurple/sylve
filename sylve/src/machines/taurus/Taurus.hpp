// The Taurus as a whole: the pedalboard (lowest note, one trigger for as long
// as a pedal is down), the octave ranges, the sample and hold with its glide,
// the summing of the control voltages, the foot sliders, and the voice of
// Voice.hpp run above the audio rate. Free of <rack.hpp>.
//
// Sources: see Voice.hpp.
#pragma once
#include "Voice.hpp"

namespace taurus {

/** The top of the instrument. Sliders and knobs are 0..1 (0 to 10 on their
scales). The foot buttons are latches on the instrument (a multi-flop for the
presets, three toggles [Service 1.10]); here they are their state. */
struct Params {
	// Foot buttons
	int preset = TAURUS;
	bool octave = false;   // light on: the upper range of the pair
	bool glideOn = false;
	bool decayOn = false;
	// Foot sliders
	float loudness = 1.f;
	float filter = 0.5f;
	// VARIABLES box: the two knobs and the GLIDE slider act on every preset
	float tune = 0.5f;
	float beat = 0.5f;
	float glide = 0.5f;
	// ... and the PROGRAMMED PRESET controls on the VARIABLE one only
	int range = 1;         // OCTAVE slide switch: LO, MED, HI
	float mix = 0.5f;      // B-MIX-A: 0 is oscillator B alone, 1 oscillator A alone
	float oscB = 0.5f;     // OSC B FREQ
	float attack = 0.f, sustain = 1.f, decay = 0.f;  // LOUDNESS
	float cutoff = 1.f, emphasis = 0.f;              // FILTER
	float contour = 0.f, contourAttack = 0.f, contourDecay = 1.f;
	// Rear panel
	float outputLevel = 1.f;
	// (2026-12-24, lot 2412 moteurs) The Minitaur (2012), the Taurus' heir: what it
	// has and this one lacks. 0 = the Taurus, sample for sample; else oscillator A /
	// B: 1 saw / square, 2 square / saw, 3 square / square, 4 saw synced to A, 5
	// square synced to A. OSC B FREQ is then its VCO 2 FREQ, -12 to +12 semitones,
	// and its oscillators, steadier, do not wander (est.).
	// Sound On Sound: "Moog Minitaur" (saw or square on each VCO, VCO 2 to 12
	// semitones either way, Note Sync), "Moog Minitaur Rev 2.2" (the hard sync).
	int minitaur = 0;
};

inline bool operator==(const Params& a, const Params& b) {
	return a.preset == b.preset && a.octave == b.octave && a.glideOn == b.glideOn && a.decayOn == b.decayOn
		&& a.loudness == b.loudness && a.filter == b.filter && a.tune == b.tune && a.beat == b.beat
		&& a.glide == b.glide && a.range == b.range && a.mix == b.mix && a.oscB == b.oscB && a.attack == b.attack
		&& a.sustain == b.sustain && a.decay == b.decay && a.cutoff == b.cutoff && a.emphasis == b.emphasis
		&& a.contour == b.contour && a.contourAttack == b.contourAttack && a.contourDecay == b.contourDecay
		&& a.outputLevel == b.outputLevel && a.minitaur == b.minitaur;
}

/** Index into kOctaveVolts: 16', 8', 4', 2'. "For the three fixed presets, the
OCTAVE button switches the instrument between the 16' and 8' ranges"; on the
VARIABLE preset the slide switch chooses LO (16' - 8'), MED (8' - 4') or HI
(4' - 2') [Manual p.2, p.9]. */
inline int footage(const Params& p) {
	int low = p.preset == VARIABLE ? std::min(std::max(p.range, 0), 2) : 0;
	return low + (p.octave ? 1 : 0);
}

struct Inputs {
	uint32_t pedals = 0;  // the pedalboard: bit 0 is the low C, bit 12 the high C
	// What Rack needs and the instrument lacks. As constructed, nothing is
	// patched: the machine is the stock one.
	float voct = 0.f;     // 1 V/oct, 0 V = C4 on 16'; counts as a pedal while the gate is high
	float gate = 0.f;
	// Added to a foot slider, 10 V for its whole travel, the sum kept within it.
	float loudnessCv = 0.f, filterCv = 0.f;
	bool noteSync = false;  // (lot 2412 moteurs) the Minitaur's Note Sync: both ramps start again at this sample
	// (29/12) A host's own envelopes in the place of the two contours, 0..1, and octaves added to the cutoff.
	float ampEnv = 0.f, filtEnv = 0.f, cutoffOct = 0.f;
	bool envOn = false;
	// (lot 0812) A host's drive between the oscillators and the filter (RACINE
	// and SPORE's Drv Pos PRE), at the rate of the voice, 1.0 = half the reference (the sawtooth's swing, Voice.hpp).
	// None (as constructed): the stock voice, sample for sample.
	float (*preFilter)(void* ctx, float x) = nullptr;
	void* preCtx = nullptr;
};

struct Outputs {
	float audio = 0.f;     // the OUTPUT jack, volts
	bool trigger = false;  // a pedal (or the gate) is down
};

/** A foot slider (0..1) moved by a control voltage, 10 V for its whole travel.
With no voltage the slider is passed as it is. */
inline float sliderCv(float slider, float cv) {
	cv = sane(cv);
	return cv == 0.f ? slider : clampf(slider + 0.1f * cv, 0.f, 1.f);
}

/** Low-pass that brings the voice back to the audio rate: Butterworth, eighth
order, at 0.42 of the output rate (as in MINIMOOG/src/dsp/ModelD.hpp). */
struct Decimator {
	double b0[4] = {}, b1[4] = {}, b2[4] = {}, a1[4] = {}, a2[4] = {};
	double z1[4] = {}, z2[4] = {};

	void design(double ratio) {
		static const double q[4] = {0.50979558, 0.60134489, 0.89997622, 2.56291545};
		double w = 2. * 3.14159265358979323846 * ratio;
		double cw = std::cos(w), sw = std::sin(w);
		for (int i = 0; i < 4; i++) {
			double alpha = sw / (2. * q[i]), a0 = 1. + alpha;
			b0[i] = b2[i] = (1. - cw) / 2. / a0;
			b1[i] = (1. - cw) / a0;
			a1[i] = -2. * cw / a0;
			a2[i] = (1. - alpha) / a0;
			z1[i] = z2[i] = 0.;
		}
	}

	float process(float in) {
		double x = in;
		for (int i = 0; i < 4; i++) {
			double y = b0[i] * x + z1[i];
			z1[i] = b1[i] * x - a1[i] * y + z2[i];
			z2[i] = b2[i] * x - a2[i] * y;
			x = y;
		}
		return (float) x;
	}
};

/** A comparator with hysteresis for the gate. */
struct Schmitt {
	bool high = false;
	bool process(float v, float low = 1.f, float up = 2.f) {
		if (v >= up)
			high = true;
		else if (v <= low)
			high = false;
		return high;
	}
};

struct Engine {
	Voice voice;
	LoudnessContour loudness;
	FilterContour contour;
	Decimator decimator;
	Noise dice;
	Schmitt gateIn;
	int oversampling = 4;
	float sampleRate = 48000.f, dt = 1.f / 48000.f;

	// Keyboard circuit.
	float key = 0.f;      // the hold capacitor C112, volts: 10 V is 523 Hz on oscillator A
	bool trigger = false;
	float voctWas = 1e9f, voctFraction = 1.f;
	LagCoef holdCoef;
	Cached glideTaper;

	// Slow wander of the two oscillators; `drift` scales it (1: as the
	// instrument, 0: none, for measurements).
	float drift = 1.f;
	float driftA = 0.f, driftB = 0.f, driftCoef = 0.f, driftGain = 0.f;

	// What only changes with the controls.
	Params last;
	bool primed = false;
	ContourNet loudnessNetwork, filterNetwork;
	float tRef = kRefCentre, tRatioB = 1.f, tMixA = 0.5f, tMixB = 0.5f, tInGain = 0.f, tInCoef = 0.f;
	float tK = 0.f, tRegenCoef = 0.f, tAmps = 0.f, tSiemens = 0.f, tLevel = 1.f;
	// The controls turn smoothly: 3 ms.
	float smooth = 1.f;
	float sRef = kRefCentre, sRatioB = 1.f, sMixA = 0.5f, sMixB = 0.5f, sInGain = 0.f, sK = 0.f, sAmps = 0.f;
	float sLevel = 1.f, sLoudness = 1.f, sFilter = 0.5f;

	// Output.
	float outMean = 0.f, outCoef = 0.f;  // C306
	// Read-only, for the tests and the lights: the two contours (volts), the
	// cutoff asked of the ladder (Hz), the frequency of each oscillator (Hz).
	float tapLoudness = 0.f, tapContour = 0.f, tapCutoff = 0.f, tapHzA = 0.f, tapHzB = 0.f;

	Engine() {
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		sampleRate = clampf(std::isfinite(sr) ? sr : 48000.f, 8000.f, 768000.f);
		dt = 1.f / sampleRate;
		// The voice runs at 176.4 kHz or more: the tanh of the ladder and of
		// the two CA3080 make harmonics that would fold back, and the solver
		// needs the room.
		oversampling = sampleRate < 60000.f ? 4 : (sampleRate < 120000.f ? 2 : 1);
		voice.setSampleRate(sampleRate * oversampling);
		decimator.design(0.42 / oversampling);
		smooth = 1.f - std::exp(-dt / 0.003f);
		outCoef = 1.f - std::exp(-2.f * kPi * kOutputHighpassHz * dt);
		// White numbers in +/-1 (variance 1/3) through a one-pole of time
		// constant T keep dt / (2 T) of their variance.
		driftCoef = 1.f - std::exp(-dt / kDriftTau);
		driftGain = kDriftRms / std::sqrt(dt / (6.f * kDriftTau));
		primed = false;
	}

	/** As switched on: silent, the capacitors empty. */
	void reset() {
		voice.reset();
		loudness.reset();
		contour.reset();
		decimator.design(0.42 / oversampling);
		key = 0.f;
		trigger = false;
		gateIn.high = false;
		driftA = driftB = 0.f;
		outMean = 0.f;
		primed = false;
	}

	static int lowestPedal(uint32_t pedals) {
		for (int i = 0; i < kPedals; i++)
			if (pedals & (1u << i))
				return i;
		return -1;
	}

	/** Everything that follows from the controls alone. */
	void update(const Params& p) {
		int preset = std::min(std::max(p.preset, 0), PRESETS - 1);
		loudnessNetwork = loudnessNet(preset, p.attack, p.sustain, p.decay);
		filterNetwork = filterNet(preset, p.contour, p.contourAttack, p.contourDecay);
		tRef = refVolts(p.tune);
		tRatioB = oscBRatio(preset, p.oscB, p.beat);
		if (p.minitaur > 0)  // the BEAT knob keeps its travel round the interval
			tRatioB = std::exp2(2.f * clampf(p.oscB, 0.f, 1.f) - 1.f) * oscBRatio(TAURUS, 0.f, p.beat);
		Mix m = mixOf(preset, p.mix);
		tMixA = m.a;
		tMixB = m.b;
		float inOhm = m.ohm + kGateOhm + kFilterInOhm + kFilterBiasOhm;
		tInGain = kFilterBiasOhm / inOhm;
		tInCoef = 1.f - std::exp(-1.f / (voice.rate * inOhm * kFilterInCap));
		float regenOhm = emphasisOhm(preset, p.emphasis);
		tK = emphasisK(regenOhm);
		tRegenCoef = 1.f - std::exp(-1.f / (voice.rate * (regenOhm + kGateOhm + kRegenTailOhm) * kRegenCap));
		// The cutoff summer: what the preset brings, and what hangs on the node
		// whatever the voltages are. The CUT-OFF slider is fed by line A, which
		// is at ground on the three other presets.
		float x = clampf(p.cutoff, 0.f, 1.f);
		float cutoffOhm = kCutoffOhm + kCutoffPotOhm * x * (1.f - x);
		tAmps = preset == VARIABLE ? kLineAVolts * x / cutoffOhm : kLineVolts / kPresetCutoffOhm[preset];
		tSiemens = 1.f / kNodeOhm + 1.f / cutoffOhm + 1.f / kPresetCutoffOhm[TAURUS] + 1.f / kPresetCutoffOhm[TUBA]
			+ 1.f / kPresetCutoffOhm[BASS] + 1.f / kContourOhm + 1.f / kTrimOhm + 1.f / kKeyTrackOhm;
		tLevel = taperA(p.outputLevel);
	}

	void process(const Params& p, const Inputs& in, Outputs& out) {
		if (!primed || !(p == last)) {
			last = p;
			update(p);
		}
		float loudnessFoot = sliderCv(p.loudness, in.loudnessCv);
		float filterFoot = sliderCv(p.filter, in.filterCv);
		if (!primed) {
			primed = true;
			sRef = tRef;
			sRatioB = tRatioB;
			sMixA = tMixA;
			sMixB = tMixB;
			sInGain = tInGain;
			sK = tK;
			sAmps = tAmps;
			sLevel = tLevel;
			sLoudness = loudnessFoot;
			sFilter = filterFoot;
		}
		sRef += smooth * (tRef - sRef);
		sRatioB += smooth * (tRatioB - sRatioB);
		sMixA += smooth * (tMixA - sMixA);
		sMixB += smooth * (tMixB - sMixB);
		sInGain += smooth * (tInGain - sInGain);
		sK += smooth * (tK - sK);
		sAmps += smooth * (tAmps - sAmps);
		sLevel += smooth * (tLevel - sLevel);
		sLoudness += smooth * (loudnessFoot - sLoudness);
		sFilter += smooth * (filterFoot - sFilter);

		// --- Pedalboard: lowest note, and a trigger for as long as the buss
		// carries the 35 kHz of the detector, that is while any pedal is down:
		// playing legato does not start the contours again [Service 1.4.2].
		uint32_t pedals = in.pedals & ((1u << kPedals) - 1);
		bool gate = gateIn.process(sane(in.gate));
		trigger = pedals != 0 || gate;
		if (trigger) {
			float fraction = 1e9f;
			if (pedals)
				fraction = pedalFraction(lowestPedal(pedals));
			if (gate) {
				// The V/OCT input is one more pedal, wherever it is: 0 V is C4
				// on 16', two octaves above the high C pedal.
				float voct = clampf(sane(in.voct), -8.f, 6.f);
				if (voct != voctWas) {
					voctWas = voct;
					voctFraction = std::exp2(voct + 2.f);
				}
				fraction = std::min(fraction, voctFraction);
			}
			float target = std::min(kOctaveVolts[footage(p)] * fraction, kKeyVoltsMax);
			// Gate T4 is closed: the hold capacitor follows the buss, through
			// the GLIDE slider if the GLIDE light is on.
			float ohm = chainOhm(fraction) + kHoldSeriesOhm;
			if (p.glideOn)
				ohm += kGlidePotOhm * glideTaper.get(p.glide, taperA);
			key += (target - key) * holdCoef.get(ohm * kHoldCap, dt);
		}

		// --- Contours.
		float c = loudness.process(trigger, loudnessNetwork, p.decayOn, dt);
		float e = contour.process(trigger, filterNetwork, dt);
		if (in.envOn) {  // as high as the two capacitors go: 11.4 V, and 8.7 V of CONTOUR AMOUNT
			c = 11.4f * clampf(in.ampEnv, 0.f, 1.f);
			e = 8.7f * clampf(p.contour, 0.f, 1.f) * clampf(in.filtEnv, 0.f, 1.f);
		}
		tapLoudness = c;
		tapContour = e;

		// --- Oscillators.
		if (in.noteSync)
			voice.oscA.phase = voice.oscB.phase = 0.f;
		const float drift = p.minitaur > 0 ? 0.f : this->drift;
		if (drift > 0.f) {
			driftA += driftCoef * (dice.next() * driftGain - driftA);
			driftB += driftCoef * (dice.next() * driftGain - driftB);
		}
		float hzA = oscAHz(key, sRef);
		float hzB = hzA * sRatioB * (1.f + drift * driftB);
		hzA *= 1.f + drift * driftA;
		tapHzA = hzA;
		tapHzB = hzB;

		// --- Cutoff: the currents into the node, over what hangs on it.
		float footOhm = kFootFilterOhm + kFootFilterPotOhm * sFilter * (1.f - sFilter);
		float amps = sAmps + e / kContourOhm + key / kKeyTrackOhm + kSupply * sFilter / footOhm;
		float volts = amps / (tSiemens + 1.f / footOhm);
		float cutoff = kCutoffZeroHz * std::exp2(clampf(volts / kVoltsPerOctave, -6.f, 14.f));
		if (in.cutoffOct != 0.f)
			cutoff *= std::exp2(clampf(in.cutoffOct, -6.f, 6.f));
		cutoff = clampf(cutoff, kCutoffMinHz, voice.maxCutoff);
		tapCutoff = cutoff;

		// --- The voice, above the audio rate.
		VoiceControls v;
		float voiceTime = 1.f / voice.rate;
		v.stepA = hzA * voiceTime;
		v.stepB = hzB * voiceTime;
		v.ref = sRef;
		v.mixA = sMixA;
		v.mixB = sMixB;
		v.inGain = sInGain;
		v.inCoef = tInCoef;
		v.wT = 2.f * kPi * cutoff * voiceTime;
		v.k = sK;
		v.regenCoef = tRegenCoef;
		v.preFilter = in.preFilter;  // (lot 0812)
		v.minitaur = p.minitaur;
		v.preCtx = in.preCtx;
		float y = 0.f;
		if (oversampling == 1)
			y = voice.process(v);
		else
			for (int i = 0; i < oversampling; i++)
				y = decimator.process(voice.process(v));
		if (!std::isfinite(y)) {
			// Never seen; a filter that has left the rails starts again.
			voice.ladder.reset();
			decimator.design(0.42 / oversampling);
			y = 0.f;
		}

		// --- Loudness modulator, C306, OUTPUT LEVEL.
		float volt = y * vcaAmps(c, sLoudness) * kVcaLoadOhm;
		outMean += outCoef * (volt - outMean);
		out.audio = (volt - outMean) * sLevel;
		out.trigger = trigger;
	}
};

}  // namespace taurus
