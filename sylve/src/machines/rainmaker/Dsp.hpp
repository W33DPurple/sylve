// Rainmaker: the building blocks of the engine. A delay line read with
// Hermite interpolation, the granular pitch shifter of the taps, the
// state-variable filter of the taps, the first-order tone filter, the
// modulation LFO and the automatic gain control. Free of <rack.hpp>.
//
// The hardware runs at 96 kHz [Manual p.2]; this engine runs at the rate of
// Rack and states every time in seconds, so that it sounds the same at any
// rate (the 48 kHz of Rack halves the bandwidth above 24 kHz, inaudible).
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace rainmaker {

constexpr float kPi = 3.14159265358979f;

/** A small, fast random generator (xorshift32): noise bursts, grain jitter,
the Random LFO, Randomize. */
struct Rng {
	uint32_t s = 0x9E3779B9u;
	uint32_t next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return s;
	}
	/** 0 .. 1 */
	float uni() {
		return (next() >> 8) * (1.f / 16777216.f);
	}
	/** -1 .. 1 */
	float bi() {
		return 2.f * uni() - 1.f;
	}
	int below(int n) {
		return n <= 1 ? 0 : (int) (next() % (uint32_t) n);
	}
};

/** A circular buffer. `read(d)` returns the sample written `d` samples
before the one about to be written (d >= 1), interpolated (4-point Hermite). */
struct DelayLine {
	std::vector<float> buf;
	int mask = 0;
	int w = 0;

	void resize(int minLength) {
		int n = 1;
		while (n < minLength)
			n <<= 1;
		buf.assign(n, 0.f);
		mask = n - 1;
		w = 0;
	}

	void clear() {
		std::fill(buf.begin(), buf.end(), 0.f);
	}

	int length() const {
		return mask + 1;
	}

	void write(float x) {
		buf[w] = x;
		w = (w + 1) & mask;
	}

	float at(int i) const {
		return buf[(w - i) & mask];
	}

	float read(float d) const {
		float maxD = (float) (mask - 3);
		d = d < 1.f ? 1.f : (d > maxD ? maxD : d);
		int i = (int) d;
		float f = d - i;
		// x0 is the sample i before, xm1 one newer, x1 and x2 older
		float xm1 = at(i - 1 < 1 ? 1 : i - 1), x0 = at(i), x1 = at(i + 1), x2 = at(i + 2);
		if (i - 1 < 1)
			xm1 = x0;
		float c1 = 0.5f * (x1 - xm1);
		float c2 = xm1 - 2.5f * x0 + 2.f * x1 - 0.5f * x2;
		float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
		return ((c3 * f + c2) * f + c1) * f + x0;
	}
};

/** The granular pitch shifter of a tap [Manual p.2, p.9, p.12]: grains read
the delay line at a moving distance from the tap's place, so that inside a
grain the read point runs `ratio` times as fast as the line is written.
QTY: 1, 2 or 4 grains with triangular windows, or 1 grain without envelope
(rectangular). "For Quantity = 2 the overlap is fixed at 50%. In the case of
Quantity = 4 the overlap is nominally 25%, but there is a small random shift
in time for each grain" [Manual p.9]; the shift is up to 4 % of the grain
(est.). Each grain spans [d, d + G] behind the tap, G the grain size; with no
shift (ratio 1) the tap is read at its own place. */
struct Shifter {
	float phase = 0.f;
	float ratio = 1.f;
	float grain = 1000.f;
	int qty = 1;
	float jitter[4] = {};
	float lastPhase[4] = {};
	// (PushRack, an2212 moteurs) No shift, up and down read the line at other places: a
	// PITCH turned through 0 while it rings jumped from one to the other (2.6 V in one
	// sample). Crossfaded over 512 samples. The same way as before: nothing changes.
	int way = 2, wayWas = 0;  // -1 down, 0 none, 1 up; 2 = not heard yet
	float cross = 1.f;
	static int wayOf(float r) { return std::fabs(r - 1.f) < 1e-6f ? 0 : r > 1.f ? 1 : -1; }

	/** Once per sample, before the reads of the channels. */
	void step(float r, float grainSamples, int q, Rng& rng) {
		ratio = r;
		grain = grainSamples;
		qty = q;
		const int w = wayOf(ratio);
		if (w != way) {
			wayWas = way;
			cross = way == 2 ? 1.f : 0.f;
			way = w;
		}
		if (cross < 1.f)
			cross += 1.f / 512.f;
		float dev = ratio - 1.f;
		if (std::fabs(dev) < 1e-6f)
			return;
		phase += std::fabs(dev) / grain;
		phase -= std::floor(phase);
		if (qty == 2) {
			for (int g = 0; g < 4; g++) {
				float p = phase + 0.25f * g;
				p -= std::floor(p);
				if (p < lastPhase[g])
					jitter[g] = 0.04f * grain * rng.uni();
				lastPhase[g] = p;
			}
		}
	}

	template <typename Read>
	float read(Read&& rd, float d) const {
		if (cross < 1.f) {
			const float a = readWay(rd, d, wayWas), b = readWay(rd, d, way);
			return a + (b - a) * cross;
		}
		return readWay(rd, d, wayOf(ratio));
	}
	template <typename Read>
	float readWay(Read&& rd, float d, int w) const {
		if (w == 0)
			return rd(d);
		bool up = w > 0;
		auto offset = [&](float ph) { return grain * (up ? 1.f - ph : ph); };
		auto tri = [](float ph) { return 1.f - std::fabs(2.f * ph - 1.f); };
		switch (qty) {
			case 0:  // 1 grain, triangular
				return tri(phase) * rd(d + offset(phase));
			case 1: {  // 2 grains, 50 % overlap
				float p2 = phase + 0.5f;
				p2 -= std::floor(p2);
				return tri(phase) * rd(d + offset(phase)) + tri(p2) * rd(d + offset(p2));
			}
			case 2: {  // 4 grains, each a quarter apart, jittered
				float sum = 0.f;
				for (int g = 0; g < 4; g++) {
					float p = phase + 0.25f * g;
					p -= std::floor(p);
					sum += tri(p) * rd(d + offset(p) + jitter[g]);
				}
				// incoherent grains add in power: 1/sqrt(2) keeps the level
				// of 2 grains (est.)
				return 0.70710678f * sum;
			}
			default:  // 1 grain, no envelope
				return rd(d + offset(phase));
		}
	}
};

/** A state-variable filter (the trapezoidal form of Zavalishin / Simper), in
the four modes of a tap: None, LP, BP, HP [Manual p.12]. The band output is
normalised to unity gain at its centre; the lowpass and highpass outputs
peak by Q at the cutoff. "The filter is easily overdriven at high Q values
leading to distortion" [Manual p.12]: the band state is soft-limited at
about +/-12 V (est.). */
struct Svf {
	float ic1 = 0.f, ic2 = 0.f;
	float g = 0.f, k = 2.f, a1 = 0.f, a2 = 0.f, a3 = 0.f;

	void set(float hz, float damping, float sampleRate) {
		float f = hz / sampleRate;
		f = f < 0.00005f ? 0.00005f : (f > 0.45f ? 0.45f : f);
		g = std::tan(kPi * f);
		k = damping;
		a1 = 1.f / (1.f + g * (g + k));
		a2 = g * a1;
		a3 = g * a2;
	}

	static float limit(float x) {
		const float L = 12.f;
		if (x > L || x < -L)
			return L * std::tanh(x / L);
		return x;
	}

	float process(float x, int type) {
		float v3 = x - ic2;
		float v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + a3 * v3;
		v1 = limit(v1);
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		switch (type) {
			case 1: return v2;                                   // LP
			case 2: return (k > 0.0089f ? k : 0.0089f) * v1;     // BP (at Q 15 as at 14)
			case 3: return x - k * v1 - v2;                      // HP
			default: return x;
		}
	}

	void clear() {
		ic1 = ic2 = 0.f;
	}
};

/** The first-order lowpass / highpass of FEEDBACK TONE [Manual p.16]. */
struct Tone {
	float z = 0.f;
	float a = 0.f;
	int mode = 0;  // 0 flat, 1 lowpass, 2 highpass

	void set(float corner, float sampleRate) {
		if (corner == 0.f) {
			mode = 0;
			return;
		}
		mode = corner < 0.f ? 1 : 2;
		float hz = std::fabs(corner);
		a = 1.f - std::exp(-2.f * kPi * hz / sampleRate);
	}

	float process(float x) {
		z += a * (x - z);
		if (mode == 1)
			return z;
		if (mode == 2)
			return x - z;
		return x;
	}
};

/** The modulation LFO of the delay time and of the comb size [Manual p.8,
p.19]: OFF, Sinusoid, Triangle, Vibrato 1, Vibrato 2 ("a faster vibrato"),
Down Chirp ("a sinewave with decaying frequency"), Up Chirp, Random. The
block diagrams call it a "Quadrature Mod. LFO" [Manual p.5]: the right
channel follows a quarter of a cycle behind the left. What the manual does
not give (est.): the vibratos run at 5 and 10 times the RATE; a chirp sweeps
from 8 times the RATE to the RATE (down) or back (up) in each period of the
RATE; Random moves smoothly from one random value to the next at the RATE.
`process` returns the left and right values, -1 .. 1. */
struct Lfo {
	double phase = 0.0;    // 0..1, one period of the RATE
	double chirp = 0.0;    // phase of the chirp's sine
	float r0[2] = {}, r1[2] = {};
	Rng rng;

	void reset() {
		phase = 0.0;
		chirp = 0.0;
	}

	void process(int wave, float hz, float sampleTime, float& l, float& r) {
		double dp = hz * sampleTime;
		double prev = phase;
		phase += dp;
		bool wrapped = phase >= 1.0;
		phase -= std::floor(phase);
		auto sine = [](double p) { return (float) std::sin(2.0 * M_PI * p); };
		auto tri = [](double p) {
			p -= std::floor(p);
			return (float) (p < 0.25 ? 4.0 * p : (p < 0.75 ? 2.0 - 4.0 * p : 4.0 * p - 4.0));
		};
		(void) prev;
		switch (wave) {
			case 1:
				l = sine(phase);
				r = sine(phase + 0.25);
				break;
			case 2:
				l = tri(phase);
				r = tri(phase + 0.25);
				break;
			case 3:
			case 4: {
				double mult = wave == 3 ? 5.0 : 10.0;
				chirp += dp * mult;
				chirp -= std::floor(chirp);
				l = sine(chirp);
				r = sine(chirp + 0.25);
			} break;
			case 5:
			case 6: {
				// frequency glides exponentially across one period of the RATE
				double t = wave == 5 ? phase : 1.0 - phase;
				double mult = 8.0 * std::pow(1.0 / 8.0, t);
				if (wrapped)
					chirp = 0.0;
				chirp += dp * mult;
				chirp -= std::floor(chirp);
				l = sine(chirp);
				r = sine(chirp + 0.25);
			} break;
			case 7: {
				if (wrapped) {
					for (int c = 0; c < 2; c++) {
						r0[c] = r1[c];
						r1[c] = rng.bi();
					}
				}
				float x = 0.5f - 0.5f * std::cos((float) M_PI * (float) phase);
				l = r0[0] + (r1[0] - r0[0]) * x;
				r = r0[1] + (r1[1] - r0[1]) * x;
			} break;
			default:
				l = r = 0.f;
				break;
		}
	}
};

/** Automatic gain control: "Automatic Gain Control (AGC) circuits have been
added to the rhythm delay feedback, comb feedback, and overall output
pathways. This prevents runaway feedback and the resulting distortion"
[Manual p.33, firmware 1.05]. A peak follower (attack 1 ms, release 300 ms)
brings the gain down when the level passes `threshold` volts (est.). */
struct Agc {
	float env = 0.f;
	float att = 0.f, rel = 0.f;
	float threshold = 8.f;

	void set(float sampleRate, float thresholdVolts) {
		att = 1.f - std::exp(-1.f / (0.001f * sampleRate));
		rel = 1.f - std::exp(-1.f / (0.3f * sampleRate));
		threshold = thresholdVolts;
	}

	float process(float x) {
		float a = std::fabs(x);
		env += (a > env ? att : rel) * (a - env);
		if (env > threshold)
			x *= threshold / env;
		// what passes the follower in its first millisecond is clipped softly
		if (x > 1.25f * threshold || x < -1.25f * threshold)
			x = 1.25f * threshold * std::tanh(x / (1.25f * threshold));
		return x;
	}
};

/** The analog to digital converter: linear up to 7 V, then a soft knee to
10 V (est.: the manual warns that the converters distort when the IN level
reaches "the maximum value" [Manual p.27]). */
inline float adc(float x) {
	float a = std::fabs(x);
	if (a < 7.f)
		return x;
	float y = 7.f + 3.f * std::tanh((a - 7.f) / 3.f);
	return x < 0.f ? -y : y;
}

/** A clock input: rising edges over 1 V (back under 0.5 V), the period
between two edges in samples. "Active" while the next edge is due. */
struct ClockIn {
	bool high = false;
	double sinceEdge = 1e12;
	double period = 0.0;
	int edges = 0;

	/** Returns true on a rising edge. An edge more than 21 s after the last
	one starts the measure again. */
	bool process(float v, float sampleRate) {
		sinceEdge += 1.0;
		bool edge = false;
		if (!high && v > 1.f) {
			high = true;
			if (edges > 0 && sinceEdge < 21.0 * sampleRate)
				period = sinceEdge;
			else
				period = 0.0;
			edges++;
			sinceEdge = 0.0;
			edge = true;
		}
		else if (high && v < 0.5f)
			high = false;
		return edge;
	}

	bool active(float sampleRate) const {
		return period > 0.0 && sinceEdge < 2.5 * period + 0.05 * sampleRate;
	}

	void reset() {
		high = false;
		sinceEdge = 1e12;
		period = 0.0;
		edges = 0;
	}
};

}  // namespace rainmaker
