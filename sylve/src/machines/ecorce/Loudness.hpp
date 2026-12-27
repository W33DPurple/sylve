#pragma once
// ECORCE's meter: loudness after ITU-R BS.1770-4 and EBU Tech 3341 / 3342
// (momentary 400 ms, short term 3 s, integrated with the two gates), and an
// approached true peak. Pure C++17, no Rack header, nothing allocated.
//
//   K weighting   the two filters of BS.1770-4 (a high shelf of +4 dB above
//                 about 1.7 kHz, then a high-pass at 38 Hz), worked out for
//                 any sample rate from their analog prototypes the way
//                 libebur128 does; at 48 kHz they give the coefficients
//                 printed in the recommendation (tests).
//   loudness      L = -0.691 + 10 log10(sum over channels of the mean square
//                 of the K-weighted signal), L and R weighted 1. Full scale is
//                 a peak of kFullScaleVolts: a 1 kHz sine at -20 dBFS in both
//                 channels (1 V peak) reads -20.0 LUFS, the reference of
//                 BS.1770 (its 0 dBFS sine in one channel reads -3.01 LKFS).
//   blocks        100 ms sub-blocks; momentary = the last 4 (400 ms), short
//                 term = the last 30 (3 s), refreshed ten times a second.
//   integrated    every 100 ms, the 400 ms block (75 % overlap) goes into a
//                 histogram of 0.1 LU bins from -70 to +10 LUFS with its
//                 energy: absolute gate -70 LUFS, relative gate 10 LU under
//                 the mean of what passed the first gate. The relative gate
//                 falls on a bin edge (0.1 LU at most of difference on the
//                 threshold, none on a steady signal).
//   true peak     four times oversampled (two half-band stages of the
//                 STUDIOFX Common.hpp, ~80 dB of rejection) and the largest
//                 of the four values: "approached", within a few tenths of a
//                 dB of BS.1770 Annex 2 (tests: a sine at a quarter of the
//                 rate whose samples miss its crests by 3 dB).
#include "Params.hpp"
#include "../studiofx/Common.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace ecorce {

/// One second-order section, transposed direct form II, in double.
struct Biquad {
	double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
	double z1 = 0.0, z2 = 0.0;
	void reset() { z1 = z2 = 0.0; }
	double process(double x) {
		double y = b0 * x + z1;
		z1 = b1 * x - a1 * y + z2;
		z2 = b2 * x - a2 * y;
		return y;
	}
	/// Butterworth (Q = 0.7071) low-pass or high-pass at `hz`.
	void butterworth(double hz, double sampleRate, bool high) {
		double k = std::tan(3.14159265358979323846 * std::min(hz, 0.45 * sampleRate) / sampleRate);
		double q = 0.70710678118654752;
		double norm = 1.0 / (1.0 + k / q + k * k);
		if (high) {
			b0 = norm;
			b1 = -2.0 * norm;
			b2 = norm;
		}
		else {
			b0 = k * k * norm;
			b1 = 2.0 * b0;
			b2 = b0;
		}
		a1 = 2.0 * (k * k - 1.0) * norm;
		a2 = (1.0 - k / q + k * k) * norm;
	}
};

/// The K weighting of BS.1770-4: stage 1 the shelf, stage 2 the high-pass.
struct KWeighting {
	Biquad shelf, hp;
	void setSampleRate(double sr) {
		// Stage 1 (the "pre-filter", the acoustic effect of the head).
		double f0 = 1681.974450955533, g = 3.999843853973347, q = 0.7071752369554196;
		double k = std::tan(3.14159265358979323846 * f0 / sr);
		double vh = std::pow(10.0, g / 20.0), vb = std::pow(vh, 0.4996667741545416);
		double a0 = 1.0 + k / q + k * k;
		shelf.b0 = (vh + vb * k / q + k * k) / a0;
		shelf.b1 = 2.0 * (k * k - vh) / a0;
		shelf.b2 = (vh - vb * k / q + k * k) / a0;
		shelf.a1 = 2.0 * (k * k - 1.0) / a0;
		shelf.a2 = (1.0 - k / q + k * k) / a0;
		// Stage 2 (RLB, the high-pass).
		f0 = 38.13547087602444;
		q = 0.5003270373238773;
		k = std::tan(3.14159265358979323846 * f0 / sr);
		a0 = 1.0 + k / q + k * k;
		hp.b0 = 1.0;
		hp.b1 = -2.0;
		hp.b2 = 1.0;
		hp.a1 = 2.0 * (k * k - 1.0) / a0;
		hp.a2 = (1.0 - k / q + k * k) / a0;
		reset();
	}
	void reset() {
		shelf.reset();
		hp.reset();
	}
	double process(double x) { return hp.process(shelf.process(x)); }
};

/// "No loudness yet" (silence, or less than a block): shown as "--".
constexpr float kNoLoudness = -99.f;

inline float loudnessOf(double meanSquare) {
	return meanSquare > 1e-12 ? static_cast<float>(-0.691 + 10.0 * std::log10(meanSquare)) : kNoLoudness;
}

struct Loudness {
	static constexpr int kSubBlocks = 30;  // 100 ms each: 3 s
	static constexpr int kBins = 800;      // -70 .. +10 LUFS, 0.1 LU each
	static constexpr float kLowest = -70.f;
	KWeighting k[2];
	int subLength = 4800, subFill = 0;
	double subSum = 0.0;
	double sub[kSubBlocks] = {};
	int subHead = 0, subCount = 0;
	float momentary_ = kNoLoudness, shortTerm_ = kNoLoudness, integrated_ = kNoLoudness;
	// The gating histogram of the integrated loudness.
	uint32_t binCount[kBins] = {};
	double binEnergy[kBins] = {};
	uint32_t blocks = 0;
	// (lot 10) The momentary moves by 10 ms (by 100 ms, a hit of 400 ms read up to 0.45 dB too low: EBU Tech 3341, signals
	// 13 and 14); the short term of every 100 ms counted for the loudness range (EBU Tech 3342).
	static constexpr int kFine = 40;
	double fine[kFine] = {}, fineSum = 0.0;
	int fineLength = 480, fineFill = 0, fineHead = 0;
	uint32_t shortCount[kBins] = {};
	float range_ = 0.f;

	void setSampleRate(float sr) {
		for (KWeighting& w : k)
			w.setSampleRate(sr);
		subLength = static_cast<int>(std::lround(0.1 * sr));
		if (subLength < 1)
			subLength = 1;
		fineLength = std::max(1, static_cast<int>(std::lround(0.01 * sr)));
		binPower(0);  // its table, made here and not while it plays
		reset();
	}
	/// Everything back to nothing (the filters too).
	void reset() {
		for (KWeighting& w : k)
			w.reset();
		subFill = 0;
		subSum = 0.0;
		for (double& s : sub)
			s = 0.0;
		subHead = subCount = 0;
		std::fill(fine, fine + kFine, 0.0);
		fineSum = 0.0;
		fineFill = fineHead = 0;
		momentary_ = shortTerm_ = kNoLoudness;
		resetIntegrated();
	}
	/// (corr3) The sound stopped for good: the blocks of the momentary and of the short term
	/// emptied at once (the integrated and the filters stay).
	void rest() {
		subFill = 0;
		subSum = 0.0;
		for (double& s : sub)
			s = 0.0;
		subHead = subCount = 0;
		std::fill(fine, fine + kFine, 0.0);
		fineSum = 0.0;
		fineFill = fineHead = 0;
		momentary_ = shortTerm_ = kNoLoudness;
	}
	/// The integrated loudness starts again (momentary and short term go on).
	void resetIntegrated() {
		for (uint32_t& c : binCount)
			c = 0;
		for (double& e : binEnergy)
			e = 0.0;
		blocks = 0;
		integrated_ = kNoLoudness;
		std::fill(shortCount, shortCount + kBins, 0u);
		range_ = 0.f;
	}

	/// One stereo sample, in volts.
	void process(float left, float right) {
		double l = k[0].process(static_cast<double>(left) / kFullScaleVolts);
		double r = k[1].process(static_cast<double>(right) / kFullScaleVolts);
		const double both = l * l + r * r;
		fineSum += both;
		if (++fineFill >= fineLength) {
			fine[fineHead] = fineSum / fineLength;
			fineHead = (fineHead + 1) % kFine;
			fineFill = 0;
			fineSum = 0.0;
			double e = 0.0;
			for (double f : fine)
				e += f;
			momentary_ = loudnessOf(e / kFine);
		}
		subSum += both;
		if (++subFill < subLength)
			return;
		// A sub-block of 100 ms: its mean square.
		sub[subHead] = subSum / subLength;
		subHead = (subHead + 1) % kSubBlocks;
		if (subCount < kSubBlocks)
			subCount++;
		subFill = 0;
		subSum = 0.0;
		shortTerm_ = loudnessOf(meanOf(subCount < kSubBlocks ? subCount : kSubBlocks));
		if (subCount >= 4)
			gate(meanOf(4));
		if (subCount >= kSubBlocks && shortTerm_ > kLowest) {
			shortCount[std::min(kBins - 1, static_cast<int>((shortTerm_ - kLowest) * 10.f))]++;
			if (subHead % 10 == 0)
				spread();
		}
	}
	/// (lot 10) The loudness range, LU (EBU Tech 3342): the short terms over -70 LUFS, those over their mean - 20 LU
	/// kept, from the 10th to the 95th hundredth of them.
	void spread() {
		double e = 0.0;
		uint32_t count = 0;
		for (int b = 0; b < kBins; b++) {
			if (!shortCount[b])
				continue;
			e += shortCount[b] * binPower(b);
			count += shortCount[b];
		}
		if (!count)
			return;
		const float relative = loudnessOf(e / count) - 20.f;
		const int from = std::max(0, static_cast<int>(std::ceil((relative - kLowest) * 10.f)));
		count = 0;
		for (int b = from; b < kBins; b++)
			count += shortCount[b];
		auto at = [&](double part) {
			uint32_t want = static_cast<uint32_t>(std::lround(part * (count - 1))) + 1, seen = 0;
			for (int b = from; b < kBins; b++)
				if ((seen += shortCount[b]) >= want)
					return b;
			return kBins - 1;
		};
		range_ = count ? 0.1f * static_cast<float>(at(0.95) - at(0.10)) : 0.f;
	}
	/// The mean square of the middle of a bin.
	static double binPower(int b) {
		static const auto kTable = [] {
			std::array<double, kBins> t{};
			for (int i = 0; i < kBins; i++)
				t[static_cast<size_t>(i)] = std::pow(10.0, 0.1 * (-70.0 + 0.1 * (i + 0.5) + 0.691));
			return t;
		}();
		return kTable[static_cast<size_t>(b)];
	}
	/// Mean square of the last `n` sub-blocks (fewer while there are not as many).
	double meanOf(int n) const {
		if (n > subCount)
			n = subCount;
		if (n <= 0)
			return 0.0;
		double s = 0.0;
		for (int i = 1; i <= n; i++)
			s += sub[(subHead - i + kSubBlocks) % kSubBlocks];
		return s / n;
	}
	void gate(double meanSquare) {
		float l = loudnessOf(meanSquare);
		if (l <= kLowest)
			return;
		int bin = static_cast<int>((l - kLowest) * 10.f);
		bin = bin < 0 ? 0 : (bin >= kBins ? kBins - 1 : bin);
		binCount[bin]++;
		binEnergy[bin] += meanSquare;
		blocks++;
		// Ungated mean of the blocks over -70, then the blocks over it - 10 LU.
		double e = 0.0;
		uint32_t n = 0;
		for (int b = 0; b < kBins; b++) {
			e += binEnergy[b];
			n += binCount[b];
		}
		float relative = loudnessOf(e / n) - 10.f;
		int from = static_cast<int>(std::ceil((relative - kLowest) * 10.f));
		from = from < 0 ? 0 : (from >= kBins ? kBins - 1 : from);
		e = 0.0;
		n = 0;
		for (int b = from; b < kBins; b++) {
			e += binEnergy[b];
			n += binCount[b];
		}
		integrated_ = n ? loudnessOf(e / n) : kNoLoudness;
	}

	float momentary() const { return momentary_; }
	float shortTerm() const { return shortTerm_; }
	float integrated() const { return integrated_; }
	float range() const { return range_; }
};

/// The approached true peak of a stereo signal (four times oversampled), in
/// dBTP from kFullScaleVolts: the most of the last 1.5 s, and the most since
/// the reset.
struct TruePeak {
	sfx::Halfband2x<8> first[2];
	sfx::Halfband2x<4> second[2];
	float held = 0.f, heldFor = 0.f, most = 0.f, sampleTime = 1.f / 48000.f;
	float last[30] = {}, lastNow = 0.f, lastFor = 0.f;  // (lot 10) the most of each of the last thirty tenths of a second (PSR)
	int lastAt = 0;

	void setSampleRate(float sr) {
		sampleTime = 1.f / sr;
		for (int c = 0; c < 2; c++) {
			first[c].reset();
			second[c].reset();
		}
		reset();
	}
	void reset() {
		held = heldFor = most = 0.f;
		std::fill(last, last + 30, 0.f);
		lastNow = lastFor = 0.f;
	}
	/// One stereo sample, in volts; the peak of the four values in between, in volts.
	float process(float left, float right) {
		float peak = 0.f;
		for (int c = 0; c < 2; c++) {
			float x = c == 0 ? left : right, a, b, a0, a1, b0, b1;
			first[c].up(x, a, b);
			second[c].up(a, a0, a1);
			second[c].up(b, b0, b1);
			peak = std::fmax(peak, std::fmax(std::fmax(std::fabs(a0), std::fabs(a1)), std::fmax(std::fabs(b0), std::fabs(b1))));
		}
		heldFor += sampleTime;
		if (peak >= held || heldFor > 1.5f) {
			held = peak;
			heldFor = 0.f;
		}
		if (peak > most)
			most = peak;
		lastNow = std::fmax(lastNow, peak);
		lastFor += sampleTime;
		if (lastFor >= 0.1f) {
			last[lastAt] = lastNow;
			lastAt = (lastAt + 1) % 30;
			lastNow = lastFor = 0.f;
		}
		return peak;
	}
	/// (lot 10) The most of the last 3 s, dBTP.
	float recentDb() const { return dbtp(std::max(lastNow, *std::max_element(last, last + 30))); }
	static float dbtp(float volts) { return volts > 1e-6f ? 20.f * std::log10(volts / kFullScaleVolts) : kNoLoudness; }
	float heldDb() const { return dbtp(held); }
	float mostDb() const { return dbtp(most); }
};

/// (lot 10) What a place that plays every piece at the same loudness does to the level of one, dB, from its integrated
/// loudness and its true peak. Read in December 2026, they change:
///   song -14   Spotify: -14 LUFS, down or up, up only as far as leaves 1 dB under full scale
///              (support.spotify.com/artists/article/loudness-normalization; it asks for -1 dBTP, -2 dBTP louder than -14);
///   clip -14   YouTube: near -14 LUFS, down only (no figure of its own published; as measured by productionadvice.co.uk
///              and masteringthemix.com);
///   song -16   Apple Music, Sound Check: near -16 LUFS, down or up (no figure of its own published; as measured by
///              meterplugs.com and production-expert.com). Up: taken as stopping at -1 dBTP too.
enum Played { PL_SONG14, PL_CLIP14, PL_SONG16 };
inline float playedAt(Played where, float lufs, float dbtp) {
	const float by = (where == PL_SONG16 ? -16.f : -14.f) - lufs;
	if (by <= 0.f)
		return by;
	return where == PL_CLIP14 ? 0.f : std::max(0.f, std::min(by, -1.f - dbtp));
}

}  // namespace ecorce
