#pragma once
// (lot 9) MATCH: the tone of the master brought gently towards a reference.
// Nine wide sections (a shelf at each end, bells of Q 1 an octave apart), each
// within +-4 dB, their sum too; the amount (P_RM_AMT, 0 to 100 %) scales them.
//
//   ToneBank      the mean level of a sound in the nine bands (two band-passes in
//                 a row a band: a sub 40 dB louder does not leak into the top). The
//                 same code measures the reference (Reference.hpp, its own
//                 thread) and what ECORCE plays (audio thread, only while a
//                 reference is there). The quiet passages do not count.
//   matchGains()  the nine gains: the gap between the two, its mean left out (the
//                 loudness is not the tone), smoothed over the neighbours,
//                 bounded, then solved for the overlap of the sections.
//   MatchEq       the sections. Amount 0: a wire, nothing touched.
//
// Pure C++17, no Rack header, nothing allocated.
#include "Loudness.hpp"

#include <cmath>

namespace ecorce {

/// (lot2012 console2) A biquad as RBJ's cookbook draws it: a band-pass (0 dB at
/// its peak) or a peaking EQ of `db`.
inline void rbjBandpass(Biquad& b, double hz, double q, double sr) {
	double w = 2.0 * 3.14159265358979323846 * std::min(hz, 0.45 * sr) / sr, al = std::sin(w) / (2.0 * q), a0 = 1.0 + al;
	b.b0 = al / a0;
	b.b1 = 0.0;
	b.b2 = -al / a0;
	b.a1 = -2.0 * std::cos(w) / a0;
	b.a2 = (1.0 - al) / a0;
}
inline void rbjPeak(Biquad& b, double hz, double q, double db, double sr) {
	double A = std::pow(10.0, db / 40.0), w = 2.0 * 3.14159265358979323846 * std::min(hz, 0.45 * sr) / sr;
	double al = std::sin(w) / (2.0 * q), c = std::cos(w), a0 = 1.0 + al / A;
	b.b0 = (1.0 + al * A) / a0;
	b.b1 = -2.0 * c / a0;
	b.b2 = (1.0 - al * A) / a0;
	b.a1 = -2.0 * c / a0;
	b.a2 = (1.0 - al / A) / a0;
}
/// The same book's shelves (slope 0.7: no bump at the corner).
inline void rbjShelf(Biquad& b, double hz, double db, double sr, bool high) {
	const double A = std::pow(10.0, db / 40.0), w = 2.0 * 3.14159265358979323846 * std::min(hz, 0.45 * sr) / sr, c = std::cos(w);
	const double al = std::sin(w) / 2.0 * std::sqrt((A + 1.0 / A) * (1.0 / 0.7 - 1.0) + 2.0), sq = 2.0 * std::sqrt(A) * al, s = high ? -1.0 : 1.0;
	const double a0 = (A + 1.0) + s * (A - 1.0) * c + sq;
	b.b0 = A * ((A + 1.0) - s * (A - 1.0) * c + sq) / a0;
	b.b1 = s * 2.0 * A * ((A - 1.0) - s * (A + 1.0) * c) / a0;
	b.b2 = A * ((A + 1.0) - s * (A - 1.0) * c - sq) / a0;
	b.a1 = -s * 2.0 * ((A - 1.0) + s * (A + 1.0) * c) / a0;
	b.a2 = ((A + 1.0) + s * (A - 1.0) * c - sq) / a0;
}
/// The gain of a biquad at `hz`, in dB.
inline double biquadDb(const Biquad& b, double hz, double sr) {
	const double w = 2.0 * 3.14159265358979323846 * hz / sr, c = std::cos(w), s = std::sin(w), c2 = std::cos(2.0 * w), s2 = std::sin(2.0 * w);
	const double nr = b.b0 + b.b1 * c + b.b2 * c2, ni = b.b1 * s + b.b2 * s2, dr = 1.0 + b.a1 * c + b.a2 * c2, di = b.a1 * s + b.a2 * s2;
	return 10.0 * std::log10(std::max((nr * nr + ni * ni) / std::max(dr * dr + di * di, 1e-30), 1e-24));
}

constexpr int kMatchBands = 9;
constexpr float kMatchHz[kMatchBands] = {45.f, 90.f, 180.f, 355.f, 710.f, 1400.f, 2800.f, 5600.f, 11200.f};
constexpr const char* kMatchNames[kMatchBands] = {"SUB", "BASS", "LOWS", "LOW MID", "MID", "HI MID", "PRES", "TREBLE", "AIR"};
constexpr float kMatchMaxDb = 4.f;

/// Section `i` of MATCH at `db`.
inline void matchSection(Biquad& b, int i, double db, double sr) {
	if (i == 0 || i == kMatchBands - 1)
		rbjShelf(b, i == 0 ? 63.0 : 8000.0, db, sr, i > 0);
	else
		rbjPeak(b, kMatchHz[i], 1.0, db, sr);
}
/// The nine sections together at `hz`, in dB.
inline double matchDb(const float* gain, double hz, double sr) {
	double db = 0.0;
	Biquad b;
	for (int i = 0; i < kMatchBands; i++)
		if (std::fabs(gain[i]) > 1e-4f) {
			matchSection(b, i, gain[i], sr);
			db += biquadDb(b, hz, sr);
		}
	return db;
}

struct ToneBank {
	static constexpr float kQuiet = -55.f;  // dBFS: under it a block does not count
	static constexpr float kBreak = 9.f;    // dB under the mean: a break, not the tone
	static constexpr int kLong = 200;       // blocks of 0.1 s the mean remembers (a running one)
	Biquad band[kMatchBands][2][2];
	double sum[kMatchBands] = {}, all = 0.0;
	int fill = 0, block = 4800, blocks = 0, quieter = 0;
	double mean[kMatchBands] = {}, meanAll = 0.0;

	void setSampleRate(float sr) {
		block = std::max(1, static_cast<int>(0.1f * sr));
		for (int i = 0; i < kMatchBands; i++)
			for (int c = 0; c < 2; c++)
				for (int k = 0; k < 2; k++) {
					rbjBandpass(band[i][c][k], kMatchHz[i], 1.2, sr);
					band[i][c][k].reset();
				}
		restart();
	}
	void restart() {
		for (double& s : sum)
			s = 0.0;
		all = 0.0;
		fill = 0;
		restartMean();
	}
	void restartMean() {
		for (double& m : mean)
			m = 0.0;
		meanAll = 0.0;
		blocks = quieter = 0;
	}
	/// Seconds of sound in the mean.
	float seconds() const { return 0.1f * static_cast<float>(blocks); }
	/// One stereo sample in volts. True when a block has just ended.
	bool process(float l, float r) {
		const double x[2] = {l * 0.1, r * 0.1};  // 10 V = 1
		all += x[0] * x[0] + x[1] * x[1];
		for (int i = 0; i < kMatchBands; i++)
			for (int c = 0; c < 2; c++) {
				const double y = band[i][c][1].process(band[i][c][0].process(x[c]));
				sum[i] += y * y;
			}
		if (++fill < block)
			return false;
		const double e = all / block, db = 10.0 * std::log10(e + 1e-15);
		const bool counts = db > kQuiet;
		if (counts && blocks > 0 && db < 10.0 * std::log10(meanAll + 1e-15) - kBreak && ++quieter < 80)
			;  // a break; after 8 s of it, that is how the piece is now
		else if (counts) {
			quieter = 0;
			blocks = blocks < 1000000 ? blocks + 1 : blocks;
			const double k = 1.0 / std::min(blocks, kLong);
			meanAll += k * (e - meanAll);
			for (int i = 0; i < kMatchBands; i++)
				mean[i] += k * (sum[i] / block - mean[i]);
		}
		for (double& s : sum)
			s = 0.0;
		all = 0.0;
		fill = 0;
		return true;
	}
	float db(int i) const { return static_cast<float>(10.0 * std::log10(mean[i] + 1e-12)); }
};

/// The gains (at 100 %) that bring `ours` to `theirs` (dB in the nine bands), `applied` the gains
/// that were in while `ours` was measured. Every gain and their sum within +-kMatchMaxDb.
inline void matchGains(const float* ours, const float* theirs, const float* applied, double sr, float* out) {
	double gap[kMatchBands], want[kMatchBands], mean = 0.0;
	for (int i = 0; i < kMatchBands; i++) {
		gap[i] = std::max(-24.0, std::min(24.0, static_cast<double>(theirs[i]) - ours[i]));
		if (i > 0 && i < kMatchBands - 1)
			mean += gap[i] / (kMatchBands - 2);
	}
	for (int i = 0; i < kMatchBands; i++) {
		gap[i] = gap[i] - mean + matchDb(applied, kMatchHz[i], sr);
		gap[i] = std::max(-2.0 * kMatchMaxDb, std::min(2.0 * kMatchMaxDb, gap[i]));  // one hole does not pull its neighbours down
	}
	for (int i = 0; i < kMatchBands; i++) {
		const double a = gap[i > 0 ? i - 1 : 0], b = gap[i < kMatchBands - 1 ? i + 1 : i];
		want[i] = std::max(-double(kMatchMaxDb), std::min(double(kMatchMaxDb), 0.25 * a + 0.5 * gap[i] + 0.25 * b));
		out[i] = static_cast<float>(want[i]);
	}
	for (int pass = 0; pass < 14; pass++) {  // the sections overlap: each gives what its neighbours do not
		double got[kMatchBands];
		for (int i = 0; i < kMatchBands; i++)
			got[i] = matchDb(out, kMatchHz[i], sr);
		for (int i = 0; i < kMatchBands; i++)
			out[i] = std::max(-kMatchMaxDb, std::min(kMatchMaxDb, out[i] + 0.6f * static_cast<float>(want[i] - got[i])));
	}
	double most = 0.0;
	for (int k = 0; k <= 60; k++)
		most = std::max(most, std::fabs(matchDb(out, 20.0 * std::pow(1000.0, k / 60.0), sr)));
	if (most > kMatchMaxDb)
		for (int i = 0; i < kMatchBands; i++)
			out[i] *= static_cast<float>(kMatchMaxDb / most);
}

struct MatchEq {
	Biquad s[kMatchBands][2];
	float now[kMatchBands] = {};
	int count = 0;
	bool running = false;
	void reset() {
		running = false;
		for (float& g : now)
			g = 0.f;
	}
	/// One stereo sample; `want` the gains to reach (dB), 30 ms away. `on` false: they are all 0.
	void process(bool on, const float* want, float sr, float& l, float& r) {
		if (!on && !running)
			return;
		if (!running) {
			for (int i = 0; i < kMatchBands; i++)
				for (int c = 0; c < 2; c++) {
					s[i][c] = Biquad();
					now[i] = 0.f;
				}
			count = 0;
			running = true;
		}
		if (count-- <= 0) {
			count = 15;
			const float k = 1.f - std::exp(-16.f / (0.03f * sr));
			bool any = false;
			for (int i = 0; i < kMatchBands; i++) {
				const float to = on ? want[i] : 0.f;
				if (now[i] != to) {
					now[i] += k * (to - now[i]);
					if (std::fabs(to - now[i]) < 1e-3f)
						now[i] = to;
					Biquad b;
					matchSection(b, i, now[i], sr);
					for (int c = 0; c < 2; c++)  // the coefficients, not the memory
						s[i][c].b0 = b.b0, s[i][c].b1 = b.b1, s[i][c].b2 = b.b2, s[i][c].a1 = b.a1, s[i][c].a2 = b.a2;
				}
				any = any || now[i] != 0.f;
			}
			if (!on && !any) {
				running = false;
				return;
			}
		}
		double x = l, y = r;
		for (int i = 0; i < kMatchBands; i++) {
			x = s[i][0].process(x);
			y = s[i][1].process(y);
		}
		l = static_cast<float>(x);
		r = static_cast<float>(y);
	}
};

}  // namespace ecorce
