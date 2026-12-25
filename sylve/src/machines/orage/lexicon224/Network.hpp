// The reverberation network, run once per 20 kHz sample.
//
// WHAT IS DOCUMENTED AND WHAT IS NOT. The programs of the 224 are microcode
// in its ROMs; no manual gives their delay offsets or their wiring. What is
// published and used here:
//  - the shape of the hall of the 224 family, from the annotated microcode of
//    the 224XL Concert Hall [FW, annotations/concert_hall_224xl.json]: two
//    mirrored halves, one per input; each input enters times 26/32; each half
//    has two lattice all-pass "diffuser" cells driven by DIFFUSION
//    (coefficients 12/32 and 10/32 at the factory setting), a "tank" of delay
//    lines and all-pass cells (coefficient 13/32), a one-pole filter carrying
//    the signed LOW - MID coefficient (the bass / mid split), taps across to
//    the other half, one pair of adjacent taps whose weights sum to 32/32 and
//    which the control computer moves all the time (the chorusing of Mode
//    Enhancement), "pre-echo" taps and four output mixers A, B, C, D;
//  - Dattorro's plate "in the style of Griesinger" [DA]: two input diffuser
//    pairs, then a figure of eight of two halves, each a modulated all-pass,
//    a delay, a damping low-pass, a decay gain, a second all-pass, a second
//    delay and a decay gain, crossing into the other half; outputs summed
//    from seven taps with alternating signs;
//  - the arithmetic [FW]: coefficients are n/32, words saturate (no wrap).
// What I built: every program is that figure of eight, with its own lengths,
// which are MY ESTIMATES (Common.hpp), chosen from the descriptions of the
// owner's manual and bound by the 16384 words of the real memory. The plate
// keeps Dattorro's proportions, shortened by 0.75 to fit that memory at
// 20 kHz with the stereo pre-delay of the 224.
#pragma once
#include "Common.hpp"

namespace lex224 {

/** A delay line. ago(n), called before write(), is the sample written n
ticks ago; read(n), called after it, counts from the sample just written. */
struct Line {
	std::vector<float> buf;
	int mask = 0, w = 0;

	void setSize(int n) {
		int s = 16;
		while (s < n + 4)
			s <<= 1;
		buf.assign(s, 0.f);
		mask = s - 1;
		w = 0;
	}
	void clear() {
		std::fill(buf.begin(), buf.end(), 0.f);
	}
	float ago(int n) const {
		return buf[(w + 1 - n) & mask];
	}
	void write(float x) {
		w = (w + 1) & mask;
		buf[w] = x;
	}
	float read(int n) const {
		return buf[(w - n) & mask];
	}
};

/** A word of the machine: it saturates at full scale [FW], and here it is
also where a dying tail is cut to a true zero. */
inline float word(float x, bool* overflow) {
	if (x > 1.f) {
		*overflow = true;
		return 1.f;
	}
	if (x < -1.f) {
		*overflow = true;
		return -1.f;
	}
	return std::fabs(x) < 1e-12f ? 0.f : x;
}

/** One moving tap of Mode Enhancement. [OM] the control computer alters the
tap as the music plays; the rate parameter (1 to 16, 2 at the factory) is
"the amount of time between delay line updates" and the pitch shift one "the
size of the delay line update steps" [UA]. [FW] the tap is a pair of adjacent
taps weighted n/32 and (32 - n)/32: steps of 1/32 of a sample.
[E] the period of an update (4 samples per unit of rate), the travel and the
way the tap wanders (to a random goal, then to another). */
struct MovingTap {
	int pos32 = 0;      // offset, in 1/32 of a sample
	int goal32 = 0;
	int counter = 0;
	uint32_t seed = 1;

	int random(int range32) {
		seed = seed * 1664525u + 1013904223u;
		return (int) ((seed >> 8) % (uint32_t) (2 * range32 + 1)) - range32;
	}

	void tick(int rate, int step, int excursion) {
		if (--counter > 0)
			return;
		counter = 4 * rate;
		int range = 32 * excursion;
		if (pos32 == goal32) {
			// A new goal, at least a third of the travel away.
			for (int i = 0; i < 8; i++) {
				goal32 = random(range);
				if (std::abs(goal32 - pos32) > range / 3)
					break;
			}
		}
		if (pos32 < goal32)
			pos32 = std::min(pos32 + step, goal32);
		else
			pos32 = std::max(pos32 - step, goal32);
	}
};

struct NetworkParams {
	int program = SMALL_HALL_B;
	float bassTime = 3.f, midTime = 2.f;    // seconds
	float crossoverHz = 540.f, trebleHz = 4400.f;
	int depth = 23;                           // 0 to 71
	int predelayMs = 24;
	int diffusion = 21;                       // 1 to 63
	bool modeEnhancement = true;
	int enhanceRate = 2, pitchShift = 1;      // 1 to 16
	bool decayOptimization = true;
	int decayOptAmount = 5;                   // 1 to 16, lower is stronger
	bool keepTail = false;                    // (an2212 moteurs) Mode Enhancement switched: the memory kept (a MOD knob; the machine's own button clears it)
};

struct Network {
	const Program* prog = &kPrograms[0];
	int program = -1;
	Line pre[2], diff[2][4], early[2], ap1[2], d1[2], ap2[2], d2[2];
	MovingTap tap[2];
	float cross[2] = {}, xLp[2][2] = {}, tLp[2][2] = {}, inLp[2] = {};
	float hp[2] = {}, hpIn[2] = {};
	// Coefficients, and the values they glide to.
	float gLow[2][2] = {}, gMid[2][2] = {}, gLowT[2][2] = {}, gMidT[2][2] = {};
	float aX = 1.f, aT = 1.f, aXT = 1.f, aTT = 1.f;
	float gDiff = 0.4f, gDiffT = 0.4f, earlyMix = 1.f, earlyMixT = 1.f;
	float envelope = 0.f;
	int preSamples = 0;
	bool overflow = false;
	NetworkParams last;
	bool primed = false;

	Network() {
		// The largest of each line, over all the programs.
		int nDiff = 0, nAp1 = 0, nD1 = 0, nAp2 = 0, nD2 = 0, nEarly = 0, nPre = 0;
		for (const Program& p : kPrograms)
			for (int h = 0; h < 2; h++) {
				for (int i = 0; i < 4; i++)
					nDiff = std::max(nDiff, p.diffLen[h][i]);
				nAp1 = std::max(nAp1, p.ap1[h] + p.excursion + 2);
				nD1 = std::max(nD1, p.d1[h]);
				nAp2 = std::max(nAp2, p.ap2[h]);
				nD2 = std::max(nD2, p.d2[h]);
				nEarly = std::max(nEarly, p.early[h]);
				nPre = std::max(nPre, (int) ((p.preMax - p.preMin) * 0.001f * kMachineRate));
			}
		for (int h = 0; h < 2; h++) {
			pre[h].setSize(nPre + 2);
			for (int i = 0; i < 4; i++)
				diff[h][i].setSize(nDiff + 2);
			early[h].setSize(nEarly + 2);
			ap1[h].setSize(nAp1 + 2);
			d1[h].setSize(nD1 + 2);
			ap2[h].setSize(nAp2 + 2);
			d2[h].setSize(nD2 + 2);
			tap[h].seed = 22400u + 977u * h;
		}
	}

	/** Empties the memory: the tail stops. */
	void clear() {
		for (int h = 0; h < 2; h++) {
			pre[h].clear();
			for (int i = 0; i < 4; i++)
				diff[h][i].clear();
			early[h].clear();
			ap1[h].clear();
			d1[h].clear();
			ap2[h].clear();
			d2[h].clear();
			cross[h] = inLp[h] = hp[h] = hpIn[h] = 0.f;
			for (int s = 0; s < 2; s++)
				xLp[h][s] = tLp[h][s] = 0.f;
		}
		envelope = 0.f;
	}

	/** The gain of a stretch of the loop T seconds long for a reverberation
	time rt: 60 dB lost in rt. */
	static float gainFor(float seconds, float rt) {
		return std::pow(10.f, -3.f * seconds / std::max(rt, 0.05f));
	}

	static float onePole(float hz) {
		return 1.f - std::exp(-2.f * kPi * hz / kMachineRate);
	}

	static bool same(const NetworkParams& a, const NetworkParams& b) {
		return a.program == b.program && a.bassTime == b.bassTime && a.midTime == b.midTime && a.crossoverHz == b.crossoverHz
			&& a.trebleHz == b.trebleHz && a.depth == b.depth && a.predelayMs == b.predelayMs && a.diffusion == b.diffusion
			&& a.modeEnhancement == b.modeEnhancement && a.enhanceRate == b.enhanceRate && a.pitchShift == b.pitchShift
			&& a.decayOptimization == b.decayOptimization && a.decayOptAmount == b.decayOptAmount;
	}

	void configure(const NetworkParams& p) {
		if (primed && same(p, last))
			return;
		if (p.program != program) {
			program = clampi(p.program, 0, PROGRAMS - 1);
			prog = &kPrograms[program];
			clear();
			primed = false;
		}
		// [UA] switching Mode Enhancement "resets the algorithm" and so kills
		// the tail, "just as with the original hardware".
		if (primed && p.modeEnhancement != last.modeEnhancement && !p.keepTail)
			clear();
		for (int h = 0; h < 2; h++) {
			// Each stretch of the loop is an all-pass and a delay line; an
			// all-pass of n samples delays by n on average.
			float t1 = (prog->ap1[h] + prog->d1[h]) / kMachineRate;
			float t2 = (prog->ap2[h] + prog->d2[h]) / kMachineRate;
			gLowT[h][0] = gainFor(t1, p.bassTime);
			gMidT[h][0] = gainFor(t1, p.midTime);
			gLowT[h][1] = gainFor(t2, p.bassTime);
			gMidT[h][1] = gainFor(t2, p.midTime);
		}
		aXT = onePole(p.crossoverHz);
		// The top of the TREBLE DECAY table, 10.9 kHz, is above half the
		// sampling rate: [E] there the filter is taken out.
		aTT = p.trebleHz >= 10000.f ? 1.f : onePole(p.trebleHz);
		// [FW] the diffuser coefficients are 12/32 and 10/32 at the factory
		// DIFFUSION of the hall (21 to 24): hence diffusion / 56, in steps of
		// 1/32. [UA] the density is greatest near 32 to 37 and falls above 40,
		// which is what an all-pass does as its coefficient nears 1.
		int n32 = clampi((int) std::lround(32.f * (prog->diffusionFixed ? 34 : p.diffusion) / 56.f), 0, 30);
		gDiffT = n32 / 32.f;
		// [OM] DEPTH: 0 is close, 71 distant; low depth "emphasizes the early
		// parts of the initial sound", and it acts on outputs A and C only.
		// [E] it is the level of the pre-echo taps.
		earlyMixT = prog->earlyGain * (1.f - clampi(p.depth, 0, 71) / 71.f);
		preSamples = (int) std::lround((clampi(p.predelayMs, prog->preMin, prog->preMax) - prog->preMin) * 0.001f * kMachineRate);
		if (!primed) {
			for (int h = 0; h < 2; h++)
				for (int s = 0; s < 2; s++) {
					gLow[h][s] = gLowT[h][s];
					gMid[h][s] = gMidT[h][s];
				}
			aX = aXT;
			aT = aTT;
			gDiff = gDiffT;
			earlyMix = earlyMixT;
			primed = true;
		}
		last = p;
	}

	/** One sample. `in` are the two converted inputs, `out` the four words
	sent to the DAC (A, B, C, D). */
	void tick(const float in[2], float out[4]) {
		const Program& p = *prog;
		// The coefficients glide: 25 ms.
		const float k = 0.002f;
		for (int h = 0; h < 2; h++)
			for (int s = 0; s < 2; s++) {
				gLow[h][s] += k * (gLowT[h][s] - gLow[h][s]);
				gMid[h][s] += k * (gMidT[h][s] - gMid[h][s]);
			}
		aX += k * (aXT - aX);
		aT += k * (aTT - aT);
		gDiff += k * (gDiffT - gDiff);
		earlyMix += k * (earlyMixT - earlyMix);

		// The inputs are transformer coupled [SM]: nothing passes at 0 Hz.
		// [E] the corner, 10 Hz. Then times 26/32 [FW], and [E] by half again:
		// my networks need that room below the saturation of the words to
		// take a full-scale input at the factory settings without overflow.
		float x[2];
		for (int h = 0; h < 2; h++) {
			hp[h] = in[h] - hpIn[h] + 0.99686f * hp[h];
			hpIn[h] = in[h];
			if (std::fabs(hp[h]) < 1e-12f)
				hp[h] = 0.f;
			x[h] = hp[h] * (13.f / 32.f);
		}
		if (p.monoIn)
			x[0] = x[1] = 0.5f * (x[0] + x[1]);

		// Decay Optimization. [OM] it alters the program as the music plays,
		// with a level detector; small values make the decay "clearer and less
		// colored, at the expense of the evenness". [UA] it "dynamically
		// reduces reverb diffusion and coloration in response to input signal
		// levels". [E] how: the all-passes of the loop are opened while there is
		// signal at the input, and close again in 0.3 s when it stops.
		float level = std::max(std::fabs(x[0]), std::fabs(x[1]));
		envelope = level > envelope ? level : envelope + 0.00017f * (level - envelope);
		float open = 0.f;
		if (last.decayOptimization && p.hasDecayOpt)
			open = 0.6f * (17 - clampi(last.decayOptAmount, 1, 16)) / 16.f * clampf(envelope * 16.f, 0.f, 1.f);
		float g1 = p.gAp1 * (1.f - open), g2 = p.gAp2 * (1.f - open);

		float e[2];
		for (int h = 0; h < 2; h++) {
			// Pre-delay.
			pre[h].write(x[h]);
			float v = pre[h].read(preSamples);
			if (p.trebleOnInput) {
				inLp[h] += aT * (v - inLp[h]);
				v = inLp[h];
			}
			// The input diffusers.
			for (int i = 0; i < p.diffusers; i++) {
				float g = gDiff * p.diffScale[i];
				float z = diff[h][i].ago(p.diffLen[h][i]);
				float u = v - g * z;
				diff[h][i].write(word(u, &overflow));
				v = z + g * u;
			}
			early[h].write(v);
			e[h] = early[h].read(p.early[h]);

			// The loop: what comes across from the other half, and the input.
			float t = v + cross[h];
			// First all-pass, with the moving tap.
			if (last.modeEnhancement)
				tap[h].tick(clampi(last.enhanceRate, 1, 16), clampi(last.pitchShift, 1, 16), p.excursion);
			int pos = 32 * (p.ap1[h]) + tap[h].pos32;
			int whole = pos >> 5;
			float frac = (pos & 31) / 32.f;
			float z = ap1[h].ago(whole) * (1.f - frac) + ap1[h].ago(whole + 1) * frac;
			float u = t - g1 * z;
			ap1[h].write(word(u, &overflow));
			float y = z + g1 * u;
			// First delay, then TREBLE DECAY and the bass / mid split.
			d1[h].write(word(y, &overflow));
			y = decay(h, 0, d1[h].read(p.d1[h]), true);
			// Second all-pass, second delay.
			z = ap2[h].ago(p.ap2[h]);
			u = y - g2 * z;
			ap2[h].write(word(u, &overflow));
			y = z + g2 * u;
			d2[h].write(word(y, &overflow));
		}
		// Across: each half feeds the other on the next sample.
		for (int h = 0; h < 2; h++)
			cross[1 - h] = decay(h, 1, d2[h].read(p.d2[h]), p.trebleBothSegments);

		// The outputs. The seven taps and their signs are those of [DA], taken
		// at the same fractions of each line.
		auto at = [](const Line& l, int len, float f) {
			return l.read((int) (f * (len - 1)));
		};
		float a = at(d1[1], p.d1[1], 0.0597f) + at(d1[1], p.d1[1], 0.6679f) - at(ap2[1], p.ap2[1], 0.7203f) + at(d2[1], p.d2[1], 0.5366f)
			- at(d1[0], p.d1[0], 0.4469f) - at(ap2[0], p.ap2[0], 0.1039f) - at(d2[0], p.d2[0], 0.2866f);
		float c = at(d1[0], p.d1[0], 0.0793f) + at(d1[0], p.d1[0], 0.8145f) - at(ap2[0], p.ap2[0], 0.6822f) + at(d2[0], p.d2[0], 0.7186f)
			- at(d1[1], p.d1[1], 0.5006f) - at(ap2[1], p.ap2[1], 0.1261f) - at(d2[1], p.d2[1], 0.0383f);
		out[0] = p.wetGain * (a + earlyMix * e[0]);
		out[2] = p.wetGain * (c + earlyMix * e[1]);
		if (p.rearIsFront) {
			out[3] = out[0];
			out[1] = out[2];
		}
		else {
			// [OM] B and D are for quadraphony, DEPTH does not act on them,
			// and they are "not as satisfactory" alone. [E] their taps.
			float b = at(d1[0], p.d1[0], 0.2113f) - at(d2[0], p.d2[0], 0.6131f) + at(ap2[0], p.ap2[0], 0.4517f) - at(d2[1], p.d2[1], 0.8311f);
			float d = at(d1[1], p.d1[1], 0.2731f) - at(d2[1], p.d2[1], 0.5713f) + at(ap2[1], p.ap2[1], 0.3907f) - at(d2[0], p.d2[0], 0.9049f);
			out[1] = p.wetGain * 1.32f * b;
			out[3] = p.wetGain * 1.32f * d;
		}
	}

	/** The end of a stretch of the loop: TREBLE DECAY, a low-pass "above which
	the decay is very rapid" [OM], then the split of the decay, mid gain on
	everything plus (low - mid) on what is below CROSSOVER [FW]. */
	float decay(int h, int s, float y, bool treble) {
		if (treble) {
			tLp[h][s] += aT * (y - tLp[h][s]);
			if (std::fabs(tLp[h][s]) < 1e-12f)
				tLp[h][s] = 0.f;
			y = tLp[h][s];
		}
		xLp[h][s] += aX * (y - xLp[h][s]);
		if (std::fabs(xLp[h][s]) < 1e-12f)
			xLp[h][s] = 0.f;
		return gMid[h][s] * y + (gLow[h][s] - gMid[h][s]) * xLp[h][s];
	}
};

}  // namespace lex224
