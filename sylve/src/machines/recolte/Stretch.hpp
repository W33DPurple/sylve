#pragma once
// (sons2, breaks) PITCH STRETCH: a loop on the tempo, its pitch its own. Pure
// C++17, no Rack header, nothing allocated, no lock (tests/test_breaks.cpp).
//
// What PITCH "keeps" did (two 80 ms grains started wherever the head was) blurs
// a break: each grain cuts a hit in two and lays it twice. STRETCH plays the
// take's HITS (BreakCut.hpp) as a beat slicer does and the room between them as
// a time-stretch does:
//   * on each hit the head crosses, the take is played from that hit, at its
//     own speed (TRANSPOSE: faster or slower), from its first frame: the
//     attack is the recording's, never smeared; the voice before fades out
//     over 2 ms under it (the same signal at the tempo of the take: no change);
//   * between the hits, two Hann grains overlapped by half (WSOLA): each new
//     grain goes on where the one before reads (the recording itself, to the
//     sample) as long as that is within half a hop of where the tempo's head
//     is; further, it starts near the head where it best matches what the
//     one before plays (the cross-correlation of the two, on a decimated
//     mono copy): no echo, no flanging, the level kept;
//   * a grain never reads into the next hit (its start is held back, and the
//     last 1.5 ms before it fade out): at a slower tempo the decay of a hit is
//     what is stretched, the next attack waits for its time;
//   * grains of 6..40 ms, a segment's: half of the time the segment lasts at
//     the take's speed (a sixteenth of a break: short grains; a held chord
//     between two hits far apart: long ones).
// The head (`c`, content frames, the tempo's) and its speed (`step`) come from
// the engine at each sample, the reading speed (`rate`: the take's own times
// TRANSPOSE) too. A jump of the head (a slice tapped, START, a GEN of slices,
// the loop's end) is a new segment from where the head lands.
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace breakcut {

struct Stretch {
	struct Grain {
		double start = 0.0;
		int age = 0;
	};
	static constexpr int kRefMax = 512, kCandMax = 1280;

	bool on = false;
	int seg = -1;
	double segA = 0.0, segE = 0.0;  // the segment's first frame and its end (the next hit), the head's frames
	double lastC = 0.0, lastRate = 1.0;
	Grain g[2];
	int len = 2, hop = 1;
	// The voice before a new segment, fading out under it.
	Grain og[2];
	int olen = 2;
	double osegE = 0.0;
	int oldLeft = 0, fadeLen = 1;
	double orate = 1.0;
	int searches = 0;  // (tests) correlations run
	float ref[kRefMax] = {}, cand[kCandMax] = {};

	void reset() {
		on = false;
		seg = -1;
		oldLeft = 0;
	}

	/// The segment of content frame `cm` (0 <= cm < frames) among `nh` hits.
	static int segmentOf(const int* hits, int nh, double cm) {
		int lo = 0, hi = nh - 1;
		while (lo < hi) {
			int mid = (lo + hi + 1) / 2;
			if (hits[mid] <= cm)
				lo = mid;
			else
				hi = mid - 1;
		}
		return lo;
	}

	/// One sample: `src` reads the take (read(pos, l, r): stereo at any content
	/// position, wrapped; mono(pos): one frame, any scale, for the search).
	template <class Src>
	void sample(Src& src, double c, double step, double rate, const int* hits, int nh, int frames, float sr, float& l, float& r) {
		static const int zero[1] = {0};
		if (nh <= 0 || !hits) {
			hits = zero;
			nh = 1;
		}
		rate = std::max(1e-4, std::fabs(rate));
		// Retune around the current read position, not the beginning of each grain.
		if (on && rate != lastRate)
			for (Grain& x : g) x.start += x.age * (lastRate - rate);
		lastRate = rate;
		double fr = static_cast<double>(std::max(1, frames));
		double cm = std::fmod(c, fr);
		if (cm < 0.0)
			cm += fr;
		int k = segmentOf(hits, nh, cm);
		bool jump = std::fabs(c - (lastC + step)) > std::max(2.0, 2.0 * std::fabs(step));
		if (!on || jump || k != seg)
			begin(c, cm, k, rate, hits, nh, fr, sr, !on);
		lastC = c;
		// The new grain of a hop: where the one before goes on, or near the head.
		for (int i = 0; i < 2; i++) {
			if (g[i].age < len)
				continue;
			const Grain& o = g[1 - i];
			double natural = o.start + o.age * rate;
			double target = c + hop * (step - rate);  // its window's peak on the head
			double tol = 0.5 * hop * rate;
			double start = natural;
			if (std::fabs(natural - target) > tol)
				start = search(src, natural, target, tol, rate, sr);
			// Never into the next hit; never before this one.
			double margin = 0.0015 * sr * rate;
			double latest = segE - margin - len * rate;
			if (start > latest)
				start = latest;
			if (start < segA)
				start = segA;
			g[i].start = start;
			g[i].age = 0;
		}
		float nl = 0.f, nr = 0.f;
		voice(src, g, len, segE, rate, sr, nl, nr);
		for (Grain& x : g)
			x.age++;
		if (oldLeft > 0) {
			float ol = 0.f, orr = 0.f;
			voice(src, og, olen, osegE, orate, sr, ol, orr);
			for (Grain& x : og)
				x.age++;
			float w = static_cast<float>(oldLeft) / fadeLen;
			nl = nl * (1.f - w) + ol * w;
			nr = nr * (1.f - w) + orr * w;
			oldLeft--;
		}
		l = nl;
		r = nr;
	}

private:
	/// A new segment `k` from content frame `cm` (the head at `c`).
	void begin(double c, double cm, int k, double rate, const int* hits, int nh, double fr, float sr, bool first) {
		if (on) {
			og[0] = g[0];
			og[1] = g[1];
			olen = len;
			osegE = segE;
			orate = rate;
			fadeLen = std::max(1, static_cast<int>(0.002f * sr));
			oldLeft = fadeLen;
		}
		double base = c - cm;
		segA = base + hits[k];
		segE = base + (k + 1 < nh ? static_cast<double>(hits[k + 1]) : fr);
		// From the hit when the head has just crossed it (the attack whole);
		// from the head after a jump or at the first sample (no step in the sound).
		double p0 = !first && c - segA <= 0.003 * sr * rate ? segA : c;
		double out = (segE - p0) / rate;  // samples the segment lasts at the take's speed
		int n = static_cast<int>(std::lround(0.5 * out));
		n = std::max(static_cast<int>(0.006f * sr), std::min(static_cast<int>(0.04f * sr), n));
		len = std::max(4, n & ~1);
		hop = len / 2;
		g[0].start = p0 - hop * rate;
		g[0].age = hop;
		g[1].start = p0;
		g[1].age = 0;
		seg = k;
		on = true;
	}
	/// The two grains of a voice, the Hann windows, the fade before `end`.
	template <class Src>
	static void voice(Src& src, const Grain* gs, int n, double end, double rate, float sr, float& l, float& r) {
		double margin = 0.0015 * sr * rate;
		l = r = 0.f;
		for (int i = 0; i < 2; i++) {
			const Grain& x = gs[i];
			if (x.age >= n)
				continue;
			double s0 = std::sin(3.141592653589793 * x.age / n);
			float w = static_cast<float>(s0 * s0);
			if (w <= 0.f)
				continue;
			double pos = x.start + x.age * rate;
			double gate = (end - pos) / margin;
			if (gate <= 0.0)
				continue;
			if (gate < 1.0)
				w *= static_cast<float>(gate);
			float a, b;
			src.read(pos, a, b);
			l += w * a;
			r += w * b;
		}
	}
public:
	/// Near `target` (+/- `tol`), the start that best goes on from `natural`:
	/// the normalised cross-correlation over the overlap (a hop), decimated.
	/// (lot 29) `rate` < 0: read backwards; used by the two grains of PITCH keeps too.
	template <class Src>
	double search(const Src& src, double natural, double target, double tol, double rate, float sr) {
		searches++;
		int dec = std::max(2, static_cast<int>(std::lround(sr / 12000.f)));
		double stepF = dec * rate;
		int nRef = std::min(kRefMax, std::max(4, hop / dec));
		int nLag = static_cast<int>(2.0 * tol / std::fabs(stepF)) + 1;
		nLag = std::max(1, std::min(kCandMax - nRef, nLag));
		double c0 = rate < 0.0 ? target + tol : target - tol;
		for (int j = 0; j < nRef; j++)
			ref[j] = src.mono(natural + j * stepF);
		for (int m = 0; m < nLag + nRef; m++)
			cand[m] = src.mono(c0 + m * stepF);
		double e = 0.0;
		for (int j = 0; j < nRef; j++)
			e += static_cast<double>(cand[j]) * cand[j];
		double best = -1e30;
		int bestLag = (nLag - 1) / 2;
		for (int m = 0; m < nLag; m++) {
			double xy = 0.0;
			for (int j = 0; j < nRef; j++)
				xy += static_cast<double>(ref[j]) * cand[m + j];
			double score = xy / std::sqrt(e + 1e-9);
			if (score > best) {
				best = score;
				bestLag = m;
			}
			e += static_cast<double>(cand[m + nRef]) * cand[m + nRef] - static_cast<double>(cand[m]) * cand[m];
			if (e < 0.0)
				e = 0.0;
		}
		return c0 + bestLag * stepF;
	}
};

}  // namespace breakcut
