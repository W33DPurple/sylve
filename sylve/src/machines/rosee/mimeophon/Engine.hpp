// The Mimeophon engine: a stereo repeater over one long memory per side, read
// at the time the ZONE and RATE choose, coloured, haloed and fed back.
// Free of <rack.hpp>: the module, the tests, the renders and the preset tool
// all use it.
//
// Sources (ref/SOURCES.md): [Manual] ref/mimeophon-manual-2.pdf (page numbers
// of the PDF), [Erbe] ref/perfectcircuit-erbe-interview.txt.
//
// The firmware (by Tom Erbe) is closed. This is a clone of the behaviour the
// manual describes, written from it; (est.) marks what it does not settle.
//
// Documented and followed:
//   - Stereo in and out, R normalled to L; mono, mono to stereo and stereo
//     use [Manual p.7, p.9].
//   - Eight zones, nested: "the incoming sound is always being written into
//     ALL the Zones, so switching from smaller Zones to larger ones will often
//     unearth sounds from seconds or even minutes ago. Repeats in smaller
//     Zones are also written into larger Zones." [Manual p.10]. One memory per
//     side does exactly that: every zone reads the same history at another
//     distance. Switching zones is "instantaneous ... without doppler"
//     [Manual p.9]: a crossfade between the two distances.
//   - RATE moves smoothly inside a zone, with doppler; clocked, "a slew-less
//     crossfade" between divisions [Manual p.11, p.13].
//   - SKEW: Rate moves L and R in opposite directions; off, both follow Rate
//     keeping the skew; on and off once clears it [Manual p.11].
//   - Hold SKEW: PING PONG (inputs summed to mono, repeats bounce) when not
//     skewed, SWAP (L and R feedback paths swapped) when skewed; a press of
//     SKEW leaves either [Manual p.11].
//   - µRATE: doppler modulation, the same short range in every zone, linear
//     in Zones 1-7 and inverted on the right when skewed; 1 V/oct in Zone 0
//     and not skewed there; range +/-3 V [Manual p.8, p.12, p.16].
//   - REPEATS from 1 to infinity and beyond [Manual p.6-7]; HOLD freezes the
//     memory (nothing enters or leaves the feedback path), the controls stay
//     live and non-destructive, REPEATS becomes the start point [Manual p.14].
//   - FLIP plays the zone backwards; in the two smallest zones it is "Total
//     Protonic Reversal", flipping a short buffer over and over [Manual p.15];
//     rate changes under FLIP give no doppler [Manual p.15].
//   - TEMPO: 0.25 to 50 Hz, two pulses set it, it stays until the clock stops
//     AND the Rate control moves [Manual p.13]. RATE out: a pulse per repeat
//     of each side, OR'ed, 0/8 V, always high at the fastest rates
//     [Manual p.8, p.14].
//   - Mix CV 0-8 V normalled to 8 V, the knob attenuates it [Manual p.7].
//   - Input gain -3, 0, +3, +6 dB (a hidden setting of the hardware)
//     [Manual p.20]; mp70: Mix and Repeats fully left clears all zones
//     [Manual p.21].
// Estimated: the laws of the knobs, the time constants, the feedback
// limiter, the reverse-read windows, the start-point range, the pulse width
// (each is marked where it is set).
#pragma once
#include "Color.hpp"
#include "Halo.hpp"
#include "Zones.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace mimeo {

/** One sample of the panel: knobs, switches, and what the jacks carry. */
struct Frame {
	// Knobs: ZONE 0..7, ATT -1..1, the others 0..1.
	float zone = 3.f, rate = 0.5f, repeats = 0.35f, mix = 0.5f, color = 0.75f, halo = 0.f;
	float zoneAtt = 0.f, rateAtt = 0.f, colorAtt = 0.f;
	bool hold = false, flip = false;
	int inGain = 1;  // 0: -3 dB, 1: 0 dB, 2: +3 dB, 3: +6 dB
	// Jacks, in volts. MIX CV is normalled to 8 V [Manual p.7].
	float zoneCv = 0.f, rateCv = 0.f, colorCv = 0.f, repeatsCv = 0.f, haloCv = 0.f, mixCv = 8.f;
	float uRate = 0.f, tempo = 0.f;
	float inL = 0.f, inR = 0.f;
	bool inRConnected = false;
};

constexpr float kVolts = 5.f;           // 10 Vpp modular level = +/-1 inside [Manual p.7]
constexpr float kGateHigh = 2.5f;       // "Gate of 2.5V or greater" [Manual p.8]
constexpr float kGateLow = 1.0f;        // (est.) the hysteresis
constexpr float kRateOutVolts = 8.f;    // "0V or 8VDC" [Manual p.8]
constexpr float kRatePulse = 0.030f;    // (est.) s: high for periods under 30 ms, i.e. Zone 0 and the bottom of Zone 1 [Manual p.14]
constexpr float kRateSlew = 0.040f;     // (est.) s: the time constant of RATE, its doppler glide
constexpr float kZoneFade = 0.025f;     // (est.) s: the crossfade of a zone or a clocked ratio change
constexpr float kURateSecondsPerVolt = 0.001f;  // (est.) Zones 1-7: 1 ms per volt, +/-3 ms over +/-3 V
constexpr float kSkewHold = 0.6f;       // (est.) s: holding SKEW this long engages PING PONG / SWAP
constexpr float kLimit = 1.2f;          // (est.) the feedback limiter: 6 V
constexpr float kLoopFade = 0.005f;     // (est.) s: the splice of a HOLD loop

/** REPEATS: the gain of the feedback for a knob value. "1 to infinity" and
"up to and beyond Infinite" [Manual p.6-7]: 0 gives a single repeat, unity
(infinite repeats) is reached at about 2:30 and the last part of the travel
goes beyond, held by the limiter (est.: the manual gives only the two ends;
the curve puts the dub settings of the patch ideas, around noon, at a
handful of repeats). */
inline float repeatsGain(float k) {
	k = std::max(0.f, std::min(1.f, k));
	const float unity = 0.82f;
	if (k <= unity)
		return std::pow(k / unity, 0.85f);
	return 1.f + 0.12f * (k - unity) / (1.f - unity);
}

/** The input stage: the gain setting, then a soft clip around 8 V, where the
manual warns that a boost may clip modular levels [Manual p.20] (est. the
knee). */
inline float inputStage(float v, int gainIndex) {
	static const float gains[4] = {0.70795f, 1.f, 1.41254f, 1.99526f};
	float x = v / kVolts * gains[std::max(0, std::min(3, gainIndex))];
	float a = std::fabs(x);
	if (a <= 1.4f)
		return x;
	float y = 1.4f + 0.4f * std::tanh((a - 1.4f) / 0.4f);
	return x < 0.f ? -y : y;
}

/** The output stage: linear to 8 V, then a soft knee to the 10.5 V an output
amplifier on +/-12 V rails can give (est.). */
inline float outputStage(float v) {
	float a = std::fabs(v);
	if (a <= 8.f)
		return v;
	float y = 8.f + 2.5f * std::tanh((a - 8.f) / 2.5f);
	return v < 0.f ? -y : y;
}

/** 4-point Hermite interpolation. */
inline float hermite(float xm1, float x0, float x1, float x2, float t) {
	float c = 0.5f * (x1 - xm1);
	float v = x0 - x1;
	float w = c + v;
	float a = w + v + 0.5f * (x2 - x0);
	float b = w + a;
	return ((a * t - b) * t + c) * t + x0;
}

/** The memory of one side. */
struct Memory {
	std::vector<float> buf;
	int mask = 0;

	void init(int minLength) {
		int n = 1;
		while (n < minLength)
			n <<= 1;
		buf.assign(n, 0.f);
		mask = n - 1;
	}

	int size() const {
		return mask + 1;
	}

	/** The sample written `d` samples before the write position `w` (d = 1 is
	the newest; reads stay at 2 or more so that the interpolation never
	touches the slot about to be written). */
	float read(int w, double d) const {
		d = std::max(2.0, std::min(d, double(mask - 4)));
		int i = int(d);
		float t = float(d - i);
		// Going back in time: x0 at w - i, x1 at w - i - 1.
		float xm1 = buf[(w - i + 1) & mask];
		float x0 = buf[(w - i) & mask];
		float x1 = buf[(w - i - 1) & mask];
		float x2 = buf[(w - i - 2) & mask];
		return hermite(xm1, x0, x1, x2, t);
	}
};

struct Engine {
	float fs = 48000.f;
	Memory mem[2];
	int w = 0;            // the next write position (shared by both sides)
	long long n = 0;      // samples since the start

	ColorFilter color[2];
	Halo halo;
	int controlCount = 0;

	// --- Zones and rates
	int zone = 3;
	bool zoneInit = false;
	struct Tap {
		double cur = 0.0, old = 0.0;  // seconds
		float fade = 1.f;             // 1: no crossfade running
		int ratio = -1;
		// (lot 0812E voix) The glide at rest: the target and the time it left
		// unchanged (pow() gave 1); the same pair gives the same again.
		double restTarget = -1.0, restCur = -1.0;
	} tap[2];
	// (lot 0812E voix) exp(), pow(), cos() and sin() of what stands still, kept
	// (the same calls on the same numbers: the sound to the bit).
	double slewFs = -1.0, slewA = 0.0;
	float repeatsAt = -1.f, repeatsG = 0.f;
	float mixAt = -1.f, mixDry = 1.f, mixWet = 0.f;

	// --- Skew, ping pong, swap [Manual p.11]
	bool skewOn = false, pingOn = false;
	float offL = 0.f, offR = 0.f, anchor = 0.5f, lastRate = 0.5f;
	bool skewWasPressed = false, skewLongDone = false;
	float skewPressTime = 0.f;

	// --- Tempo [Manual p.13]
	bool tempoHigh = false, synced = false;
	long long lastEdge = -1;
	double period = 0.5;
	float rateAtEdge = 0.f;
	bool stale = false;

	// --- Flip and hold
	double flipPhase[2] = {0.0, 0.0};
	bool holding = false;
	double loopPhase[2] = {0.0, 0.0};

	// --- Feedback limiter
	float env[2] = {0.f, 0.f};
	float envAttack = 0.f, envRelease = 0.f;

	// --- Smoothed knobs
	float sRepeats = 0.f, sMix = 0.5f, sHalo = 0.f, sColor = 0.75f;
	float knobA = 0.f;
	bool knobsInit = false;

	// --- RATE out
	double ratePhase[2] = {0.0, 0.0};
	int pulse[2] = {0, 0};
	bool rateOut = false;

	// --- Clearing (mp70) [Manual p.21]
	bool clearArmed = true;
	int clearPos = -1;

	// What the module shows
	float lastDelay[2] = {0.f, 0.f};

	void setSampleRate(float sr) {
		fs = sr;
		// Zone 7 read backwards spans twice its longest repeat; a HOLD start
		// point needs room behind it as well: 2 x 41.8 s, rounded up to a
		// power of two (87 s at 48 kHz).
		int len = int(std::ceil((2.0 * zoneMaxSeconds(kZones - 1) + 1.0) * fs));
		for (int c = 0; c < 2; c++)
			mem[c].init(len);
		halo.setSampleRate(fs);
		envAttack = 1.f - std::exp(-1.f / (0.0005f * fs));
		envRelease = 1.f - std::exp(-1.f / (0.150f * fs));
		knobA = 1.f - std::exp(-1.f / (0.005f * fs));
		reset();
	}

	/** Empties the memories and the filters; the switches stay. */
	void clear() {
		for (int c = 0; c < 2; c++) {
			std::fill(mem[c].buf.begin(), mem[c].buf.end(), 0.f);
			color[c].reset();
			env[c] = 0.f;
		}
		halo.reset();
	}

	void reset() {
		clear();
		w = 0;
		zoneInit = false;
		knobsInit = false;
		for (int c = 0; c < 2; c++) {
			tap[c] = Tap();
			flipPhase[c] = loopPhase[c] = ratePhase[c] = 0.0;
			pulse[c] = 0;
		}
		holding = false;
		synced = stale = false;
		lastEdge = -1;
		clearPos = -1;
	}

	// ------------------------------------------------------------ SKEW
	/** Turns SKEW on or off as its button does [Manual p.11]: on, from the
	current Rate, with no skew yet; off, keeping the skew as it is. */
	void setSkew(bool on) {
		if (on == skewOn)
			return;
		if (on) {
			anchor = lastRate;
			offL = offR = 0.f;
		}
		else {
			offL = 0.f;
			offR = 2.f * (anchor - lastRate);
		}
		skewOn = on;
	}

	void setPing(bool on) {
		pingOn = on;
	}

	/** True when the two sides do not run at the same Rate. */
	bool skewed() const {
		return skewOn || std::fabs(offR - offL) > 0.005f;
	}

	/** The SKEW button, sampled once per sample: a press toggles SKEW, a hold
	engages PING PONG (or SWAP), a press leaves PING PONG [Manual p.11]. */
	void skewButton(bool pressed) {
		if (pressed && !skewWasPressed) {
			skewPressTime = 0.f;
			skewLongDone = false;
		}
		if (pressed) {
			skewPressTime += 1.f / fs;
			if (!skewLongDone && !pingOn && skewPressTime >= kSkewHold) {
				pingOn = true;
				skewLongDone = true;
			}
		}
		if (!pressed && skewWasPressed && !skewLongDone) {
			if (pingOn)
				pingOn = false;
			else
				setSkew(!skewOn);
		}
		skewWasPressed = pressed;
	}

	// ------------------------------------------------------------ helpers
	double maxDelaySamples() const {
		return 0.5 * mem[0].size() - 8.0;
	}

	/** The repeat time of each side before µRate, in seconds. */
	// (2026-11-19, PushRack r4 perf) The clocked time of each side kept while
	// RATE, the zone and the clock's period stay the same: ten log2 a side at
	// every sample before (MinGW's x87 library). The same numbers, to the bit.
	float btRate[2] = {-1.f, -1.f};
	int btZone[2] = {-1, -1}, btIdx[2] = {0, 0};
	double btPeriod[2] = {-1.0, -1.0}, btTime[2] = {0.0, 0.0};
	double baseTime(int c, float r) {
		double t;
		if (synced) {
			if (r != btRate[c] || zone != btZone[c] || period != btPeriod[c]) {
				btRate[c] = r;
				btZone[c] = zone;
				btPeriod[c] = period;
				btIdx[c] = tempoRatioIndex(r);
				btTime[c] = tempoUnitySeconds(zone, period) * tempoRatio(btIdx[c]);
			}
			int idx = btIdx[c];
			t = btTime[c];
			tap[c].ratio = idx;
		}
		else {
			t = rateSeconds(zone, r);
			tap[c].ratio = -1;
		}
		return std::min(t, maxDelaySamples() / fs);
	}

	/** µRate on a time [Manual p.8, p.12]. */
	double withURate(int c, double t, float u) {
		u = std::max(-5.f, std::min(5.f, u));
		if (zone == 0)
			return t * std::pow(2.0, -double(u));  // 1 V/oct, positive is higher
		double sign = (c == 1 && skewOn) ? -1.0 : 1.0;
		return t - sign * u * kURateSecondsPerVolt;
	}

	float readForward(int c, double seconds) const {
		return mem[c].read(w, std::max(1.0, seconds * fs));
	}

	// ------------------------------------------------------------ process
	/** One sample. `outL`, `outR` in volts. */
	void process(const Frame& f, float& outL, float& outR) {
		n++;
		// ---- TEMPO [Manual p.13]
		bool edge = false;
		if (!tempoHigh && f.tempo >= kGateHigh) {
			tempoHigh = true;
			edge = true;
		}
		else if (tempoHigh && f.tempo <= kGateLow)
			tempoHigh = false;
		if (edge) {
			if (lastEdge >= 0) {
				double p = double(n - lastEdge) / fs;
				if (p >= kTempoMinPeriod * 0.95 && p <= kTempoMaxPeriod * 1.05) {
					period = p;
					synced = true;
				}
			}
			lastEdge = n;
			rateAtEdge = f.rate;
			stale = false;
		}
		if (synced && !stale && lastEdge >= 0 && double(n - lastEdge) / fs > std::max(3.0, 2.0 * period))
			stale = true;
		// "the Mimeophon will wait until the Rate control changes before
		// de-synchronizing" [Manual p.13]
		if (synced && stale && std::fabs(f.rate - rateAtEdge) > 0.02f)
			synced = false;

		// ---- Controls
		float zoneF = f.zone + f.zoneAtt * f.zoneCv;  // (est.) 1 V per zone: 0-8 V covers the eight [Manual p.7]
		zoneF = std::max(0.f, std::min(float(kZones - 1), zoneF));
		int newZone = zone;
		if (!zoneInit || std::fabs(zoneF - zone) > 0.6f)  // (est.) a little hysteresis
			newZone = int(std::lround(zoneF));
		float rate = f.rate + f.rateAtt * f.rateCv / 8.f;  // (est.) 8 V sweeps the knob [Manual p.8]
		lastRate = rate;
		float repeatsK = std::max(0.f, std::min(1.f, f.repeats + f.repeatsCv / 8.f));
		float haloK = std::max(0.f, std::min(1.f, f.halo + f.haloCv / 8.f));
		float colorK = std::max(0.f, std::min(1.f, f.color + f.colorAtt * f.colorCv / 8.f));
		float mixK = std::max(0.f, std::min(1.f, f.mix * std::max(0.f, std::min(1.f, f.mixCv / 8.f))));
		if (!knobsInit) {
			sRepeats = repeatsK;
			sMix = mixK;
			sHalo = haloK;
			sColor = colorK;
			knobsInit = true;
		}
		sRepeats += knobA * (repeatsK - sRepeats);
		sMix += knobA * (mixK - sMix);
		sHalo += knobA * (haloK - sHalo);
		sColor += knobA * (colorK - sColor);

		// ---- Clear all zones: Mix and Repeats fully left (mp70) [Manual p.21]
		if (mixK < 0.005f && repeatsK < 0.005f && !f.hold) {
			if (clearArmed) {
				clearArmed = false;
				clearPos = 0;
			}
		}
		else
			clearArmed = true;
		if (clearPos >= 0) {
			int chunk = 1 << 12;  // 1024 samples to clear 87 s: no burst of work
			int end = std::min(mem[0].size(), clearPos + chunk);
			for (int c = 0; c < 2; c++)
				std::memset(&mem[c].buf[clearPos], 0, sizeof(float) * (end - clearPos));
			clearPos = end >= mem[0].size() ? -1 : end;
			if (clearPos < 0)
				halo.reset();
		}

		// ---- Skew: the rate of each side [Manual p.11]
		float r[2];
		if (skewOn) {
			r[0] = rate;
			r[1] = 2.f * anchor - rate;
		}
		else {
			r[0] = rate + offL;
			r[1] = rate + offR;
		}

		// ---- The time of each side
		bool zoneJump = zoneInit && newZone != zone;
		zone = newZone;
		bool wasSynced = tap[0].ratio >= 0;
		double D[2];
		for (int c = 0; c < 2; c++) {
			Tap& t = tap[c];
			int oldRatio = t.ratio;
			double target = baseTime(c, std::max(0.f, std::min(1.f, r[c])));
			bool jump = !zoneInit ? false : (zoneJump || (synced != wasSynced) || (synced && (t.ratio != oldRatio || std::fabs(target / t.cur - 1.0) > 0.01)));
			if (!zoneInit) {
				t.cur = target;
				t.fade = 1.f;
			}
			else if (jump) {
				t.old = t.cur;
				t.cur = target;
				t.fade = 0.f;
			}
			else if (!synced) {
				// Glide in octaves: the doppler of RATE [Manual p.11]
				if (fs != slewFs) {
					slewFs = fs;
					slewA = 1.0 - std::exp(-1.0 / (kRateSlew * fs));
				}
				if (target != t.restTarget || t.cur != t.restCur) {
					const double before = t.cur;
					t.cur *= std::pow(target / t.cur, slewA);
					if (t.cur == before) {
						t.restTarget = target;
						t.restCur = before;
					}
				}
			}
			if (t.fade < 1.f)
				t.fade = std::min(1.f, t.fade + 1.f / (kZoneFade * fs));
			D[c] = std::max(2.0 / fs, std::min(withURate(c, t.cur, f.uRate), maxDelaySamples() / fs));
			lastDelay[c] = float(D[c]);
		}
		zoneInit = true;

		// ---- Colour and halo settings, every 16 samples
		if ((controlCount++ & 15) == 0) {
			for (int c = 0; c < 2; c++)
				color[c].set(sColor, fs);
			ColorPoint cp = colorAt(sColor);
			float tone = cp.lpOn > 0.5f ? cp.lpHz * 1.5f : 9000.f;  // (est.) the halo is darkened by COLOR
			halo.set(sHalo, tone);
		}

		// ---- Input [Manual p.7, p.20]
		float in[2];
		in[0] = inputStage(f.inL, f.inGain);
		in[1] = f.inRConnected ? inputStage(f.inR, f.inGain) : in[0];

		// ---- HOLD [Manual p.14]
		if (f.hold && !holding) {
			holding = true;
			loopPhase[0] = loopPhase[1] = 0.0;
		}
		else if (!f.hold && holding)
			holding = false;

		// ---- Read
		float rd[2];
		for (int c = 0; c < 2; c++) {
			double Ds = std::max(2.0, D[c] * fs);
			if (holding) {
				// The loop: the last Ds samples before a start point that
				// REPEATS moves back through the zone (est.: the start point
				// covers the longest repeat of the zone).
				double off = sRepeats * zoneMaxSeconds(zone) * fs;
				off = std::max(0.0, std::min(off, double(mem[c].size()) - 2.0 * Ds - 16.0));
				double& lp = loopPhase[c];
				lp = std::fmod(lp, Ds);
				double X = std::min(double(kLoopFade * fs), Ds * 0.25);
				float v;
				if (!f.flip) {
					v = mem[c].read(w, off + Ds - lp);
					if (lp > Ds - X) {
						float t = float((lp - (Ds - X)) / X);
						float b = mem[c].read(w, off + 2.0 * Ds - lp);
						v = std::cos(t * float(M_PI) * 0.5f) * v + std::sin(t * float(M_PI) * 0.5f) * b;
					}
				}
				else {
					// Backwards from the newest end of the loop, with a short
					// dip at the splice.
					v = mem[c].read(w, off + 1.0 + lp);
					double e = std::min(lp, Ds - lp);
					if (e < X)
						v *= std::sin(float(e / X) * float(M_PI) * 0.5f);
				}
				lp += 1.0;
				rd[c] = v;
			}
			else if (f.flip) {
				double& ph = flipPhase[c];
				ph = std::fmod(ph, Ds);
				if (zone <= 1) {
					// Total Protonic Reversal [Manual p.15]: one head going
					// backwards, jumping to the newest sample every Ds, no
					// window: the jumps are the sound.
					rd[c] = mem[c].read(w, 2.0 * ph + 1.0);
				}
				else {
					// Two heads half a repeat apart, each going backwards
					// through the memory, in sin^2 windows that sum to 1
					// (est.: the usual reverse delay). The read speed is
					// fixed, so a change of rate gives no doppler, as the
					// manual notes [Manual p.15].
					double ph2 = std::fmod(ph + 0.5 * Ds, Ds);
					float w1 = std::sin(float(M_PI * ph / Ds));
					float w2 = std::sin(float(M_PI * ph2 / Ds));
					rd[c] = w1 * w1 * mem[c].read(w, 2.0 * ph + 1.0) + w2 * w2 * mem[c].read(w, 2.0 * ph2 + 1.0);
				}
				ph += 1.0;
			}
			else {
				Tap& t = tap[c];
				float v = readForward(c, D[c]);
				if (t.fade < 1.f) {
					double Dold = std::max(2.0 / fs, std::min(withURate(c, t.old, f.uRate), maxDelaySamples() / fs));
					float o = readForward(c, Dold);
					float a = t.fade * float(M_PI) * 0.5f;
					v = std::cos(a) * o + std::sin(a) * v;
				}
				rd[c] = v;
			}
		}

		// ---- Colour, then halo [Manual p.12]
		float col[2];
		for (int c = 0; c < 2; c++)
			col[c] = color[c].process(rd[c]);
		float dl, dr, tl, tr;
		halo.process(col[0], col[1], dl, dr, tl, tr);
		float h = sHalo;
		// (est.) the halo (half diffusion, half tail) is mixed in with HALO and
		// the plain repeats give way a little; above half way the diffused
		// repeats also take the place of part of the plain ones in the
		// feedback paths, "injected ... for further manipulation" [Manual
		// p.12]. The diffusion is lossless, so this smears without adding
		// gain.
		float keep = 1.f - 0.45f * h;
		float add = 0.95f * h;
		float inject = h > 0.5f ? (h - 0.5f) * 1.4f : 0.f;
		float wet[2] = {keep * col[0] + add * (0.4f * dl + 0.6f * tl), keep * col[1] + add * (0.4f * dr + 0.6f * tr)};
		float fb[2] = {(1.f - inject) * col[0] + inject * dl, (1.f - inject) * col[1] + inject * dr};

		// ---- Feedback and write; HOLD writes nothing [Manual p.14]
		if (!holding) {
			if (sRepeats != repeatsAt) {
				repeatsAt = sRepeats;
				repeatsG = repeatsGain(sRepeats);
			}
			float g = repeatsG;
			float wr[2];
			if (pingOn && !skewed()) {
				// PING PONG: the inputs summed to mono into the left line,
				// the repeats crossing over at each pass (est.: which side
				// starts).
				float mono = f.inRConnected ? 0.5f * (in[0] + in[1]) : in[0];
				wr[0] = mono + g * fb[1];
				wr[1] = g * fb[0];
			}
			else if (pingOn) {
				// SWAP: the feedback paths swapped [Manual p.11]
				wr[0] = in[0] + g * fb[1];
				wr[1] = in[1] + g * fb[0];
			}
			else {
				wr[0] = in[0] + g * fb[0];
				wr[1] = in[1] + g * fb[1];
			}
			for (int c = 0; c < 2; c++) {
				// (est.) a fast limiter at 6 V, then a soft clip: it holds
				// the self-oscillation of REPEATS past unity, and a loud
				// input ducks the feedback, as the manual notes in Zone 0
				// [Manual p.16].
				float a = std::fabs(wr[c]);
				env[c] += (a > env[c] ? envAttack : envRelease) * (a - env[c]);
				float x = env[c] > kLimit ? wr[c] * kLimit / env[c] : wr[c];
				x = 1.6f * std::tanh(x / 1.6f);
				mem[c].buf[w] = x;
			}
			w = (w + 1) & mem[0].mask;
		}

		// ---- Out: an equal-power mix of the live signal and the repeats (est. the law)
		if (sMix != mixAt) {
			mixAt = sMix;
			float m = sMix * float(M_PI) * 0.5f;
			mixDry = std::cos(m);
			mixWet = std::sin(m);
		}
		const float dryG = mixDry, wetG = mixWet;
		outL = outputStage(kVolts * (dryG * in[0] + wetG * wet[0]));
		outR = outputStage(kVolts * (dryG * in[1] + wetG * wet[1]));

		// ---- RATE out [Manual p.8, p.14]
		for (int c = 0; c < 2; c++) {
			ratePhase[c] += 1.0 / std::max(2.0, D[c] * fs);
			if (ratePhase[c] >= 1.0) {
				ratePhase[c] -= std::floor(ratePhase[c]);
				pulse[c] = int(kRatePulse * fs);
			}
			else if (pulse[c] > 0)
				pulse[c]--;
		}
		rateOut = pulse[0] > 0 || pulse[1] > 0;
	}

	float rateOutVolts() const {
		return rateOut ? kRateOutVolts : 0.f;
	}
};

}  // namespace mimeo
