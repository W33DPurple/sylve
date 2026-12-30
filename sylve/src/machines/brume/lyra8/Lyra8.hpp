#pragma once
#include <vector>
// SOMA Laboratory LYRA-8, "organismic synthesizer" (Vlad Kreimer, 2016): the
// engine. Header-only C++17, free of <rack.hpp>, nothing allocated after
// construction (the two delay lines are arrays of the object).
//
// Sources (ref/SOURCES.md):
//   [Manual]  LYRA-8 user manual, version 2.0 (2020), SOMA. The numbers in
//             brackets are the callouts of its "Controls description"
//             ([Manual 5] = the MOD knobs), [Manual spec] its specifications.
//   [SOS]     Sound On Sound review of the Lyra-8, August 2017 (notes in
//             ref/sos_review_notes.md).
//   (est.)    an estimate: no schematic of the Lyra-8 is published; the value
//             was chosen to give the behaviour the manual describes.
//
// The structure is the manual's ([Manual], "Structure"): eight voices in four
// pairs (12, 34, 56, 78) and two groups (1234, 5678). Each voice has its TUNE;
// SHARP, MOD, the modulation source switch and FAST act on a pair; PITCH and
// HOLD on a group; VIBRATO, TOTAL FB and the FM structure switch on all eight.
// Each voice has its own envelope, opened by a touch sensor, and the envelope
// is part of the oscillator: it changes the pitch and the waveform a little,
// and the weight a voice has as an FM source ("the voice's impact on FM
// synthesis will decrease along with the decay of its envelope"). Then the
// HYPER LFO (two square LFOs added or multiplied, LINK = A modulates B), the
// MOD DELAY (two lines with cross-feedback, their times modulated by the LFO,
// by their own output or by CV DELAY), and the DISTORTION last, after the
// delay ([Manual 21-23]). TOTAL FB takes the output (after the distortion) in
// place of the LFO as the modulation source of the voices ([Manual 10]).
//
// What a host adds (none of it on the hardware; all neutral by default):
//   Inputs::hz[v]      a frequency for voice v in place of TUNE x PITCH (a
//                      host that tunes the voices on notes, BRUME's pads);
//   Inputs::transpose  1 V/oct on the eight voices;
//   Params::release    a release time constant in place of the machine's;
//   Params::phaseReset the oscillator of a voice restarts at its touch;
//   Params::stereo     the two delay lines left and right (the hardware is
//                      mono: Outputs::audio is the machine's output);
//   Params::noise      the hiss of the output and of the delay (1 = as the
//                      manual describes it, 0 = none).
// Not modelled: the crosstalk between the voices ([Manual], "Noise and
// bleed": silent voices heard faintly in the sound of the ones that play), the
// skin moisture of the sensors.
#include "../../../core/FastMathD.hpp"  // (corrlis) per sample: the library's floats without its x87
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace lyra8 {

constexpr int kVoices = 8;
constexpr int kPairs = 4;
constexpr int kGroups = 2;
constexpr float kPi = 3.14159265358979f;

/// The three positions of a pair's modulation source switch [Manual 6]:
/// down = LFO CV, middle = off, up = the voices of another pair.
enum ModSource { SRC_LFO = 0, SRC_OFF = 1, SRC_VOICES = 2 };

// --- the laws of the controls ---------------------------------------------------------
// TUNE [Manual 3]: "in a range from tens to thousands of hertz"; voices 1 and 2
// lower than 3-6, voices 7 and 8 "twice as high as voices 3 through 6"; [SOS]:
// the range "starts somewhere in LFO territory". Exponential law (est.), the
// low end of each voice (est.): 10 Hz for 1-2 (an octave under 3-6), 20 Hz for
// 3-6, 40 Hz for 7-8, over 6.64 octaves (20 Hz .. 2 kHz on 3-6).
constexpr float kTuneLowHz[kVoices] = {10.f, 10.f, 20.f, 20.f, 20.f, 20.f, 40.f, 40.f};
constexpr float kTuneOctaves = 6.6439f;
// PITCH [Manual 7]: transposes a group, intervals kept; "close to maximum is the
// normal position". Exponential (est.): 3 octaves of travel, unity at 0.85
// (2.55 octaves down at 0, 0.45 up at the top).
constexpr float kPitchNormal = 0.85f;
constexpr float kPitchOctaves = 3.f;
// HYPER LFO FREQ A and B [Manual 12]: no range given (est.): 0.05 Hz to 102 Hz,
// exponential, so that the top reaches the audio range the LFO's FM mode wants.
constexpr float kLfoLowHz = 0.05f;
constexpr float kLfoOctaves = 11.f;
// MOD DELAY TIME [Manual 15]: no range given. [Manual] "Step 4": a reverb-like
// effect between 12 and 3 o'clock, a chorus near the minimum, audible noise at
// the maximum where "the circuitry allows using the delay far above its normal
// time". Exponential (est.): 2 ms .. 1 s (45 ms at 12 o'clock, 210 ms at 3).
constexpr float kTimeMin = 0.002f;
constexpr float kTimeMax = 1.0f;

inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
inline float clamp01(float x) { return clampf(x, 0.f, 1.f); }

/// Hz of voice v (0-7) for a TUNE position, PITCH at its normal place.
inline float tuneHz(int v, float tune) { return kTuneLowHz[v & 7] * std::exp2(kTuneOctaves * clamp01(tune)); }
/// The ratio a PITCH position gives its group.
inline float pitchRatio(float pitch) { return std::exp2(kPitchOctaves * (clamp01(pitch) - kPitchNormal)); }
/// The TUNE position that gives voice v the frequency `hz` with PITCH at
/// `pitch` (clamped to the knob's travel): how a host or a preset tunes a
/// voice on a note exactly.
inline float tuneFor(int v, float hz, float pitch = kPitchNormal) {
	float base = kTuneLowHz[v & 7] * pitchRatio(pitch);
	return clamp01(std::log2(std::max(hz, 1e-3f) / base) / kTuneOctaves);
}
inline float lfoHz(float x) { return kLfoLowHz * std::exp2(kLfoOctaves * clamp01(x)); }
inline float delaySeconds(float x) { return kTimeMin * std::pow(kTimeMax / kTimeMin, clamp01(x)); }

// --- the circuit (estimates, each where it acts) ---------------------------------------
// Sensors and envelopes [Manual 1, 2]: a light touch opens the envelope partly
// and slowly, a firm one fully and fast; FAST makes the pair's sensors less
// sensitive and a little slower, and gives a fast release. [SOS]: with FAST up
// the release is "around 20 seconds, varying slightly by voice"; down, the
// envelope is "roughly on/off and fades quickly".
constexpr float kTouchThreshold = 0.05f;      // (est.) a light stroke triggers
constexpr float kTouchThresholdFast = 0.30f;  // (est.) "require more pressure"
constexpr float kAttackFirm = 0.005f;         // s, time constant, full touch (est.)
constexpr float kAttackLight = 0.35f;         // s, lightest touch (est.)
constexpr float kAttackFastScale = 1.5f;      // "a little bit slower to trigger" (est.)
constexpr float kReleaseSlow = 4.5f;          // s: -40 dB in 20.7 s [SOS] "around 20 seconds"
constexpr float kReleaseFast = 0.06f;         // s (est.)
constexpr float kReleaseSpread[kVoices] = {1.00f, 0.94f, 1.06f, 0.97f, 1.03f, 0.92f, 1.08f, 0.99f};  // "slightly by voice" (est.)
// HOLD [Manual 8]: the least level of a group's voices. [SOS]: turning it up
// brings in the voices with FAST up first, those with FAST down "at around the
// two o'clock mark" (0.7 of the travel of a 300-degree knob).
constexpr float kHoldFastStart = 0.7f;
constexpr float kHoldRise = 0.02f;            // s, the floor coming up (est.)
constexpr float kHoldFallSlow = 0.6f;         // s, going down, FAST up (est.)
constexpr float kHoldFallFast = 0.02f;        // s, "react faster to a decrease" [Manual, HOLD GATE] (est.)
// The voice. A triangle that SHARP bends towards a square [Manual 4]
// (est.: a soft clip of the triangle, its gain 1 .. 31); the envelope raises
// the pitch a little and rounds the wave as it falls ([Manual], "Noise and
// bleed": the envelope "has an impact on [the oscillator's] pitch and
// waveform"; amounts est.).
constexpr float kSharpGain = 30.f;
constexpr float kEnvShapeMin = 0.4f;
constexpr float kEnvPitch = 0.01f;            // +17 cents at the top of the envelope (est.)
// VIBRATO [Manual 11]: eight generators, one per voice, each its own rate;
// [SOS] speed and depth hard-wired, "a tad slow". (est.)
constexpr float kVibratoHz[kVoices] = {4.3f, 4.7f, 5.0f, 5.4f, 4.5f, 4.9f, 5.2f, 5.6f};
constexpr float kVibratoSemitones = 0.25f;
// FM [Manual 5, 6, 9; "Step 2"]: "the higher a voice is tuned, the less
// sensitive it is to FM modulation": a deviation in hertz (linear FM), the
// same for every voice (est.), with the MOD knob as a cube (est.: 2.5 kHz at
// the top); the frequency cannot go under zero (a relaxation oscillator
// stalls). At the top the loops oscillate by themselves, as the manual says.
constexpr float kFmHz = 2500.f;
// HYPER LFO [Manual 13, 14]. OR adds the two squares ("the addition is
// analogue, and the LFO output signal has a gradient": three levels, est. a
// 1 ms edge); AND multiplies them; LINK, "a soft FM", A modulates B (est.:
// +/-60 %). [SOS] says B modulates A; the manual is followed.
constexpr float kLfoEdge = 0.001f;
constexpr float kLink = 0.6f;
// MOD DELAY [Manual 15-20; SOS]: lo-fi, the only digital part ([SOS]: "2/3
// analogue", filtering by "a single capacitor"). The bandwidth falls as the
// time grows (est.: 6 kHz at 50 ms, as the square root of the time, 1.2 to
// 12 kHz); FB self-oscillates "at a setting just over the middle" (est.: loop
// gain 1.7 x FB, crossed: past one from 0.59), bounded by a soft clip (est.:
// at half a unit, 7 V at the output with the delay alone); MOD
// moves the time by up to an octave each way (est.); CV DELAY is "linear",
// 0 .. +5 V [Manual spec] (est.: up to three times the time).
constexpr float kDelayFcRef = 6000.f, kDelayTRef = 0.05f, kDelayFcMin = 1200.f, kDelayFcMax = 12000.f;
constexpr float kFeedbackGain = 1.7f;
constexpr float kLoopClip = 0.5f;
constexpr float kDelayModOctaves = 1.f;
constexpr float kCvDelayRange = 2.f;
constexpr float kTimeGlide = 0.05f;           // s: the clock of the delay chip follows its knob (est.)
constexpr float kDelayHiss = 0.0015f;         // at 1 s ("noisy delay, especially with long delay times")
// DISTORTION [Manual 21-23]: kind unspecified ([SOS]: brightness, crunch, can
// "tear up the signal"). (est.) an asymmetric soft clip, gain 1 .. 61, its
// level brought back so that the mix does not jump.
constexpr float kDriveGain = 60.f;
constexpr float kDriveBias = 0.2f;
constexpr float kDistLevel = 0.35f;
// The output. [Manual spec] 2 V 0-to-peak at most; "low frequencies have been
// boosted a little, while the highs sound softer" (est.: +3 dB shelf under
// 120 Hz, one pole at 9 kHz). In Rack volts: one voice full on at VOL's
// default peaks near 2.6 V (rule of the series: four voices under 10 V), a
// soft limit above 7 V ("even in extreme modes it won't harm an amp").
constexpr float kVoiceMix = 0.16f;
constexpr float kVolts = 14.f;
constexpr float kVolDefault = 0.7f;
constexpr float kLowShelfHz = 120.f, kLowBoost = 0.41f, kHighHz = 9000.f;
constexpr float kKnee = 7.f, kKneeRoom = 3.5f;
constexpr float kHiss = 0.0004f;              // V rms at the output ("quite a noisy output")
// TOTAL FB and CV VOICES as a modulation source: the output in volts / 5,
// CV VOICES 0 .. +5 V [Manual spec].
constexpr float kFbVolts = 5.f;
constexpr int kDelaySize = 1 << 18;           // full 1 s knob range through 192 kHz, plus modulation headroom

/// A soft clip: unity at the origin, +-1 from +-3 on.
inline float soft(float x) {
	if (x > 3.f)
		return 1.f;
	if (x < -3.f)
		return -1.f;
	float x2 = x * x;
	return x * (27.f + x2) / (27.f + 9.f * x2);
}
/// One-pole coefficient for a time constant (s) at a rate.
inline float poleOf(float tau, float sr) { return tau <= 0.f ? 1.f : 1.f - std::exp(-1.f / (tau * sr)); }
inline float poleHz(float hz, float sr) { return 1.f - std::exp(-2.f * kPi * hz / sr); }
/// The same, cheap (x / (1 + x) for 1 - exp(-x): within 0.1 % while the pole is
/// slower than a twentieth of the rate): what moves at every sample.
inline float poleFast(float tau, float sr) { float x = 1.f / (std::max(tau, 1e-6f) * sr); return x / (1.f + x); }
inline float poleHzFast(float hz, float sr) { float x = 2.f * kPi * hz / sr; return x / (1.f + x); }

struct Params {
	float tune[kVoices];
	float sharp[kPairs] = {0.f, 0.f, 0.f, 0.f};
	float mod[kPairs] = {0.f, 0.f, 0.f, 0.f};
	int source[kPairs] = {SRC_OFF, SRC_OFF, SRC_OFF, SRC_OFF};
	bool fast[kPairs] = {false, false, false, false};
	float pitch[kGroups] = {kPitchNormal, kPitchNormal};
	float hold[kGroups] = {0.f, 0.f};
	bool loop = false;      // the FM structure switch up: 34>56 78>12, one loop [Manual 9]
	bool totalFb = false;   // [Manual 10]
	bool vibrato = false;   // [Manual 11]
	float freqA = 0.4f, freqB = 0.45f;
	bool andMode = false;   // the AND/OR switch up = AND [Manual 13]
	bool link = false;      // [Manual 14]
	float time[2] = {0.5f, 0.6f};
	float delayMod[2] = {0.f, 0.f};
	bool self = false;      // the SELF/LFO switch up = SELF [Manual 17]
	bool square = false;    // the TRIANGLE/SQUARE switch [Manual 18]
	float feedback = 0.3f;
	float delayMix = 0.3f;
	float drive = 0.f, distMix = 0.f;
	float vol = kVolDefault;
	// What a host adds (see the head of the file).
	bool phaseReset = false;
	bool stereo = false;
	float release = -1.f;   // s, < 0 = the machine's (FAST and the voice)
	float noise = 1.f;
	Params() {
		// The voices at the start, PITCH normal: C2 G2 C3 Eb3 G3 Bb3 C5 G5,
		// exactly in tune (A4 = 440 Hz), a chord to touch.
		static const float hz[kVoices] = {65.406f, 97.999f, 130.813f, 155.563f, 195.998f, 233.082f, 523.251f, 783.991f};
		for (int v = 0; v < kVoices; v++)
			tune[v] = tuneFor(v, hz[v]);
	}
};

struct Inputs {
	float touch[kVoices] = {};   // 0..1: the sensor, how firm the finger is (0 = no finger)
	float hz[kVoices] = {};      // > 0: this frequency in place of TUNE x PITCH (a host)
	float transpose = 0.f;       // V/oct on the eight voices (a host)
	float ext = 0.f;             // EXT IN, volts [Manual connections 3]
	float holdGate = 0.f;        // HOLD GATE, volts: +5 V = HOLD fully [Manual connections 4]
	bool holdGateOn = false;
	float cvDelay = 0.f;         // CV DELAY, 0..+5 V [Manual connections 5]
	bool cvDelayOn = false;
	float cvVoices = 0.f;        // CV VOICES, 0..+5 V [Manual connections 6]
	bool cvVoicesOn = false;
};

struct Outputs {
	float audio = 0.f;           // OUT, volts (mono, the machine's)
	float left = 0.f, right = 0.f;  // the same, or the two lines apart (Params::stereo)
	float lfo = 0.f;             // the HYPER LFO, -1..1 (its light)
	float level[kVoices] = {};   // each voice's envelope with its HOLD, 0..1
};

/// The halfband filter of the 2x oversampling of the voices: a windowed sinc
/// (Blackman), 31 taps, computed at construction.
struct Halfband {
	static constexpr int kTaps = 31;
	float h[kTaps];
	float x[kTaps * 2] = {};
	int w = 0;
	Halfband() {
		const int m = kTaps / 2;
		float sum = 0.f;
		for (int i = 0; i < kTaps; i++) {
			int n = i - m;
			float s = n == 0 ? 0.5f : std::sin(0.5f * kPi * n) / (kPi * n);
			float win = 0.42f - 0.5f * std::cos(2.f * kPi * i / (kTaps - 1)) + 0.08f * std::cos(4.f * kPi * i / (kTaps - 1));
			h[i] = s * win;
			sum += h[i];
		}
		for (float& c : h)
			c /= sum;
	}
	void reset() {
		std::memset(x, 0, sizeof(x));
		w = 0;
	}
	void push(float v) {
		x[w] = x[w + kTaps] = v;
		w = w + 1 == kTaps ? 0 : w + 1;
	}
	/// The filtered value at the newest sample pushed.
	float out() const {
		const float* p = x + w;  // oldest .. newest
		float acc = h[kTaps / 2] * p[kTaps / 2];
		for (int i = 1; i < kTaps / 2; i += 2)  // the even offsets of a halfband are zero
			acc += h[kTaps / 2 - i] * (p[kTaps / 2 - i] + p[kTaps / 2 + i]);
		return acc;
	}
};

struct Engine {
	float sr = 48000.f;
	// Voices.
	float phase[kVoices] = {};
	float env[kVoices] = {};
	float out[kVoices] = {};     // the last oversampled output of each voice (an FM source)
	bool touched[kVoices] = {};
	float vibPhase[kVoices] = {};
	float holdLevel[kGroups] = {};
	Halfband decim;
	// Hyper LFO.
	float pa = 0.f, pb = 0.f, lfo = 0.f;
	// Delay.
	std::vector<float> line[2];
	int span = 1 << 16;  // keep the original interpolation at 44.1/48 kHz
	int w = 0;
	float tSmooth[2] = {0.f, 0.f};
	float y[2] = {};
	float lp[2] = {}, dcX[2] = {}, dcY[2] = {};
	// Output.
	struct Tail {
		float low = 0.f, high = 0.f, dcX = 0.f, dcY = 0.f;
	} tail[2];
	float last = 0.f;            // the output, volts (TOTAL FB)
	uint32_t rng = 0x1234567u;
	// Coefficients.
	float aLfoEdge = 0.f, aTime = 0.f, aLow = 0.f, aHigh = 0.f, aDc = 0.f, aDcLine = 0.f, aHoldRise = 0.f;
	// The laws of the knobs, computed again only when a knob moves (CPU).
	struct Memo {
		float in = -1.f, in2 = -1.f, out = 0.f;
	} tuneMemo[kVoices], lfoMemo[2], timeMemo[2], transMemo;
	template <class F>
	static float memo(Memo& m, float a, float b, F f) {
		if (a != m.in || b != m.in2) {
			m.in = a;
			m.in2 = b;
			m.out = f();
		}
		return m.out;
	}

	Engine() {
		prepare(48000.f);
		setSampleRate(48000.f);
		reset();
	}
	void prepare(float rate) {
		span = 1 << 16;
		while (span < kDelaySize && span < rate * (65536.f / 48000.f)) span *= 2;
		for (auto& channel : line)
			if (int(channel.size()) != span) std::vector<float>(span).swap(channel);
		w &= span - 1;
	}
	void setSampleRate(float rate) {
		sr = rate;
		aLfoEdge = poleOf(kLfoEdge, sr);
		aTime = poleOf(kTimeGlide, sr);
		aLow = poleHz(kLowShelfHz, sr);
		aHigh = poleHz(std::min(kHighHz, 0.45f * sr), sr);
		aDc = poleHz(8.f, sr);
		aDcLine = poleHz(20.f, sr);
		aHoldRise = poleOf(kHoldRise, sr);
	}
	void reset() {
		for (int v = 0; v < kVoices; v++) {
			phase[v] = 0.25f;
			env[v] = out[v] = 0.f;
			touched[v] = false;
			vibPhase[v] = 0.125f * v;
		}
		holdLevel[0] = holdLevel[1] = 0.f;
		decim.reset();
		pa = pb = lfo = 0.f;
		for (auto& channel : line) std::fill(channel.begin(), channel.end(), 0.f);
		w = 0;
		tSmooth[0] = tSmooth[1] = 0.f;
		for (int c = 0; c < 2; c++) {
			y[c] = lp[c] = dcX[c] = dcY[c] = 0.f;
			tail[c] = Tail();
		}
		last = 0.f;
		rng = 0x1234567u;
	}

	float noise() {
		rng = rng * 1664525u + 1013904223u;
		return static_cast<float>(static_cast<int32_t>(rng)) * (1.f / 2147483648.f);
	}
	/// The pair that modulates pair p when its switch is up [Manual 9]: down,
	/// two loops (12 <- 34, 34 <- 12, 56 <- 78, 78 <- 56: the positions "34 12
	/// 78 56" of "Step 2"); up, 34 modulates 56 and 78 modulates 12, so that
	/// the four pairs make one loop (12 -> 34 -> 56 -> 78 -> 12).
	static int sourcePair(int p, bool loop) {
		static const int two[kPairs] = {1, 0, 3, 2};
		static const int one[kPairs] = {3, 0, 1, 2};
		return (loop ? one : two)[p & 3];
	}

	/// The delay line c read `d` samples back (linear interpolation).
	float readLine(int c, float d) const {
		float rp = static_cast<float>(w) - d;
		if (rp < 0.f)
			rp += span;
		int i0 = static_cast<int>(rp);
		float f = rp - i0;
		int i1 = (i0 + 1) & (span - 1);
		i0 &= span - 1;
		return line[c][i0] + (line[c][i1] - line[c][i0]) * f;
	}

	/// The output stage of one channel: drive, mix, VOL, the voicing, the limit.
	float finish(Tail& t, float v, const Params& p, float g) {
		float d = (soft(g * v + kDriveBias) - soft(kDriveBias)) * kDistLevel;
		float m = clamp01(p.distMix);
		float x = v * (1.f - m) + d * m;
		float vol = clamp01(p.vol) / kVolDefault;
		float volts = x * kVolts * vol * vol;
		t.low += aLow * (volts - t.low);
		volts += kLowBoost * t.low;
		t.high += aHigh * (volts - t.high);
		volts = t.high;
		float o = volts - t.dcX + (1.f - aDc) * t.dcY;
		t.dcX = volts;
		t.dcY = o;
		float a = std::fabs(o);
		if (a > kKnee)
			o = (o > 0.f ? 1.f : -1.f) * (kKnee + kKneeRoom * soft((a - kKnee) / kKneeRoom));
		return o;
	}

	void process(const Params& p, const Inputs& in, Outputs& o) {
		const float osr = 2.f * sr;
		// --- HYPER LFO [Manual 12-14] ---------------------------------------------------
		float fa = memo(lfoMemo[0], p.freqA, 0.f, [&] { return lfoHz(p.freqA); });
		float fb = memo(lfoMemo[1], p.freqB, 0.f, [&] { return lfoHz(p.freqB); });
		float triA = 1.f - 4.f * std::fabs(pa - 0.5f);
		float triB = 1.f - 4.f * std::fabs(pb - 0.5f);
		if (p.link)
			fb *= 1.f + kLink * triA;
		pa += fa / sr;
		pa -= std::floor(pa);
		pb += fb / sr;
		pb -= std::floor(pb);
		bool sqA = pa < 0.5f, sqB = pb < 0.5f;
		float andOut = sqA && sqB ? 1.f : -1.f;
		float target = p.andMode ? andOut : 0.5f * ((sqA ? 1.f : -1.f) + (sqB ? 1.f : -1.f));
		lfo += aLfoEdge * (target - lfo);
		o.lfo = lfo;

		// --- the modulation source of the "LFO CV" position [Manual 6, 10; connections 6]
		float lfoCv = in.cvVoicesOn ? clamp01(in.cvVoices / 5.f) : (p.totalFb ? last / kFbVolts : lfo);

		// --- the envelopes and HOLD (at the audio rate) -----------------------------------
		for (int g = 0; g < kGroups; g++) {
			float h = clamp01(p.hold[g]);
			if (in.holdGateOn)
				h *= clamp01(in.holdGate / 5.f);
			// One state per group follows the knob; each pair reads it through its
			// FAST below ([SOS]: the FAST pairs come in at two o'clock).
			float fall = poleFast(p.fast[2 * g] && p.fast[2 * g + 1] ? kHoldFallFast : kHoldFallSlow, sr);
			holdLevel[g] += (h > holdLevel[g] ? aHoldRise : fall) * (h - holdLevel[g]);
		}
		float level[kVoices];
		for (int v = 0; v < kVoices; v++) {
			int pair = v >> 1, g = v >> 2;
			bool fast = p.fast[pair];
			float thr = fast ? kTouchThresholdFast : kTouchThreshold;
			float t = clamp01(in.touch[v]);
			bool on = t > thr;
			if (on && !touched[v] && p.phaseReset && env[v] < 1e-3f) {
				phase[v] = 0.25f;
				vibPhase[v] = 0.125f * v;
			}
			touched[v] = on;
			float depth = on ? (t - thr) / (1.f - thr) : 0.f;
			float tau;
			if (on && depth > env[v]) {
				float light = 1.f - depth;
				tau = (kAttackFirm + (kAttackLight - kAttackFirm) * light * light) * (fast ? kAttackFastScale : 1.f);
			}
			else
				tau = p.release >= 0.f ? p.release : (fast ? kReleaseFast : kReleaseSlow * kReleaseSpread[v]);
			env[v] += poleFast(tau, sr) * (depth - env[v]);
			if (env[v] < 1e-6f)
				env[v] = 0.f;
			float hl = holdLevel[g];
			if (fast)
				hl = clamp01((hl - kHoldFastStart) / (1.f - kHoldFastStart));
			level[v] = std::max(env[v], hl);
			o.level[v] = level[v];
		}

		// --- the voices, oversampled twice --------------------------------------------------
		float baseHz[kVoices], kShape[kVoices], norm[kVoices], fmDepth[kPairs];
		bool live[kVoices];
		float trans = memo(transMemo, in.transpose, 0.f, [&] { return fastd::exp2F(in.transpose); });
		for (int v = 0; v < kVoices; v++) {
			int pair = v >> 1, g = v >> 2;
			float hz = in.hz[v] > 0.f ? in.hz[v]
			                          : memo(tuneMemo[v], p.tune[v], p.pitch[g], [&] { return tuneHz(v, p.tune[v]) * pitchRatio(p.pitch[g]); });
			hz *= trans * (1.f + kEnvPitch * level[v]);
			if (p.vibrato) {
				vibPhase[v] += kVibratoHz[v] / sr;
				vibPhase[v] -= std::floor(vibPhase[v]);
				float s = 1.f - 4.f * std::fabs(vibPhase[v] - 0.5f);
				hz *= fastd::exp2F(kVibratoSemitones / 12.f * s);
			}
			baseHz[v] = hz;
			float s = clamp01(p.sharp[pair]);
			float k = (1.f + kSharpGain * s * s) * (kEnvShapeMin + (1.f - kEnvShapeMin) * level[v]);
			kShape[v] = k;
			norm[v] = 1.f / soft(k);
			live[v] = level[v] > 0.f;
		}
		for (int q = 0; q < kPairs; q++) {
			float m = clamp01(p.mod[q]);
			fmDepth[q] = p.source[q] == SRC_OFF ? 0.f : kFmHz * m * m * m;
		}
		float mix2[2];
		for (int s2 = 0; s2 < 2; s2++) {
			float src[kPairs];
			for (int q = 0; q < kPairs; q++) {
				if (p.source[q] == SRC_VOICES) {
					int sp = sourcePair(q, p.loop);
					src[q] = 0.5f * (out[2 * sp] + out[2 * sp + 1]);
				}
				else
					src[q] = p.source[q] == SRC_LFO ? lfoCv : 0.f;
			}
			float sum = 0.f;
			for (int v = 0; v < kVoices; v++) {
				if (!live[v]) {
					out[v] = 0.f;
					continue;
				}
				int pair = v >> 1;
				float hz = baseHz[v] + fmDepth[pair] * src[pair];
				hz = clampf(hz, 0.f, 0.45f * osr);
				phase[v] += hz / osr;
				phase[v] -= std::floor(phase[v]);
				float tri = 4.f * std::fabs(phase[v] - 0.5f) - 1.f;
				float wave = soft(kShape[v] * tri) * norm[v];
				out[v] = wave * level[v];
				sum += out[v];
			}
			mix2[s2] = sum * kVoiceMix;
		}
		decim.push(mix2[0]);
		decim.push(mix2[1]);
		float voices = decim.out();

		// --- MOD DELAY [Manual 15-20] -------------------------------------------------------
		float x = voices + in.ext / kVolts;  // EXT IN mixes with the voices, before the delay
		float delayTri = 0.5f * (triA + triB), delaySq = andOut;
		float maxD = static_cast<float>(span - 4);
		float d[2];
		for (int c = 0; c < 2; c++) {
			float t = memo(timeMemo[c], p.time[c], 0.f, [&] { return delaySeconds(p.time[c]); });
			float dm = clamp01(p.delayMod[c]);
			if (in.cvDelayOn)  // a cable takes over SELF and LFO [Manual connections 5]
				t *= 1.f + kCvDelayRange * dm * clamp01(in.cvDelay / 5.f);
			else {
				float m = p.self ? clampf(y[c], -1.f, 1.f) : (p.square ? delaySq : delayTri);
				if (dm > 0.f)
					t *= fastd::exp2F(kDelayModOctaves * dm * m);
			}
			if (tSmooth[c] <= 0.f)
				tSmooth[c] = t;
			tSmooth[c] += aTime * (t - tSmooth[c]);
			d[c] = clampf(tSmooth[c] * sr, 1.f, maxD);
			y[c] = readLine(c, d[c]);
		}
		float gfb = kFeedbackGain * clamp01(p.feedback);
		float hiss = p.noise * kDelayHiss;
		for (int c = 0; c < 2; c++) {
			float wv = x + gfb * y[1 - c];  // cross-feedback
			wv = kLoopClip * soft(wv / kLoopClip);
			float tSec = d[c] / sr;
			float fc = clampf(kDelayFcRef * std::sqrt(kDelayTRef / tSec), kDelayFcMin, std::min(kDelayFcMax, 0.45f * sr));
			lp[c] += poleHzFast(fc, sr) * (wv - lp[c]);
			float v = lp[c] + hiss * tSec * noise();
			float hp = v - dcX[c] + (1.f - aDcLine) * dcY[c];
			dcX[c] = v;
			dcY[c] = hp;
			line[c][w] = hp;
		}
		w = (w + 1) & (span - 1);
		float dmx = clamp01(p.delayMix);
		float g = 1.f + kDriveGain * clamp01(p.drive) * clamp01(p.drive);
		float h = p.noise * kHiss;
		if (!p.stereo) {
			float wet = 0.5f * (y[0] + y[1]);
			float v = x * (1.f - dmx) + wet * dmx;
			o.audio = finish(tail[0], v, p, g) + h * noise();
			o.left = o.right = o.audio;
		}
		else {
			float vl = x * (1.f - dmx) + y[0] * dmx;
			float vr = x * (1.f - dmx) + y[1] * dmx;
			o.left = finish(tail[0], vl, p, g) + h * noise();
			o.right = finish(tail[1], vr, p, g) + h * noise();
			o.audio = 0.5f * (o.left + o.right);
		}
		last = o.audio;
	}
};

}  // namespace lyra8
