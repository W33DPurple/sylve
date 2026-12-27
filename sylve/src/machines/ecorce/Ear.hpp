#pragma once
// (lot 10) GEN listens. While the LEARN of a GEN runs, what comes into ECORCE is measured: its balance (the nine bands of
// ToneBank), its highest peak over its loudness, its sides against its middle, the same in the lows. What it lacks
// is then put in the controls, where it is seen and can be undone by hand: the first four precise bands, PUSH, WIDTH,
// MONO BASS. The style keeps its own colour (the 550B, the circuits, the glue it drew): only the mix is corrected.
//
// Every correction is +-3 dB at most, nothing inside a dead zone (a mix already good hardly moves), 0.8 of what is over it.
// Pure C++17, no Rack header, nothing allocated.
#include "Peq.hpp"
#include "Styles.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>

namespace ecorce {

struct EarReading {
	float seconds = 0.f;
	float db[kMatchBands] = {};  // the nine bands
	float plr = 14.f;            // dB, the highest sample over the integrated loudness
	float side = -9.f;           // dB, the sides against the middle over 200 Hz
	float lowSide = -40.f;       // the same under 120 Hz
};

struct Ear {
	ToneBank tone;
	Loudness loud;
	Biquad split[2][2];  // [middle, sides][over 200 Hz, under 120 Hz]
	double sum[2][2] = {};
	float peak = 0.f;
	void setSampleRate(float sr) {
		tone.setSampleRate(sr);
		loud.setSampleRate(sr);
		for (auto& s : split) {
			s[0].butterworth(200.0, sr, true);
			s[1].butterworth(120.0, sr, false);
		}
		restart();
	}
	void restart() {
		tone.restart();
		loud.reset();
		for (int i = 0; i < 2; i++)
			for (int k = 0; k < 2; k++) {
				split[i][k].reset();
				sum[i][k] = 0.0;
			}
		peak = 0.f;
	}
	/// One stereo sample of what comes in, volts.
	void process(float l, float r) {
		tone.process(l, r);
		loud.process(l, r);
		peak = std::fmax(peak, std::fmax(std::fabs(l), std::fabs(r)));
		const double x[2] = {0.05 * (l + r), 0.05 * (l - r)};
		for (int i = 0; i < 2; i++)
			for (int k = 0; k < 2; k++) {
				const double y = split[i][k].process(x[i]);
				sum[i][k] += y * y;
			}
	}
	EarReading read() const {
		EarReading r;
		r.seconds = tone.seconds();
		for (int i = 0; i < kMatchBands; i++)
			r.db[i] = tone.db(i);
		if (loud.integrated() > kNoLoudness + 1.f)
			r.plr = TruePeak::dbtp(peak) - loud.integrated();
		auto ratio = [this](int k) { return static_cast<float>(10.0 * std::log10((sum[1][k] + 1e-12) / (sum[0][k] + 1e-12))); };
		r.side = ratio(0);
		r.lowSide = ratio(1);
		return r;
	}
};

/// The balance aimed at, dB, in bands an octave apart as wide as an octave each. From 100 Hz to 4 kHz: a published mean, some
/// 5 dB an octave down for a level per hertz (P. D. Pestana, Z. Ma, J. D. Reiss et al., "Spectral Characteristics of
/// Popular Commercial Recordings 1950-2010", AES 135, 2013), which is 2 dB an octave down for bands of an octave; steeper over
/// 4 kHz, and a steep end under 60 Hz, as there. How much steeper (-3, -4 dB an octave) and the figure at 45 Hz: by ear.
constexpr float kEarTone[kMatchBands] = {-3.f, 0.f, -2.f, -4.f, -6.f, -8.f, -10.f, -13.f, -17.f};
/// What the kinds of music change in it. The same paper: the lows differ most from one kind to another; how much, for the
/// styles of GEN: by ear. Nine mixes made with these machines (four raw ones, dark on top) had their median within 2 dB of the
/// table from 90 Hz to 2.8 kHz, and 5 dB over a first guess at 45 Hz: the sub was raised after them.
struct EarStyle {
	float sub, bass, air;  // dB at 45 Hz, 90 Hz, 11 kHz (half of it at 5.6 kHz)
	float side;            // the sides over the middle, dB: by ear
};
inline EarStyle earStyle(int st) {
	using namespace styles;
	switch (st) {
		case MS_DUB: case MS_DNB: case MS_HIPHOP: return {6.f, 1.5f, -1.f, -10.f};
		case MS_CLASSIC: case MS_JAZZ: case MS_SWING: return {-3.f, -3.f, -2.f, -7.f};
		case MS_AMBIENT: case MS_PSYCHILL: case MS_DOWNTEMPO: case MS_IDM: return {3.f, -1.f, 0.f, -7.f};
		case MS_FUNK: case MS_HOUSE: return {3.f, 0.f, 0.f, -9.f};
		default: return {4.f, 1.f, 0.f, -10.f};  // the kick first
	}
}
constexpr float kEarMost = 3.f;       // dB, every correction
constexpr float kEarDead = 1.5f;      // dB off the target that nobody hears as a fault: by ear
constexpr float kEarDeadSub = 3.f;    // at 45 Hz: where two good mixes differ most
constexpr float kEarNothing = 12.f;   // a band that far under its place holds nothing to bring up
constexpr float kEarPlr = 14.f;       // dB: the mix the PUSH of the styles was set for (tests/moteurs, the racks of Params.hpp)

/// What a gap `d` (target - heard) is worth of correction.
inline float earWant(float d, float dead = kEarDead) {
	const float over = std::fabs(d) - dead;
	return over <= 0.f ? 0.f : std::copysign(std::min(0.8f * over, kEarMost), d);
}
/// The gap of each band, the loudness left out: their middle one is 0 (one band far off does not move the eight others).
inline void earGaps(const EarReading& r, int style, float* gap) {
	const EarStyle s = earStyle(style);
	float sorted[kMatchBands];
	for (int i = 0; i < kMatchBands; i++) {
		const float to = kEarTone[i] + (i == 0 ? s.sub : i == 1 ? s.bass : i == 7 ? 0.5f * s.air : i == 8 ? s.air : 0.f);
		sorted[i] = gap[i] = to - r.db[i];
	}
	std::nth_element(sorted, sorted + kMatchBands / 2, sorted + kMatchBands);
	for (int i = 0; i < kMatchBands; i++)
		gap[i] -= sorted[kMatchBands / 2];
}

/// The correction of `r` for `style` into `out`; `seed`: the small part of chance (two GEN on the same mix differ). What it did
/// in `said`. True when a control moved.
inline bool earCorrect(const EarReading& r, int style, uint32_t seed, Settings& out, char* said, size_t size) {
	uint32_t d = (seed ^ 0x0EA20EA2u) * 2654435761u + 1u;
	auto chance = [&d] {  // -1..1
		d ^= d << 13, d ^= d >> 17, d ^= d << 5;
		return static_cast<float>(d >> 8) / 8388608.f - 1.f;
	};
	struct Done {
		const char* name;
		float by;
	} done[6];
	int n = 0;
	// The balance: four wide bands, their gains by least squares on the nine gaps.
	struct Band {
		int kind;
		float hz, q;
		const char* name;
	};
	static constexpr Band kBand[4] = {{PQT_LOW, 75.f, 0.7f, "sub"}, {PQT_BELL, 240.f, 0.7f, "lowmid"}, {PQT_BELL, 2600.f, 0.6f, "pres"}, {PQT_HIGH, 7500.f, 0.7f, "air"}};
	float gap[kMatchBands];
	earGaps(r, style, gap);
	double a[4][5] = {};
	bool any = false;
	for (int i = 0; i < kMatchBands; i++) {
		const float want = gap[i] > kEarNothing ? 0.f : earWant(gap[i], i == 0 ? kEarDeadSub : kEarDead);
		any = any || want != 0.f;
		double c[4];
		for (int k = 0; k < 4; k++)
			c[k] = peqAnalogDb(kBand[k].kind, kMatchHz[i], kBand[k].hz, 2.0, kBand[k].q) / 2.0;
		for (int k = 0; k < 4; k++) {
			for (int j = 0; j < 4; j++)
				a[k][j] += c[k] * c[j];
			a[k][4] += c[k] * want;
		}
	}
	for (int k = 0; k < 4; k++) {  // a little of nothing: no two bands against each other
		a[k][k] += 0.15;
		const double p = 1.0 / a[k][k];
		for (int j = k; j < 5; j++)
			a[k][j] *= p;
		for (int o = 0; o < 4; o++)
			if (o != k) {
				const double f = a[o][k];
				for (int j = k; j < 5; j++)
					a[o][j] -= f * a[k][j];
			}
	}
	for (int k = 0; k < 4; k++) {
		float g = static_cast<float>(a[k][4]);
		const float dice = chance(), tune = chance();
		if (!any || std::fabs(g) < 0.3f)
			continue;
		g = std::round(10.f * std::max(-kEarMost, std::min(kEarMost, g + 0.3f * dice))) / 10.f;
		out.v[peqParam(k, PQ_TYPE)] = static_cast<float>(kBand[k].kind);
		out.v[peqParam(k, PQ_FREQ)] = knobOfHz(kBand[k].hz) + 0.15f * tune;
		out.v[peqParam(k, PQ_GAIN)] = g;
		out.v[peqParam(k, PQ_Q)] = knobOfQ(kBand[k].q);
		out.v[P_EQ_IN] = 1.f;
		done[n++] = {kBand[k].name, g};
	}
	// The peaks: a mix that comes in squashed is pushed less, one with all its peaks more.
	const float push = earWant(r.plr - kEarPlr, 2.f);
	if (push != 0.f) {
		const float was = out.v[P_DRIVE];
		out.v[P_DRIVE] = std::max(param(P_DRIVE).min, std::min(param(P_DRIVE).max, was + push));
		if (std::fabs(out.v[P_DRIVE] - was) > 0.1f)
			done[n++] = {"push", out.v[P_DRIVE] - was};
	}
	// The sides (none at all: a mono piece, left mono).
	const float wide = r.side < -35.f ? 0.f : earWant(earStyle(style).side - r.side, 3.f);
	if (wide != 0.f) {
		const ParamDef& w = param(P_WIDTH);
		out.v[P_WIDTH] = std::max(w.min, std::min(w.max, out.v[P_WIDTH] * dbToGain(wide)));
		done[n++] = {"width", wide};
	}
	// The lows on the sides are lost in a club: put in the middle. -6 dB = nearly nothing in common, -12 dB = the most a mix
	// played on two big speakers keeps: by ear.
	const float mono = r.lowSide > -6.f ? 3.f : r.lowSide > -12.f ? 2.f : 0.f;
	const bool lows = mono > out.v[P_MONOBASS];
	if (lows)
		out.v[P_MONOBASS] = mono;
	for (int i = 0; i < n; i++)  // the largest first
		for (int k = i + 1; k < n; k++)
			if (std::fabs(done[k].by) > std::fabs(done[i].by))
				std::swap(done[i], done[k]);
	if (size)
		said[0] = 0;
	int at = lows ? std::snprintf(said, size, "lows mono ") : 0;
	for (int i = 0; i < n && i < (lows ? 1 : 2); i++)
		at += std::snprintf(said + at, size - static_cast<size_t>(at), "%s %+.1f ", done[i].name, static_cast<double>(done[i].by));
	if (at > 0)
		said[at - 1] = 0;
	else
		std::snprintf(said, size, "balanced");
	return n > 0 || lows;
}

}  // namespace ecorce
