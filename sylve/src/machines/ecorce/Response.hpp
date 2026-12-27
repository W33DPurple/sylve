#pragma once
// (lot 9) What ECORCE does to the tone, at any frequency: the response of the
// engines themselves (the sections they run, at the rate they run them), not the
// circuits' and not a drawing: CUT and its DC blocker, the 550B, MATCH, and the
// dynamic EQ's dip as it is now. The panel draws it (facades/EcorceGraph.hpp).
// Pure C++17, no Rack header.
#include "Chain.hpp"

#include <complex>

namespace ecorce {

/// The 9067B as its engine plays it: the network with the parts the trapezoidal
/// rule was given, read where that rule lands.
inline double cutEngineDb(const cf9067::Config& c, double hz, double netRate) {
	if (!c.hp && !c.lp)
		return 0.0;
	typedef std::complex<double> Cx;
	auto warp = [&](double f) {
		const double x = cf9067::kPi * std::min(f, 0.45 * netRate) / netRate;
		return std::tan(x) / x;
	};
	const cf9067::Parts p = cf9067::partsOf(c, c.hp ? warp(cf9067::kLoHz[c.lo - 1]) : 1.0, c.lp ? warp(cf9067::kHiHz[c.hi]) : 1.0);
	const Cx s(0.0, 2.0 * netRate * std::tan(cf9067::kPi * std::min(hz, 0.49 * netRate) / netRate));
	const double Z = cf9067::kZ;
	Cx A = 1.0, B = 0.0, C = 0.0, D = 1.0;
	auto series = [&](Cx z) { B = A * z + B, D = C * z + D; };
	auto shunt = [&](Cx y) { A = A + B * y, C = C + D * y; };
	if (c.hp) {
		series(1.0 / (s * p.hpC));
		shunt(1.0 / (s * p.hpL));
		series(1.0 / (s * p.hpC));
	}
	if (c.lp) {
		series(s * p.lpL);
		shunt(s * p.lpC);
		series(s * p.lpL);
	}
	return 20.0 * std::log10(std::max(std::abs(2.0 * Z / (A * Z + B + C * Z * Z + D * Z)), 1e-9));
}

struct Response {
	double sr = 48000.0, netRate = 192000.0, eqRate = 96000.0;
	cf9067::Config cut;
	bool dc = false, eqIn = false, dyn = false, match = false;
	api550::Coefs band[api550::kBands];
	Biquad dcHp, dip, tone[kMatchBands];
	Biquad peq[kPeqBands];  // (lot 10)
	int peqPart[kPeqBands];  // -1 = off

	/// `p` what the engines were given, `dynCut` the dip of the dynamic EQ now (dB, >= 0), `moved` what each precise band does over its gain now (dB).
	void set(const EngineParams& p, float dynCut, double sampleRate, const float* moved = nullptr) {
		sr = sampleRate > 1000.0 ? sampleRate : 48000.0;
		netRate = sr * (sr < 80000.0 ? 4.0 : sr < 160000.0 ? 2.0 : 1.0);
		eqRate = api550::designRate(sr);
		cut = cf9067::configOf(p.cut.in, p.cut.select, p.cut.lo, p.cut.hi);
		dc = p.cut.in && p.cut.lo == 0;
		if (dc)
			dcHp.butterworth(Chain::kDcHz, sr, true);
		eqIn = p.eq.in;
		for (int b = 0; b < api550::kBands && eqIn; b++)
			band[b] = api550::design(api550::shapeOf(p.eq, b), std::min(static_cast<double>(api550::kFrequency[b][clampStep(p.eq.freq[b], api550::kFreqSteps - 1)]), 0.49 * eqRate),
			                         api550::kGainDb[clampStep(p.eq.gain[b], api550::kGainSteps - 1)], eqRate);
		dyn = dynCut > 0.02f;
		if (dyn)
			rbjPeak(dip, kDeqHz[clampStep(p.deqFreq, 4)], kDeqQ, -dynCut, sr);
		match = p.matchOn;
		for (int i = 0; i < kMatchBands && match; i++)
			matchSection(tone[i], i, p.match[i], sr);
		for (int k = 0; k < kPeqBands; k++) {
			const PeqBand& b = p.peq[k];
			peqPart[k] = p.peqOn && b.type != PQT_OFF ? b.part : -1;
			if (peqPart[k] >= 0)
				peqSection(peq[k], b.type, static_cast<double>(b.hz), static_cast<double>(b.gain + (moved ? moved[k] : 0.f)), static_cast<double>(b.q), eqRate);
		}
	}
	/// (lot 10) The precise bands, on the middle (`side` false) or on the sides.
	double peqDb(double hz, bool side) const {
		double db = 0.0;
		for (int k = 0; k < kPeqBands; k++)
			if (peqPart[k] == EQ_STEREO || peqPart[k] == (side ? EQ_SIDE : EQ_MID))
				db += biquadDb(peq[k], hz, eqRate);
		return db;
	}
	double cutDb(double hz) const { return cutEngineDb(cut, hz, netRate) + (dc ? biquadDb(dcHp, hz, sr) : 0.0); }
	double eqDb(double hz) const {
		double g = 1.0;
		for (int b = 0; b < api550::kBands && eqIn; b++)
			g *= api550::sectionMagnitude(band[b], hz, eqRate);
		return 20.0 * std::log10(std::max(g, 1e-9));
	}
	double matchToneDb(double hz) const {
		double db = 0.0;
		for (int i = 0; i < kMatchBands && match; i++)
			db += biquadDb(tone[i], hz, sr);
		return db;
	}
	double dipDb(double hz) const { return dyn ? biquadDb(dip, hz, sr) : 0.0; }
	/// Everything; `withEq` false: the part of the sound the 550B leaves alone (EQ M/S). `side`: what the sides get.
	double db(double hz, bool withEq = true, bool side = false) const { return cutDb(hz) + (withEq ? eqDb(hz) : 0.0) + peqDb(hz, side) + matchToneDb(hz) + dipDb(hz); }
};

}  // namespace ecorce
