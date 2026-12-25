// The whole RE-201: inputs, tape echo, spring reverb, tone controls, output,
// wired as in the block diagram of the service notes (Roland, RE-201/101
// Service Notes, second edition, July 30 1978, p. 2 and 4,
// https://archive.org/details/roland_RE-101_RE-201_SERVICE_NOTES). Free of
// <rack.hpp> (see tests/ and tools/render.cpp).
//
//   MIC 1, MIC 2, INSTRUMENT (switch on ECHO), FROM P.A.
//        |
//     mic amp ----------------------------------------+---> direct (cut by a
//        |                                             |     plug in FROM P.A.)
//        +--> reverb drive -> springs -> MODE 5..12 -> REVERB VOLUME --+
//        |                                                             |
//        +--> recording amp -> tape -> heads (MODE) -> pre-amp --+     |
//                  ^                                             |     |
//                  +---------------- INTENSITY <-----------------+     |
//                                                                |     |
//                              ECHO VOLUME -> BASS, TREBLE ------+-----+--> buffer amp -> H / M / L -> OUTPUT
//
// Voltages are Rack's: audio is +/-5 V nominal. Inside, 1.0 is the nominal
// level, the one that reads 0 on the VU meter.
//
// From the service notes: the block diagram above, the table of the MODE
// SELECTOR, the tape speeds, the tone controls (+/-10 dB at 100 Hz and at
// 5 kHz), the three output levels (-15, -23 and -35 dBm), the 2.5 dB that an
// instrument gains on NORMAL, the signal-to-noise ratio (60 dB), and the
// setting of INTENSITY at which the echo starts to feed itself (half way).
// Everything else is marked (est.). The service notes give no level at which
// any stage clips: what bounds a runaway echo (kTapeLimit, kPlaybackLimit,
// kOutputLimit) is estimated, and chosen so that the OUTPUT never exceeds
// 10 V.
#pragma once
#include "../../../core/FastMathD.hpp"  // (corrlis) per sample: the library's floats without its x87
#include "Spring.hpp"
#include "Tape.hpp"

#include <array>

namespace re201 {

static constexpr int kModes = 12;
// MODE SELECTOR POSITION vs ACTIVATED PB HEAD (service notes, p. 4). Bit 0 is
// playback head 1, the nearest to the record head. The switch puts the chosen
// heads in series (circuit diagram, SW 1b, 1c, 1d): their signals add up, and
// with two or three heads the echo is that much louder and feeds back that
// much more.
static constexpr int kModeHeads[kModes] = {1, 2, 4, 6, 1, 2, 4, 3, 6, 5, 7, 0};
inline bool modeHasReverb(int mode) {
	return mode >= 4;
}

// OUTPUT switch: H, M, L are -15, -23 and -35 dBm (service notes, p. 1).
static constexpr float kOutputLevel[3] = {1.f, 0.3981f, 0.1f};
// INSTRUMENT on NORMAL: -12.5 dBm at the output instead of -15 (p. 17).
static constexpr float kNormalGain = 1.3335f;
// Tape: level where the magnetisation folds over, twice the nominal level,
// which gives about 2 % of third harmonic at 0 VU (est.). The curve is a tanh,
// close to the error function proposed for tape in Valimaki, Bilbao, Smith,
// Abel, Pakarinen and Berners, "Virtual analog effects", DAFX, 2nd ed., Wiley
// 2011, as reported by Downing and Terjesen.
static constexpr float kTapeLimit = 2.f;
// The transistor stages clip about 12 dB above the nominal level (est.).
static constexpr float kAmpLimit = 4.f;
// Playback pre-amp (est.: the service notes give no clipping level). It is
// clean up to what one head reads from a tape driven hard, and gives no more
// than what one head reads from a saturated tape (kTapeLimit) plus the
// overshoot of the low cut. Without it two or three heads in series, each
// reading a saturated tape, would add up to two or three times that, and a
// runaway echo would leave the machine far louder than anything else it does.
static constexpr float kPlaybackKnee = 1.6f;
static constexpr float kPlaybackLimit = 2.4f;
// Output buffer (est.): it cannot swing further than twice the nominal level,
// 10 V in Rack, and is untouched by that ceiling up to 8.5 V. Whatever the
// settings, self-oscillation included, the OUTPUT jack stays within +/-10 V.
static constexpr float kOutputKnee = 1.7f;
static constexpr float kOutputLimit = 2.f;
// Echo path band (est.): the playback amplifier cuts below 70 Hz; the tape
// loses its treble above 8 kHz at full speed, lower in proportion when it
// runs slower (the loss depends on the wavelength on the tape); the
// amplifiers add a gentle roll-off at 6 kHz.
static constexpr float kEchoLowCut = 70.f;
static constexpr float kTapeHighCut = 8000.f;
static constexpr float kAmpHighCut = 6000.f;
// Hiss of the tape, 60 dB under the nominal level (service notes, p. 1).
static constexpr float kHiss = 0.001f * 1.732f;
// Loop gain: 1 with INTENSITY half way, where the service notes (p. 18) set
// the start of the "multiple repetition of noises"; 2 at full (est.).
static constexpr float kIntensityGain = 2.f;
static constexpr float kEchoGain = 1.5f;    // ECHO VOLUME at full (est.)
static constexpr float kReverbGain = 0.3f;  // REVERB VOLUME at full (est.)
// The three springs of the tank, by their echo times (est.: the tank, a
// Roland Z-3F, is not documented; these are the times of common tanks).
static constexpr float kSpringTime[3] = {0.031f, 0.037f, 0.043f};
static constexpr int kSprings = 3;
static constexpr int kControlRate = 16;

inline float softClip(float x, float limit) {
	return limit * fastd::tanhF(x / limit);
}

/** An amplifier with feedback: exactly linear up to `knee`, then bending
towards `limit`, which it never reaches. */
inline float kneeClip(float x, float knee, float limit) {
	float a = std::fabs(x);
	if (a <= knee)
		return x;
	float room = limit - knee;
	float y = knee + room * fastd::tanhF((a - knee) / room);
	return x < 0.f ? -y : y;
}

/** First-order filter (trapezoidal). */
struct OnePole {
	float G = 0.f, s = 0.f;
	void set(float hz, float sampleRate) {
		float g = std::tan(kPi * std::min(hz, 0.45f * sampleRate) / sampleRate);
		G = g / (1.f + g);
	}
	float lp(float x) {
		float v = (x - s) * G;
		float y = v + s;
		s = y + v;
		return y;
	}
};

/** Second-order state variable filter (trapezoidal), stable while its
frequency moves. */
struct Svf {
	float a1 = 0.f, a2 = 0.f, a3 = 0.f, k = 1.f;
	float ic1 = 0.f, ic2 = 0.f;
	void set(float hz, float q, float sampleRate) {
		float g = std::tan(kPi * std::min(hz, 0.45f * sampleRate) / sampleRate);
		k = 1.f / q;
		a1 = 1.f / (1.f + g * (g + k));
		a2 = g * a1;
		a3 = g * a2;
	}
	/** Returns the low-pass output; `high` receives the high-pass one. */
	float step(float x, float& high) {
		float v3 = x - ic2;
		float v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + a3 * v3;
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		high = x - k * v1 - v2;
		return v2;
	}
	void clear() {
		ic1 = ic2 = 0.f;
	}
};

/** One of the two tone controls: a first-order shelf, +/-12 dB at the end of
the range, placed so that the knob gives the +/-10 dB of the service notes at
100 Hz (BASS) and 5 kHz (TREBLE). */
struct Shelf {
	OnePole filter;
	float amount = 0.f;
	bool high = false;

	/** `knob` is 0..1, flat at 0.5. */
	void set(float knob, float sampleRate) {
		float gain = std::pow(10.f, 12.f * (2.f * knob - 1.f) / 20.f);
		amount = gain - 1.f;
		// A cut is the exact inverse of the boost: same shape, moved corner.
		if (high)
			filter.set(gain >= 1.f ? 4031.f : 4031.f * gain, sampleRate);
		else
			filter.set(gain >= 1.f ? 124.f : 124.f / gain, sampleRate);
	}
	float step(float x) {
		float low = filter.lp(x);
		return x + amount * (high ? x - low : low);
	}
};

struct Params {
	float mic1 = 0.f, mic2 = 0.f, instrument = 0.5f;  // volume knobs, 0..1
	int mode = 0;                                      // MODE SELECTOR, 0..11
	float bass = 0.5f, treble = 0.5f;
	float reverb = 0.5f;     // REVERB VOLUME
	float rate = 0.5f;       // REPEAT RATE: right is faster, shorter echoes
	float intensity = 0.3f;
	float echo = 0.5f;       // ECHO VOLUME
	bool normal = false;     // INSTRUMENT switch: false ECHO, true NORMAL
	int outputLevel = 0;     // H, M, L
	bool power = true;
};

struct Inputs {
	// Front panel of the hardware
	float mic1 = 0.f, mic2 = 0.f, instrument = 0.f;
	float fromPa = 0.f;
	bool paOn = false;  // a plug in FROM P.A. cuts the direct sound
	float foot = 0.f;   // ECHO CANCEL foot switch: high cancels
	// What Rack needs and the hardware lacks
	float rateCv = 0.f;       // 10 V = the whole travel of REPEAT RATE
	float intensityCv = 0.f;  // 10 V = the whole travel of INTENSITY
	float clock = 0.f;
	bool clockOn = false;
};

struct Outputs {
	float audio = 0.f;
	float vu = 0.f;     // 1.0 = 0 VU
	float peak = 0.f;   // PEAK LEVEL lamp, 0..1
	float speed = 0.f;  // of the tape, cm/s
	bool echoCancelled = false;
};

struct Engine {
	float sampleRate = 48000.f;
	Tape tape;
	Transport transport;
	std::array<SpringLine, kSprings> springs;
	bool reverbIdle = true;

	Svf lowCut, tapeLoss;
	OnePole ampLoss, recordLoss;
	Shelf bassShelf, trebleShelf;
	float playback = 0.f;
	float heads[kHeads] = {};
	uint32_t rng = 0x9E3779B9u;

	// Smoothed controls
	float sMic1 = 0.f, sMic2 = 0.f, sInst = 0.f, sNormal = 0.f, sDirect = 1.f;
	float sHead[kHeads] = {}, sReverb = 0.f, sEcho = 0.f, sIntensity = 0.f;
	float sLevel = 1.f, sPower = 0.f, sBass = 0.5f, sTreble = 0.5f;
	float smoothCoef = 0.f, controlCoef = 0.f;
	int controlPhase = 0;

	// Meter
	float vu1 = 0.f, vu2 = 0.f, peakEnv = 0.f;
	float vuCoef = 0.f, peakDecay = 0.f;

	// Clock
	bool clockHigh = false, clockSeen = false;
	int clockCount = 0;
	float clockPeriod = 0.f;  // seconds, 0 while unknown

	Engine() {
		bassShelf.high = false;
		trebleShelf.high = true;
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		sampleRate = clampf(sr, 8000.f, 768000.f);
		transport.setSampleRate(sampleRate);
		for (int i = 0; i < kSprings; i++)
			springs[i].configure(kSpringTime[i], sampleRate, 0x1234567u + 0x1111111u * i);
		reverbIdle = true;
		smoothCoef = 1.f - std::exp(-1.f / (0.005f * sampleRate));
		controlCoef = 1.f - std::exp(-kControlRate / (0.02f * sampleRate));
		// VU ballistics: two stages, about 300 ms to settle.
		vuCoef = 1.f - std::exp(-1.f / (0.065f * sampleRate));
		peakDecay = std::exp(-1.f / (0.08f * sampleRate));
		lowCut.set(kEchoLowCut, 0.707f, sampleRate);
		ampLoss.set(kAmpHighCut, sampleRate);
		recordLoss.set(12000.f, sampleRate);
		controlPhase = 0;
		// What is on the tape was recorded at the old rate.
		clearSound();
	}

	/** Silence, the tape blank. Member by member: the springs are too big
	for a temporary on the audio thread's stack. */
	void clearSound() {
		tape.clear();
		for (SpringLine& s : springs)
			s.clear();
		reverbIdle = true;
		lowCut.clear();
		tapeLoss.clear();
		ampLoss.s = recordLoss.s = 0.f;
		bassShelf.filter.s = trebleShelf.filter.s = 0.f;
		playback = 0.f;
		for (float& h : heads)
			h = 0.f;
		vu1 = vu2 = peakEnv = 0.f;
	}

	void reset() {
		clearSound();
		transport.reset();
		clockHigh = clockSeen = false;
		clockCount = 0;
		clockPeriod = 0.f;
	}

	/** Delay of playback head k at the present speed of the motor, in seconds. */
	float headDelay(int k) const {
		return kHeadCm[k] / std::max((float) transport.motor, kSpeedFloor);
	}

	/** Longest delay a clock can ask of head 1: head 3 must stay in the buffer. */
	float syncDelayMax() const {
		float room = 0.9f * Tape::kSize / sampleRate;
		return std::min(kSyncDelayMax, room * kHeadCm[0] / kHeadCm[2]);
	}

	/** Speed the motor is asked for. */
	float targetSpeed(const Params& p, const Inputs& in) {
		if (in.clockOn && clockPeriod > 0.f) {
			// Head 1 repeats once per clock. A clock too fast or too slow for
			// the tape is taken an octave lower or higher.
			float delay = clockPeriod;
			float shortest = kHeadCm[0] / kSpeedMax, longest = syncDelayMax();
			while (delay < shortest)
				delay *= 2.f;
			while (delay > longest)
				delay *= 0.5f;
			return delayToSpeed(std::max(delay, shortest));
		}
		// REPEAT RATE: an even glide in pitch from one end to the other (est.).
		float knob = clampf(p.rate + 0.1f * sanitize(in.rateCv), 0.f, 1.f);
		return kSpeedMin * fastd::powF(kSpeedMax / kSpeedMin, knob);
	}

	void readClock(const Inputs& in) {
		if (!in.clockOn) {
			clockHigh = clockSeen = false;
			clockPeriod = 0.f;
			return;
		}
		float v = sanitize(in.clock);
		clockCount++;
		if (!clockHigh && v >= 1.f) {
			clockHigh = true;
			// Periods from 1 ms to 4 s are believed.
			float period = clockCount / sampleRate;
			if (clockSeen && period > 0.001f && period < 4.f)
				clockPeriod = period;
			clockSeen = true;
			clockCount = 0;
		}
		else if (clockHigh && v < 0.5f) {
			clockHigh = false;
		}
		if (clockCount > 4.f * sampleRate) {
			// The clock has stopped: the next edge starts a new measure.
			clockSeen = false;
			clockCount = 0;
		}
	}

	void process(const Params& p, const Inputs& in, Outputs& out) {
		int mode = std::min(std::max(p.mode, 0), kModes - 1);
		bool reverbOn = modeHasReverb(mode);
		float speedNorm = clampf((float) transport.motor, kSpeedMin, kSpeedMax) / kSpeedMax;

		// --- A few times per millisecond: filters that follow the controls ------
		if (controlPhase == 0) {
			sBass += controlCoef * (clampf(p.bass, 0.f, 1.f) - sBass);
			sTreble += controlCoef * (clampf(p.treble, 0.f, 1.f) - sTreble);
			bassShelf.set(sBass, sampleRate);
			trebleShelf.set(sTreble, sampleRate);
			// Below the range of the motor (clock only) the treble is not cut
			// further: a liberty, so that long synchronised echoes stay usable.
			tapeLoss.set(kTapeHighCut * speedNorm, 0.6f, sampleRate);
		}
		controlPhase = (controlPhase + 1) % kControlRate;

		// --- Controls, without zipper noise --------------------------------------
		float c = smoothCoef;
		// Linear potentiometers ("B" in the parts list); half way is unity.
		sMic1 += c * (2.f * clampf(p.mic1, 0.f, 1.f) - sMic1);
		sMic2 += c * (2.f * clampf(p.mic2, 0.f, 1.f) - sMic2);
		sInst += c * (2.f * clampf(p.instrument, 0.f, 1.f) - sInst);
		sNormal += c * ((p.normal ? 1.f : 0.f) - sNormal);
		sDirect += c * ((in.paOn ? 0.f : 1.f) - sDirect);
		for (int k = 0; k < kHeads; k++)
			sHead[k] += c * (((kModeHeads[mode] >> k) & 1 ? 1.f : 0.f) - sHead[k]);
		sReverb += c * ((reverbOn ? clampf(p.reverb, 0.f, 1.f) : 0.f) - sReverb);
		sEcho += c * (clampf(p.echo, 0.f, 1.f) - sEcho);
		sIntensity += c * (clampf(p.intensity + 0.1f * sanitize(in.intensityCv), 0.f, 1.f) - sIntensity);
		sLevel += c * (kOutputLevel[std::min(std::max(p.outputLevel, 0), 2)] - sLevel);
		sPower += c * ((p.power ? 1.f : 0.f) - sPower);

		// --- Inputs ---------------------------------------------------------------
		// The hardware's MIC inputs are 26 dB more sensitive than INSTRUMENT
		// (-50 against -24 dBm). Here the three take the same Rack level.
		float instrument = sanitize(in.instrument) * 0.2f * sInst;
		float bus = sanitize(in.mic1) * 0.2f * sMic1 + sanitize(in.mic2) * 0.2f * sMic2
			+ instrument * (1.f - sNormal) + sanitize(in.fromPa) * 0.2f;
		float micAmp = softClip(bus, kAmpLimit);

		// --- Transport --------------------------------------------------------------
		readClock(in);
		bool cancel = sanitize(in.foot) >= 1.f;
		// Without power the solenoid lets go of the pinch roller at once and the
		// motor coasts down.
		float speed = transport.step(p.power ? targetSpeed(p, in) : 0.f, p.power && !cancel);
		bool moving = speed >= kSpeedFloor;
		if (moving) {
			tape.advance(speed / sampleRate);
			for (int k = 0; k < kHeads; k++)
				heads[k] = tape.play(k);
		}
		// A tape that stands still induces nothing in the heads: what they
		// last read stays there and the low cut of the pre-amp lets it die.

		// --- Playback pre-amp -------------------------------------------------------
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		float hiss = moving ? kHiss * ((rng >> 8) * (2.f / 16777216.f) - 1.f) : 0.f;
		float sum = sHead[0] * heads[0] + sHead[1] * heads[1] + sHead[2] * heads[2];
		float high;
		lowCut.step(sum + hiss * (kModeHeads[mode] ? 1.f : 0.f), high);
		playback = kneeClip(ampLoss.lp(high), kPlaybackKnee, kPlaybackLimit);

		// --- Recording ----------------------------------------------------------------
		float rec = micAmp + kIntensityGain * sIntensity * playback;
		float level = std::fabs(rec);
		vu1 += vuCoef * (level - vu1);
		vu2 += vuCoef * (vu1 - vu2);
		peakEnv = std::max(level, peakEnv * peakDecay);
		if (moving) {
			float unused;
			float onTape = softClip(recordLoss.lp(rec), kTapeLimit);
			tape.record(tapeLoss.step(onTape, unused));
		}

		// --- Reverb -------------------------------------------------------------------
		float reverb = 0.f;
		if (reverbOn || sReverb > 1e-4f) {
			for (SpringLine& s : springs)
				reverb += s.step(micAmp);
			reverb *= kReverbGain * sReverb;
			reverbIdle = false;
		}
		else if (!reverbIdle) {
			for (SpringLine& s : springs)
				s.clear();
			reverbIdle = true;
		}

		// --- Output -------------------------------------------------------------------
		float echo = trebleShelf.step(bassShelf.step(kEchoGain * sEcho * playback));
		float mix = micAmp * sDirect + instrument * sNormal * kNormalGain + echo + reverb;
		float audio = 5.f * sPower * sLevel * kneeClip(softClip(mix, kAmpLimit), kOutputKnee, kOutputLimit);
		if (!std::isfinite(audio)) {
			// Should never happen; if it does, start again from silence.
			clearSound();
			audio = 0.f;
		}
		out.audio = audio;
		// 0 VU for a sine of nominal level, whose rectified mean is 2 / pi.
		out.vu = sPower * vu2 * (kPi / 2.f);
		// The lamp starts to glow at 0 VU (service notes, p. 17) and is full
		// 3 dB above (est.).
		out.peak = sPower * clampf((peakEnv - 1.f) / 0.41f, 0.f, 1.f);
		out.speed = speed;
		out.echoCancelled = cancel;
	}
};

}  // namespace re201
