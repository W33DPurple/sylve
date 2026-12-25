// The Electro-Harmonix Deluxe Memory Man: a preamplifier that overdrives, a
// compander around two MN3005 bucket-brigade lines in series, a clock whose
// frequency is the DELAY knob and which a slow oscillator wobbles (chorus,
// vibrato), and the feedback that makes the repeats. Free of <rack.hpp> (see
// tests/ and tools/render.cpp).
//
//   INPUT -> preamp (LEVEL, overload lamp) -+----------------------------> DIRECT OUT
//                                           |                   +- dry -+
//                                           +-------------------+     BLEND -> ECHO OUT
//                                           |                   +- wet -+
//                                           v                       |
//        +--------------------------------> + -> compressor -> filter -> MN3005 A
//        |                                                                  |
//        +-- FEEDBACK <-- expander <-- filters <-- MN3005 B <---------------+
//
//                  DELAY -> 4047 clock <- CHORUS-VIBRATO depth <- LFO (two speeds)
//
// Sources, in ref/:
//   [Sch]    the schematic "Electro Harmonix Deluxe Memory Man" as redrawn and
//            circulated among builders (dmm_schematic_1.pdf: 2 x MN3005, CD4047,
//            NE570, 4558). Values are quoted as read on it.
//   [MN3005] Panasonic data sheet (mn3005.pdf).
//   [4047]   CD4047B data sheet: astable period at Q and /Q, 4.40 R C.
//   [NE570]  NE570 data sheet: the rectifier averages through an internal 10k
//            into its external capacitor; a 2:1 compressor and its inverse.
//   The bucket-brigade line itself is the one of the Juno-106 chorus
//   (JUNO106/src/dsp/Chorus.hpp, same author): a shift register at the clock
//   rate whose steps are laid band-limited on the samples of the host.
// What these do not give is marked (est.).
//
// Voltages: Rack's audio is +/-5 V. Inside, 1.0 is 2.5 V of the circuit, the
// line level of a synthesizer (est.: the unit was made for the 0.1 to 0.5 V of
// a guitar, with LEVEL to bring it up; with LEVEL right down the preamp has a
// gain of 1 and the module too).
#pragma once
#include "Common.hpp"

namespace memoryman {

using namespace modfx;

static constexpr float kVolt = 1.f / 2.5f;  // one volt of the circuit

// --- The lines ---------------------------------------------------------------
// Two MN3005 of 4096 stages each [Sch; MN3005]. A bucket-brigade line takes
// one sample per clock period and needs two stages to carry it: the delay is
// stages / (2 f), i.e. 4096 samples at the clock rate.
static constexpr int kBbdStages = 2 * 4096;
static constexpr int kHeld = kBbdStages / 2;

// --- Clock ---------------------------------------------------------------------
// A CD4047 astable: period 4.40 R C at the outputs that clock the lines
// [4047]. R is 5.6k in series with the 100k DELAY pot, C is 240 pF [Sch].
// With these the delay would run from 24 to 457 ms; the unit is sold for
// 550 ms, which 50 pF more explain (est.: the board, the pins of the 4047
// and the network of the chorus on the same node):
//   DELAY at minimum: 4096 * 4.40 * 5.6k * 290 pF   =  29.3 ms (clock 140 kHz)
//   DELAY at maximum: 4096 * 4.40 * 105.6k * 290 pF = 552 ms   (clock 7.42 kHz)
static constexpr float kClockR = 5.6e3f;
static constexpr float kDelayPot = 100e3f;
static constexpr float kClockC = 240e-12f + 50e-12f;
static constexpr float kAstable = 4.40f;

/** Clock frequency for a position of DELAY, 0..1 (a linear pot, est.). */
inline float clockHz(float delayKnob) {
	return 1.f / (kAstable * (kClockR + kDelayPot * clampf(delayKnob, 0.f, 1.f)) * kClockC);
}
/** Delay of the two lines for a clock frequency. */
inline float delayOf(float clock) {
	return 0.5f * kBbdStages / clock;
}
static const float kDelayMin = delayOf(clockHz(0.f));
static const float kDelayMax = delayOf(clockHz(1.f));
/** Position of DELAY that gives a delay, in seconds. */
inline float knobForDelay(float seconds) {
	float r = seconds / (kHeld * kAstable * kClockC);
	return clampf((r - kClockR) / kDelayPot, 0.f, 1.f);
}

// --- Modulation ----------------------------------------------------------------
// A triangle oscillator, an integrator and a Schmitt trigger around a 4558
// [Sch]: 900k into the integrator, the trigger turning round at 120k / 900k
// of its swing, so a period of 4 * 900k * C * 120 / 900. The switch picks the
// capacitor: two 4.7 uF back to back (2.35 uF) for CHORUS, two 1 uF (0.5 uF)
// for VIBRATO (est.: the way the switch is wired cannot be read with
// certainty on the drawing):
//   CHORUS:  4 * 900k * 2.35 uF * 0.1333 = 1.128 s, 0.887 Hz
//   VIBRATO: 4 * 900k * 0.5 uF * 0.1333  = 0.240 s, 4.17 Hz
static constexpr float kChorusHz = 0.887f;
static constexpr float kVibratoHz = 4.17f;
// How far the knob pulls the clock: +/-3 % (est.; the network of 27k, 7.5k
// and 2.7k on the timing node is not solved here). The pitch then wobbles by
// at most twice that, when the delay is half a period of the oscillator.
static constexpr float kModDepth = 0.03f;

// --- Preamp --------------------------------------------------------------------
// A 4558 with the 1M LEVEL pot in its feedback and 22k to ground [Sch]. Taken
// as a pot whose wiper feeds the inverting input (est.: the reading that
// makes the travel usable), the gain is
//   (22k + 1M) / (22k + (1 - a) 1M): 1 at the bottom, 2 half way, 46 at the top.
static constexpr float kLevelFoot = 22e3f;
static constexpr float kLevelPot = 1e6f;
inline float preampGain(float level) {
	float a = clampf(level, 0.f, 1.f);
	return (kLevelFoot + kLevelPot) / (kLevelFoot + (1.f - a) * kLevelPot);
}
// A 4558 on a single 15 V supply swings about 6 V each way around the middle
// (est.): that is where the preamp, the mixer and the compander clip.
static constexpr float kAmpLimit = 6.f * kVolt;
// The OVERLOAD lamp comes on a little before (est.: 80 % of the swing).
static constexpr float kOverload = 0.8f * kAmpLimit;

// --- Compander -------------------------------------------------------------------
// NE570: the rectifier's capacitor is 1 uF [Sch], averaged through 10k
// [NE570]: 10 ms.
static constexpr float kCompanderTau = 0.010f;
// The level at which the compander has a gain of 1. The trimmers of the unit
// set it; here it puts a nominal input (1.0) at 0.45 in the lines, i.e.
// 1.1 V peak, the 0.78 V RMS at which [MN3005] gives 1 % of distortion (est.).
static constexpr float kCompanderRef = 0.2f;
// The compressor cannot amplify silence for ever: 40 dB (est.).
static constexpr float kCompressorMaxGain = 100.f;
// Hiss of the stages before the compressor, about 88 dB under the nominal
// level and dull like the stages it comes from, which are low-pass filters
// (est.). Amplified by the compressor at rest, it is what the repeats grow
// from when FEEDBACK is turned up with nothing playing. The figure is the
// amplitude of a uniform noise at 48 kHz, before its 3 kHz low-pass.
static constexpr float kInputNoise = 1.5e-4f;
static constexpr float kInputNoiseHz = 3000.f;
// 0.22 uF into the 20k input of the NE570 [Sch; NE570]: 36 Hz.
static constexpr float kLowCutHz = 36.f;

// --- Filters (why the repeats are dark) ---------------------------------------
// Before the lines [Sch]: a Sallen-Key stage, 24k and 16k, 2.7 nF twice, gain
// 1 + 33k / 33k = 2: f = 1 / (2 pi sqrt(24k 16k) 2.7n) = 3.01 kHz,
// Q = 1 / (3 - 2) = 1 (the equal-component formula; est. for unequal
// resistors); then 1k and 33 nF: 4.82 kHz.
// After the lines [Sch]: 16k, 16k, 2.7 nF twice, gain 1 + 24.3k / 33.2k = 1.73:
// 3.68 kHz, Q = 1 / (3 - 1.73) = 0.79; 470 ohms and 47 nF: 7.2 kHz; then 15k,
// 16k, 2.7 nF twice, gain 1 + 15k / 39.1k = 1.38: 3.80 kHz, Q 0.62.
// Their gains at low frequencies are made 1: the trimmers do that.
static constexpr float kPreHz = 3010.f, kPreQ = 1.f, kPrePoleHz = 4820.f;
static constexpr float kPost1Hz = 3680.f, kPost1Q = 0.79f, kPostPoleHz = 7200.f;
static constexpr float kPost2Hz = 3800.f, kPost2Q = 0.62f;

// --- The lines' own limits [MN3005] ------------------------------------------
// 1 % of distortion at 0.78 V RMS (1.10 V peak). For a tanh of limit L the
// third harmonic is (A / L)^2 / 12: L = 1.10 / sqrt(0.12) = 3.18 V.
static constexpr float kBbdLimit = 3.18f * kVolt;
// Signal to noise 75 dB under 1 V RMS: 0.18 mV for one line, 0.25 mV for two,
// 1e-4 here. Put into each bucket as a uniform noise of +/-3.5e-4, it is
// about that once the filters have taken what lies above 3 kHz.
static constexpr float kBbdNoise = 3.5e-4f;

// FEEDBACK: gain of the loop at full, 1.4 (est.): the repeats sustain
// themselves from about 7 on the knob and grow beyond.
static constexpr float kFeedbackGain = 1.4f;

/** Two MN3005 in series. The input is taken at each clock edge, wherever it
falls between two samples of the host, and comes out 4096 edges later as a
step; each step is laid on the two samples around it with a two-sample
polynomial so that the staircase does not alias more than the real one. The
memory is the 4096 buckets, whatever the sample rate of the host: nothing to
allocate. */
struct BbdLine {
	float bucket[kHeld] = {};
	int pos = 0;
	float clock = 0.f;      // phase of the clock, in periods
	float held = 0.f;       // the step on the output
	float last = 0.f;       // the sample being built
	Noise noise;

	void clear() {
		for (float& b : bucket)
			b = 0.f;
		pos = 0;
		clock = 0.f;
		held = last = 0.f;
	}

	/** `x` and `previous` are the input now and one sample ago, `rate` the
	clock frequency over the sample rate. */
	float process(float x, float previous, float rate) {
		float before = 0.f, now = 0.f;
		clock += rate;
		while (clock >= 1.f) {
			clock -= 1.f;
			// The edge fell `t` samples ago.
			float t = clampf(clock / rate, 0.f, 1.f);
			float in = x + (previous - x) * t;
			// The buckets saturate; each adds its noise.
			in = kBbdLimit * std::tanh(in * (1.f / kBbdLimit)) + kBbdNoise * noise.next();
			float out = bucket[pos];
			bucket[pos] = in;
			pos = (pos + 1) & (kHeld - 1);
			float step = out - held;
			held = out;
			before += step * 0.5f * t * t;
			now -= step * 0.5f * (1.f - t) * (1.f - t);
		}
		float y = last + before;
		last = held + now;
		return y;
	}
};

struct Params {
	float level = 0.f;       // LEVEL, 0..1
	float blend = 0.5f;      // BLEND: 0 dry, 1 echo only
	float feedback = 0.3f;
	float delay = 0.5f;      // DELAY: right is longer
	float depth = 0.f;       // CHORUS-VIBRATO knob
	bool vibrato = false;    // the slide switch: false CHORUS, true VIBRATO
	bool engaged = true;     // the foot switch
	bool power = true;
};

struct Inputs {
	float in = 0.f;
	// What Rack needs and the hardware lacks
	float inR = 0.f;
	bool rOn = false;        // a second unit on the same clock
	float timeCv = 0.f;      // 10 V = the whole travel of DELAY
	float clock = 0.f;
	bool clockOn = false;
};

struct Outputs {
	float echo = 0.f, echoR = 0.f;
	float direct = 0.f;
	float overload = 0.f;    // the lamp, 0..1
	float delay = 0.f;       // of the lines, in seconds, modulation aside
	float clock = 0.f;       // of the lines, in Hz, modulation included
};

/** Everything between the mixer and the BLEND pot, for one channel. */
struct Path {
	OnePole lowCut, prePole, postPole, hissPole;
	float hiss = kInputNoise;
	Biquad pre, post1, post2;
	BbdLine line;
	Noise noise;
	float compEnv = 0.f, expEnv = 0.f;
	float previous = 0.f;   // input of the line one sample ago
	float wet = 0.f;        // output of the expander, fed back

	void setSampleRate(float sr) {
		lowCut.set(kLowCutHz, sr);
		hissPole.set(kInputNoiseHz, sr);
		// The same noise per hertz whatever the sample rate.
		hiss = kInputNoise * std::sqrt(sr / 48000.f);
		pre.setLowpass(kPreHz, kPreQ, sr);
		prePole.set(kPrePoleHz, sr);
		post1.setLowpass(kPost1Hz, kPost1Q, sr);
		postPole.set(kPostPoleHz, sr);
		post2.setLowpass(kPost2Hz, kPost2Q, sr);
	}
	void clear() {
		lowCut.clear();
		hissPole.clear();
		prePole.clear();
		postPole.clear();
		pre.clear();
		post1.clear();
		post2.clear();
		line.clear();
		compEnv = expEnv = 0.f;
		previous = wet = 0.f;
	}

	/** `dry`: output of the preamp. Returns the echo. */
	float process(float dry, float feedback, float rate, float envCoef) {
		// Mixer, then the 2:1 compressor: its gain is the inverse of the
		// average of its own output.
		float sum = ampClip(dry + feedback * wet, kAmpLimit);
		float x = lowCut.hp(sum) + hissPole.lp(hiss * noise.next());
		float gain = std::min(kCompanderRef / std::max(compEnv, 1e-9f), kCompressorMaxGain);
		float y = ampClip(x * gain, kAmpLimit);
		// Average of a rectified sine, scaled to read its peak.
		compEnv += envCoef * (std::fabs(y) * (0.5f * kPi) - compEnv);

		float in = prePole.lp(pre.process(y));
		float out = line.process(in, previous, rate);
		previous = in;
		float w = post2.process(postPole.lp(post1.process(out)));

		// The expander undoes the compressor: quiet repeats, and the hiss of
		// the lines with them, are pushed down.
		expEnv += envCoef * (std::fabs(w) * (0.5f * kPi) - expEnv);
		wet = ampClip(w * expEnv * (1.f / kCompanderRef), kAmpLimit);
		return wet;
	}
};

struct Engine {
	float sampleRate = 48000.f;
	Path left, right;
	bool rightIdle = true;
	ClockReader clockIn;
	float lfo = 0.f, direction = 1.f;   // triangle, -1..1
	float overload = 0.f, overloadDecay = 0.f;
	// Smoothed controls
	float sGain = 1.f, sBlend = 0.5f, sFeedback = 0.f, sKnob = 0.5f, sDepth = 0.f;
	float sEngaged = 1.f, sPower = 0.f;
	float smoothCoef = 0.f, knobCoef = 0.f, envCoef = 0.f;

	Engine() {
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		sampleRate = clampf(sr, 8000.f, 768000.f);
		left.setSampleRate(sampleRate);
		right.setSampleRate(sampleRate);
		smoothCoef = lagCoef(0.005f, sampleRate);
		// A hand does not turn DELAY in less than this, and a clock that
		// changes tempo is followed the same way: the pitch glides, it does
		// not jump.
		knobCoef = lagCoef(0.03f, sampleRate);
		envCoef = lagCoef(kCompanderTau, sampleRate);
		overloadDecay = std::exp(-1.f / (0.08f * sampleRate));
		clearSound();
	}

	void clearSound() {
		left.clear();
		right.clear();
		rightIdle = true;
		overload = 0.f;
	}

	void reset() {
		clearSound();
		clockIn.reset();
		lfo = 0.f;
		direction = 1.f;
	}

	/** Where DELAY is, counting the control voltage and the clock. */
	float knobTarget(const Params& p, const Inputs& in) const {
		if (in.clockOn && clockIn.period > 0.f) {
			// One repeat per clock. A clock too fast or too slow for the
			// lines is taken an octave lower or higher.
			float delay = clockIn.period;
			while (delay < kDelayMin)
				delay *= 2.f;
			while (delay > kDelayMax)
				delay *= 0.5f;
			return knobForDelay(std::max(delay, kDelayMin));
		}
		return clampf(p.delay + 0.1f * sanitize(in.timeCv), 0.f, 1.f);
	}

	/** Delay of the lines right now, modulation aside. */
	float delaySeconds() const {
		return delayOf(clockHz(sKnob));
	}

	void process(const Params& p, const Inputs& in, Outputs& out) {
		float c = smoothCoef;
		sGain += c * (preampGain(p.level) - sGain);
		sBlend += c * (clampf(p.blend, 0.f, 1.f) - sBlend);
		sFeedback += c * (kFeedbackGain * clampf(p.feedback, 0.f, 1.f) - sFeedback);
		sDepth += c * (kModDepth * clampf(p.depth, 0.f, 1.f) - sDepth);
		sEngaged += c * ((p.engaged ? 1.f : 0.f) - sEngaged);
		sPower += c * ((p.power ? 1.f : 0.f) - sPower);

		clockIn.process(in.clock, in.clockOn, sampleRate);
		sKnob += knobCoef * (knobTarget(p, in) - sKnob);

		// The oscillator of the chorus and of the vibrato
		lfo += direction * 4.f * (p.vibrato ? kVibratoHz : kChorusHz) / sampleRate;
		if (lfo > 1.f) {
			lfo = 2.f - lfo;
			direction = -1.f;
		}
		else if (lfo < -1.f) {
			lfo = -2.f - lfo;
			direction = 1.f;
		}
		float rate = clockHz(sKnob) * (1.f + sDepth * lfo) / sampleRate;

		// Preamp. Without power nothing moves in the lines either.
		float driven = sGain * 0.2f * sanitize(in.in);
		float dry = ampClip(driven, kAmpLimit);
		float level = std::fabs(driven);
		float wet = left.process(dry * sPower, sFeedback, rate, envCoef);
		float dryR = dry, wetR = wet;
		if (in.rOn) {
			float drivenR = sGain * 0.2f * sanitize(in.inR);
			dryR = ampClip(drivenR, kAmpLimit);
			level = std::max(level, std::fabs(drivenR));
			wetR = right.process(dryR * sPower, sFeedback, rate, envCoef);
			rightIdle = false;
		}
		else if (!rightIdle) {
			right.clear();
			rightIdle = true;
		}
		overload = std::max(level >= kOverload ? 1.f : 0.f, overload * overloadDecay);

		// BLEND is a pot between the dry sound and the echo; the foot switch
		// takes the echo away from it and leaves the dry sound.
		float b = sBlend * sEngaged;
		float gain = 5.f * sPower;
		float echo = gain * (dry + b * (wet - dry));
		float echoR = gain * (dryR + b * (wetR - dryR));
		if (!std::isfinite(echo) || !std::isfinite(echoR)) {
			// Should never happen; if it does, start again from silence.
			clearSound();
			echo = echoR = 0.f;
		}
		out.echo = echo;
		out.echoR = echoR;
		out.direct = gain * dry;
		out.overload = p.power ? overload : 0.f;
		out.delay = delaySeconds();
		out.clock = rate * sampleRate;
	}
};

}  // namespace memoryman
