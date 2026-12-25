// The Minimoog Model D as a whole: the keyboard circuit (lowest key, track
// and hold, glide), the triggering of the contours, the left hand controller,
// the summing of the control voltages, and the voice of Voice.hpp run above
// the audio rate. Free of <rack.hpp>.
//
// Sources: see Voice.hpp.
#pragma once
#include "Voice.hpp"

namespace modeld {

// --- Glide [1436] ------------------------------------------------------------
// The keyboard voltage is copied onto C102 (1 uF) by an amplifier whose
// output goes through R110 330 and, when the GLIDE switch is on, the GLIDE
// pot R002 ("5MEG AUD."): a lag of (330 + R) * 1 uF, from 0.33 ms to 5 s.
// (The specification says "1 millisecond to 1 second/octave" [SM 1]; the
// drawing is followed.) The switch Q103 only closes while a key is down: when
// the keys are released the capacitor holds, and a glide stops where it is
// [SM 2.19].
static constexpr float kGlideMinOhm = 330.f;
static constexpr float kGlidePotOhm = 5e6f;
static constexpr float kGlideCap = 1e-6f;

inline float glideTau(float knob) {
	return (kGlideMinOhm + kGlidePotOhm * taperA(knob)) * kGlideCap;
}

/** The panel and the left hand controller. Knobs are 0..1 unless noted. */
struct Params {
	// Controllers
	float tune = 0.f;          // -1..1
	float glide = 0.f;
	float modMix = 0.f;        // 0 = OSC. 3, 1 = NOISE
	bool oscMod = false;
	bool osc3Control = true;
	// Oscillator bank
	int range[3] = {3, 3, 3};  // LO, 32', 16', 8', 4', 2'
	int wave[3] = {W_SAW, W_SAW, W_SAW};
	float freq2 = 0.f, freq3 = 0.f;  // -1..1
	// Mixer
	float level[3] = {};
	bool oscOn[3] = {};
	float extLevel = 0.f;
	bool extOn = false;
	float noiseLevel = 0.f;
	bool noiseOn = false;
	bool noisePink = false;
	// Modifiers
	bool filterMod = false;
	bool kbd1 = false, kbd2 = false;
	float cutoff = 0.5f;       // the dial from -5 to +5
	float emphasis = 0.f;
	float contourAmount = 0.f;
	float filterAttack = 0.f, filterDecay = 0.f, filterSustain = 1.f;
	float loudnessAttack = 0.f, loudnessDecay = 0.f, loudnessSustain = 1.f;
	// Output
	float volume = 1.f;
	bool mainOn = true;
	bool a440 = false;
	float phonesVolume = 1.f;
	// Left hand controller
	float pitchWheel = 0.f;    // -1..1
	float modWheel = 0.f;
	bool glideOn = false;
	bool decayOn = false;
};

/** The panel as the module opens: a bass. Two sawtooths on 16', a square an
octave below, the filter nearly closed and opened by its contour. */
inline Params openingPanel() {
	Params p;
	p.range[0] = 2;
	p.range[1] = 2;
	p.range[2] = 1;
	p.wave[0] = p.wave[1] = W_SAW;
	p.wave[2] = W_SQUARE;
	p.freq2 = 0.02f;
	p.level[0] = p.level[1] = 0.8f;
	p.level[2] = 0.7f;
	p.oscOn[0] = p.oscOn[1] = p.oscOn[2] = true;
	p.extLevel = 0.f;
	p.noiseLevel = 0.3f;
	p.cutoff = 0.3f;
	p.emphasis = 0.3f;
	p.contourAmount = 0.45f;
	p.kbd1 = true;
	p.filterAttack = 0.f;
	p.filterDecay = 0.4f;
	p.filterSustain = 0.3f;
	p.loudnessAttack = 0.f;
	p.loudnessDecay = 0.4f;
	p.loudnessSustain = 0.8f;
	p.volume = 0.9f;
	p.phonesVolume = 0.9f;
	p.decayOn = true;
	p.glide = 0.3f;
	return p;
}

struct Inputs {
	uint64_t keys = 0;          // bit 0 is the lowest F
	float voct = 0.f;           // added for Rack: 1 V/oct, 0 V = C4 on 8'
	float gate = 0.f;           // added for Rack
	float strig = 0.f;          // S-TRIG: a note while the contact is closed (low)
	bool strigOn = false;       // something is plugged in
	float osc = 0.f;            // OSC. control input, 1 V/oct
	float filter = 0.f;         // FILTER control input, 1 V/oct
	float loudness = 0.f;       // LOUDNESS control input, 0..4 V
	bool loudnessOn = false;
	float ext = 0.f;            // EXT. SIGNAL
	float glidePedal = 0.f;     // the GLIDE and DECAY foot switch jacks
	float decayPedal = 0.f;
	// Patch points the instrument lacks. As constructed, nothing is patched
	// and the instrument is the stock one, sample for sample.
	float trig = 0.f;           // a rising edge restarts the attack of both contours while a note is held
	float sync = 0.f;           // a rising edge restarts the ramp of the three oscillators
	// Added to a knob, 10 V for its whole travel, the sum kept within it.
	float modCv = 0.f;          // MOD. wheel
	float emphasisCv = 0.f;     // EMPHASIS
	float contourCv = 0.f;      // AMOUNT OF CONTOUR
	float filterAttackCv = 0.f, filterDecayCv = 0.f;      // ATTACK TIME and DECAY TIME of the filter contour
	float loudnessAttackCv = 0.f, loudnessDecayCv = 0.f;  // and of the loudness contour
	// (lot 0812) A host's drive between the oscillators and the filter (RACINE
	// and SPORE's Drv Pos PRE), at the rate of the voice, 1.0 = the mixer node's peak (kPreFilterVolts, Voice.hpp).
	// None (as constructed): the stock voice, sample for sample.
	float (*preFilter)(void* ctx, float x) = nullptr;
	void* preCtx = nullptr;
	// 0..10 V taking the place of a contour, 10 V being its peak.
	float filterEnv = 0.f;      // on the cutoff, through AMOUNT OF CONTOUR...
	bool filterEnvOn = false;   // ...when this is set
	float loudnessEnv = 0.f;    // on the amplifier...
	bool loudnessEnvOn = false; // ...when this is set
	bool taps = false;          // compute the audio taps of Outputs (they cost six decimators)
};

struct Outputs {
	float high = 0.f, low = 0.f, phones = 0.f;
	bool overload = false;
	bool gate = false;
	// Taps, read-only on the signal path.
	float filterContour = 0.f;    // 0..10 V, 10 V at the peak (4.0 V in the circuit)
	float loudnessContour = 0.f;  // 0..10 V, 10 V at the peak (4.5 V in the circuit)
	float kbdCv = 0.f;            // the keyboard voltage after the glide, 1 V/oct, 0 V = C4
	// The audio taps, 0 unless Inputs::taps is set. The waveforms keep the
	// proportions of the circuit, 1.75 V there being 5 V here.
	float osc[3] = {};            // each oscillator before its VOLUME: +/-5 V, the rectangles 0 to -10 V
	float noise = 0.f;            // the noise the switch sends to the mixer, 1.4 V RMS
	float mixer = 0.f;            // the mixer output, before the filter: +/-5 V for one sawtooth at full volume
	float preVca = 0.f;           // the filter output, before the amplifier, about +/-5 V
};

// Taps: Rack volts for a volt of the oscillator board, and for a volt at the
// mixer node (what a source at full volume loses on the way is given back).
static constexpr float kTapVolts = 5.f / kSawPeak;
static constexpr float kTapMixerVolts = kTapVolts * (kOscMixOhm + kNodeOhm) / kNodeOhm;

/** A knob (0..1) moved by a control voltage, 10 V for its whole travel. With
no voltage the knob is passed as it is. */
inline float knobCv(float knob, float cv) {
	cv = sanitize(cv);
	return cv == 0.f ? knob : clampf(knob + 0.1f * cv, 0.f, 1.f);
}

/** Low-pass that brings the voice back to the audio rate: Butterworth, eighth
order, at 0.42 of the output rate. */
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

/** A comparator with hysteresis for the gates. */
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
	Contour filterContour, loudnessContour;
	Decimator decimator;
	Decimator tapDecimator[6];  // three oscillators, noise, mixer, filter
	int oversampling = 4;
	float sampleRate = 48000.f, sampleTime = 1.f / 48000.f;

	// Keyboard circuit.
	float target = kLowKeyVolts;  // what the keyboard gives
	float cv = kLowKeyVolts;      // the hold capacitor C102
	bool on = false;
	Schmitt gateIn, strigIn, glidePedal, decayPedal, trigIn, syncIn;
	bool trigWas = false, syncWas = false;
	Cached glideCoef;
	bool glideWas = false;

	// The knobs turn smoothly: 3 ms.
	float smooth = 1.f;
	bool primed = false;
	float sPitch[3] = {}, sCutoff = 0.f, sContour = 0.f, sK = 0.f;
	float sGain[3] = {}, sNoise = 0.f, sExt = 0.f, sWheel = 0.f, sModOsc = 0.f, sModNoise = 0.f;
	float sVolume = 0.f, sPhones = 0.f;
	// Octaves added to each oscillator by the host (PushRack's analog drift:
	// the slow wander and the tolerance of each VCO). 0 here: as the replica.
	float drift[3] = {};
	Cached cK, cGain[3], cNoise, cExt, cModOsc, cModNoise, cVolume, cPhones;

	Engine() {
		filterContour.peak = kFilterContourPeak;
		loudnessContour.peak = kLoudnessContourPeak;
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		sampleRate = clampf(sr, 8000.f, 768000.f);
		sampleTime = 1.f / sampleRate;
		// The voice runs at 176.4 kHz or more: the tanh of the ladder make
		// harmonics that would fold back, and its solver needs the room.
		oversampling = sampleRate < 60000.f ? 4 : (sampleRate < 120000.f ? 2 : 1);
		voice.setSampleRate(sampleRate * oversampling);
		decimator.design(0.42 / oversampling);
		for (Decimator& d : tapDecimator)
			d.design(0.42 / oversampling);
		filterContour.setSampleRate(sampleRate);
		loudnessContour.setSampleRate(sampleRate);
		smooth = 1.f - std::exp(-sampleTime / 0.003f);
		glideCoef.x = -1e9f;
	}

	void reset() {
		voice.reset();
		filterContour.reset();
		loudnessContour.reset();
		decimator.design(0.42 / oversampling);
		for (Decimator& d : tapDecimator)
			d.design(0.42 / oversampling);
		target = cv = kLowKeyVolts;
		on = false;
		primed = false;
	}

	/** The audio taps of the voice, in Rack volts, at the rate of the voice. */
	void readTaps(float* tap) const {
		for (int i = 0; i < 3; i++)
			tap[i] = voice.tapOsc[i] * kTapVolts;
		tap[3] = voice.tapNoise * kTapVolts;
		tap[4] = voice.tapMixer * kTapMixerVolts;
		tap[5] = voice.tapFilter;
	}

	static int lowestKey(uint64_t keys) {
		for (int i = 0; i < kKeys; i++)
			if (keys & (uint64_t(1) << i))
				return i;
		return -1;
	}

	/** (v10) A sample not computed (asleep in silence, nothing held): the two
	contours go on falling, so that the next note starts from where they are. */
	void restContours(const Params& p, const Inputs& in, float& filterVolts, float& loudnessVolts) {
		bool release = p.decayOn || decayPedal.process(sanitize(in.decayPedal));
		filterVolts = 10.f / kFilterContourPeak * filterContour.process(false, false, knobCv(p.filterAttack, in.filterAttackCv), knobCv(p.filterDecay, in.filterDecayCv), p.filterSustain, release);
		loudnessVolts = 10.f / kLoudnessContourPeak * loudnessContour.process(false, false, knobCv(p.loudnessAttack, in.loudnessAttackCv), knobCv(p.loudnessDecay, in.loudnessDecayCv), p.loudnessSustain, release);
	}

	void process(const Params& p, const Inputs& in, Outputs& out) {
		// --- Keyboard: lowest note, one trigger for as long as anything is held.
		uint64_t keys = in.keys & ((uint64_t(1) << kKeys) - 1);
		bool keyDown = keys != 0;
		bool gate = gateIn.process(sanitize(in.gate));
		// S-TRIG: a switch to ground. Plugged in, a low voltage is a closed
		// contact.
		bool strig = in.strigOn && !strigIn.process(sanitize(in.strig));
		bool nowOn = keyDown || gate || strig;
		bool trigger = nowOn && !on;
		on = nowOn;
		// TRIG (added): the contours attack again although the keys were not
		// all released.
		bool trigHigh = trigIn.process(sanitize(in.trig));
		if (trigHigh && !trigWas)
			trigger = true;
		trigWas = trigHigh;
		if (on) {
			// "The keyboard voltage is the lowest note depressed" [SM 2.19];
			// the V/OCT input counts as a key while its gate is high.
			float pitch = 1e9f;
			if (keyDown)
				pitch = kLowKeyVolts + lowestKey(keys) / 12.f;
			if (gate || strig)
				pitch = std::min(pitch, sanitize(in.voct, 10.f));
			target = pitch;
			bool glide = p.glideOn || glidePedal.process(sanitize(in.glidePedal));
			if (glide != glideWas) {
				glideWas = glide;
				glideCoef.x = -1e9f;
			}
			float dt = sampleTime;
			float coef = glideCoef.get(p.glide, [dt, glide](float knob) {
				return 1.f - std::exp(-dt / (glide ? glideTau(knob) : kGlideMinOhm * kGlideCap));
			});
			cv += (target - cv) * coef;
		}

		// --- Contours.
		bool release = p.decayOn || decayPedal.process(sanitize(in.decayPedal));
		float vFilter = filterContour.process(on, trigger, knobCv(p.filterAttack, in.filterAttackCv), knobCv(p.filterDecay, in.filterDecayCv), p.filterSustain, release);
		float vLoudness = loudnessContour.process(on, trigger, knobCv(p.loudnessAttack, in.loudnessAttackCv), knobCv(p.loudnessDecay, in.loudnessDecayCv), p.loudnessSustain, release);
		out.filterContour = vFilter * (10.f / kFilterContourPeak);
		out.loudnessContour = vLoudness * (10.f / kLoudnessContourPeak);
		out.kbdCv = cv;
		// A patched voltage takes the place of a contour where it acts; the
		// contours themselves go on, for their outputs.
		if (in.filterEnvOn)
			vFilter = clampf(sanitize(in.filterEnv) * 0.1f, 0.f, 1.f) * kFilterContourPeak;
		if (in.loudnessEnvOn)
			vLoudness = clampf(sanitize(in.loudnessEnv) * 0.1f, 0.f, 1.f) * kLoudnessContourPeak;

		// --- What the knobs ask for.
		float tune = clampf(p.tune, -1.f, 1.f) * kTuneSemitones / 12.f;
		float knobPitch[3];
		for (int i = 0; i < 3; i++)
			knobPitch[i] = tune + kRangeOct[std::min(std::max(p.range[i], 0), 5)];
		knobPitch[1] += clampf(p.freq2, -1.f, 1.f) * kFreqSemitones / 12.f;
		knobPitch[2] += clampf(p.freq3, -1.f, 1.f) * (p.osc3Control ? kFreqSemitones / 12.f : kFreqWideOct);
		float cutoffKnob = (-5.f + 10.f * clampf(p.cutoff, 0.f, 1.f)) - kCutoffRefDial;
		float k = cK.get(knobCv(p.emphasis, in.emphasisCv), emphasisK);
		float gain[3];
		for (int i = 0; i < 3; i++)
			gain[i] = p.oscOn[i] ? cGain[i].get(p.level[i], [](float x) { return mixGain(x, kOscMixOhm); }) : 0.f;
		float noiseGain = p.noiseOn ? cNoise.get(p.noiseLevel, [](float x) { return mixGain(x, kNoiseMixOhm); }) : 0.f;
		// EXTERNAL INPUT VOLUME: 1M; its law is not on the drawing: audio (est.).
		float extGain = cExt.get(p.extLevel, taperA);
		float modOsc = cModOsc.get(p.modMix, [](float x) { return modMixGain(1.f - x); });
		float modNoise = cModNoise.get(p.modMix, [](float x) { return modMixGain(x); });
		float wheel = kWheelTop * clampf(knobCv(p.modWheel, in.modCv), 0.f, 1.f);
		// VOLUME pots: audio law (est.).
		float volume = p.mainOn ? cVolume.get(p.volume, taperA) : 0.f;
		float phones = cPhones.get(p.phonesVolume, taperA);
		float contour = clampf(knobCv(p.contourAmount, in.contourCv), 0.f, 1.f);

		if (!primed) {
			primed = true;
			for (int i = 0; i < 3; i++) {
				sPitch[i] = knobPitch[i];
				sGain[i] = gain[i];
			}
			sCutoff = cutoffKnob;
			sContour = contour;
			sK = k;
			sNoise = noiseGain;
			sExt = extGain;
			sWheel = wheel;
			sModOsc = modOsc;
			sModNoise = modNoise;
			sVolume = volume;
			sPhones = phones;
		}
		for (int i = 0; i < 3; i++) {
			sPitch[i] += smooth * (knobPitch[i] - sPitch[i]);
			sGain[i] += smooth * (gain[i] - sGain[i]);
		}
		sCutoff += smooth * (cutoffKnob - sCutoff);
		sContour += smooth * (contour - sContour);
		sK += smooth * (k - sK);
		sNoise += smooth * (noiseGain - sNoise);
		sExt += smooth * (extGain - sExt);
		sWheel += smooth * (wheel - sWheel);
		sModOsc += smooth * (modOsc - sModOsc);
		sModNoise += smooth * (modNoise - sModNoise);
		sVolume += smooth * (volume - sVolume);
		sPhones += smooth * (phones - sPhones);

		// --- Control voltages.
		VoiceControls c;
		// PITCH wheel and the OSC. jack reach the three oscillators, as the
		// keyboard does; OSC. 3 CONTROL off cuts "the keyboard, modulation,
		// external, and pitchbend voltage on oscillator three" [SM 2.18],
		// which then sits on the lowest key.
		float common = cv + clampf(p.pitchWheel, -1.f, 1.f) * kBendSemitones / 12.f + sanitize(in.osc, 10.f);
		c.pitch[0] = common + sPitch[0] + drift[0];
		c.pitch[1] = common + sPitch[1] + drift[1];
		c.pitch[2] = (p.osc3Control ? common : kLowKeyVolts) + sPitch[2] + drift[2];
		c.modulated[0] = c.modulated[1] = p.oscMod;
		c.modulated[2] = p.oscMod && p.osc3Control;
		for (int i = 0; i < 3; i++) {
			c.wave[i] = std::min(std::max(p.wave[i], 0), 5);
			c.oscGain[i] = sGain[i];
		}
		c.noiseGain = sNoise;
		c.preFilter = in.preFilter;  // (lot 0812)
		c.preCtx = in.preCtx;
		c.pinkAudio = p.noisePink;
		c.extGain = sExt;
		c.extOn = p.extOn;
		c.ext = sanitize(in.ext, 20.f);
		// The keyboard voltage is 0 V on the lowest key [SM 2.19].
		float track = (p.kbd1 ? kTrack1 : 0.f) + (p.kbd2 ? kTrack2 : 0.f);
		c.cutoffOct = sCutoff + track * (cv - kLowKeyVolts) + sContour * vFilter * kContourOctPerVolt + sanitize(in.filter, 10.f);
		c.filterMod = p.filterMod;
		c.k = sK;
		c.modOsc = sModOsc;
		c.modNoise = sModNoise;
		c.wheel = sWheel;
		float loudness = in.loudnessOn ? clampf(sanitize(in.loudness) / kLoudnessFullVolts, 0.f, 1.25f) : 1.f;
		c.amp = vLoudness / kLoudnessContourPeak * loudness;
		c.a440 = p.a440 ? kA440Volts : 0.f;

		// SYNC (added): the timing capacitors of the three oscillators are
		// emptied, as their own reset does at the top of the ramp.
		bool syncHigh = syncIn.process(sanitize(in.sync));
		if (syncHigh && !syncWas)
			voice.osc[0].phase = voice.osc[1].phase = voice.osc[2].phase = 0.f;
		syncWas = syncHigh;

		// --- The voice, above the audio rate.
		float y = 0.f;
		float tap[6] = {};
		if (oversampling == 1) {
			y = voice.process(c);
			if (in.taps)
				readTaps(tap);
		}
		else
			for (int i = 0; i < oversampling; i++) {
				y = decimator.process(voice.process(c));
				if (in.taps) {
					readTaps(tap);
					for (int j = 0; j < 6; j++)
						tap[j] = tapDecimator[j].process(tap[j]);
				}
			}
		if (!std::isfinite(y)) {
			// Never seen; a filter that has left the rails starts again.
			voice.reset();
			decimator.design(0.42 / oversampling);
			y = 0.f;
		}
		for (int j = 0; j < 6; j++)
			tap[j] = sanitize(tap[j]);
		for (int i = 0; i < 3; i++)
			out.osc[i] = tap[i];
		out.noise = tap[3];
		out.mixer = tap[4];
		out.preVca = tap[5];

		out.high = y * sVolume;
		out.low = out.high * kLowOutput;
		// PHONES has its own VOLUME and does not go through the MAIN OUTPUT
		// switch [OM p.4].
		out.phones = y * sPhones;
		out.overload = voice.overload();
		out.gate = on;
	}
};

}  // namespace modeld
