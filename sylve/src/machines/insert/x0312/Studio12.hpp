#pragma once
// (2026-12-03, lot 0312 effets) Three studio boxes as inserts, in Dynamics:
//   PULTEC  the Pulse Techniques EQP-1A: the engine of machines/studiofx
//           (ProgramEQ.hpp, the passive network solved as a circuit, its
//           amplifier), unchanged; the console of CLAIRIERE had it alone. The
//           "Pultec trick" by default: LOW BOOST and LOW ATTEN up together at
//           60 cps (the bass rises, the low mids dip under it), a little air
//           at 10 kc.
//   1176    the UREI 1176LN limiting amplifier: a fixed threshold that INPUT
//           drives into, the ratio buttons 4, 8, 12, 20 and ALL (all four in:
//           the "British mode", harder and dirtier), ATTACK 800 us .. 20 us and
//           RELEASE 1.1 s .. 50 ms with the hardware's sense (the knob up =
//           faster), the FET's even harmonics as it works.
//           Sources: UREI 1176LN manual (specifications: attack "less than
//           20 microseconds to 800 microseconds", release "50 milliseconds to
//           1100 milliseconds", ratios 4, 8, 12, 20). The curve of ALL, the
//           knee and the colour are (est.).
//   670     the Fairchild 670: a variable-mu valve compressor, its ratio
//           growing with the level (a soft knee of many dB), THRESHOLD and
//           INPUT, the six TIME CONSTANTs of its selector, LAT/VERT (mid and
//           side) beside the linked stereo.
//           Sources: Fairchild 670 manual, time constant table: 1 = 0.2 ms /
//           0.3 s, 2 = 0.2 ms / 0.8 s, 3 = 0.4 ms / 2 s, 4 = 0.4 ms / 5 s,
//           5 = 0.4 ms / 2 s (single peaks) and 10 s (many), 6 = 0.2 ms /
//           0.3 s (single), 10 s (many) and 25 s (dense). The law of the mu
//           and the valve colour are (est.).
// Volts in and out (5 V peak = a full voice). OUTPUT is a trim around unity:
// the compressors give back what INPUT pushed in (their defaults sit at the
// level of what comes in). Nothing allocated in process().
#include "../v2/Common.hpp"
#include "../../studiofx/ProgramEQ.hpp"

namespace ins12 {

using housefx::clampf;
using housefx::expMap;
using housefx::bipolar;
using housefx::pos;
using housefx::lagCoef;
using insv2::dbToGain;
constexpr float kPi = housefx::kPi;
constexpr float kTwoPi = housefx::kTwoPi;

inline float gainToDb(float g) { return 20.f * fastd::log10F(std::max(g, 1e-9f)); }  // (lot 0812E) same floats
/// Soft ceiling of an output stage: untouched under `knee` volts, then bent towards `top`.
inline float stageCeiling(float x, float knee, float top) {
	float a = std::fabs(x);
	if (a <= knee)
		return x;
	float y = knee + (top - knee) * std::tanh((a - knee) / (top - knee));
	return x < 0.f ? -y : y;
}

// --- PULTEC ---------------------------------------------------------------------------
constexpr const char* kLabelsPultecCps[4] = {"20", "30", "60", "100"};
constexpr const char* kLabelsPultecKcs[7] = {"3K", "4K", "5K", "8K", "10K", "12K", "16K"};
constexpr const char* kLabelsPultecAtten[3] = {"5K", "10K", "20K"};
struct Pultec {
	eqp1a::Engine e;
	void setSampleRate(float s) {
		e.setSampleRate(s > 1000.f ? s : 48000.f);
		reset();
	}
	void reset() { e.reset(); }
	int latency() const { return static_cast<int>(std::lround(e.latency())); }
	/// q: LOW FREQ, LOW BOOST, LOW ATTEN, HIGH FREQ, HIGH BOOST, BANDWIDTH, HIGH ATTEN, ATTEN SEL.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		eqp1a::Params p;
		p.cps = pos(q[0], eqp1a::kCpsCount);
		p.lowBoost = clampf(q[1], 0.f, 1.f);
		p.lowAtten = clampf(q[2], 0.f, 1.f);
		p.kcs = pos(q[3], eqp1a::kKcsCount);
		p.highBoost = clampf(q[4], 0.f, 1.f);
		p.bandwidth = clampf(q[5], 0.f, 1.f);
		p.highAtten = clampf(q[6], 0.f, 1.f);
		p.attenSel = pos(q[7], eqp1a::kAttenCount);
		p.in = true;
		p.power = true;
		eqp1a::Inputs in;
		in.audio[0] = l;
		in.audio[1] = mono ? l : r;
		in.second = !mono;
		eqp1a::Outputs o;
		e.process(p, in, o);
		l = o.audio[0];
		r = mono ? o.audio[0] : o.audio[1];
	}
};

// --- 1176 -----------------------------------------------------------------------------
constexpr const char* kLabels1176Ratio[5] = {"4:1", "8:1", "12:1", "20:1", "ALL"};
struct U1176 {
	static constexpr float kThreshDb = -8.f;  // re 5 V peak, where INPUT at its default starts to bite (est.)
	float sr = 48000.f, grDb = 0.f, dc[2] = {0.f, 0.f}, dcK = 0.001f;
	float inDbS = 0.f, outDbS = 0.f, smK = 0.01f, msIn = 0.f, msOut = 0.f, avgK = 0.0001f;
	bool first = true;
	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		dcK = lagCoef(1.f / (kTwoPi * 10.f), sr);
		smK = lagCoef(0.02f, sr);
		avgK = lagCoef(1.5f, sr);
		reset();
	}
	void reset() {
		grDb = 0.f;
		dc[0] = dc[1] = 0.f;
		first = true;
	}
	int latency() const { return 0; }
	/// q: INPUT, OUTPUT, ATTACK, RELEASE, RATIO.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		float inDb = -6.f + 30.f * clampf(q[0], 0.f, 1.f);      // the INPUT pot (est. its span)
		float outDb = 12.f * bipolar(clampf(q[1], 0.f, 1.f));   // a trim around unity
		if (first) {
			inDbS = inDb;
			outDbS = outDb;
			msIn = msOut = 0.f;
			first = false;
		}
		inDbS += smK * (inDb - inDbS);
		outDbS += smK * (outDb - outDbS);
		int ri = pos(q[4], 5);
		static const float kRatio[5] = {4.f, 8.f, 12.f, 20.f, 20.f};
		float ratio = kRatio[ri];
		bool all = ri == 4;
		// The knobs as on the box: up = faster.
		float atk = 800e-6f * fastd::powF(20e-6f / 800e-6f, clampf(q[2], 0.f, 1.f));
		float rel = 1.1f * fastd::powF(0.05f / 1.1f, clampf(q[3], 0.f, 1.f));
		if (all)
			rel *= 1.3f;  // (est.) ALL recovers slower, and pumps
		float g = dbToGain(inDbS);
		float xl = l * g, xr = (mono ? l : r) * g;
		float peak = std::max(std::fabs(xl), std::fabs(xr)) / 5.f;
		float lev = gainToDb(peak + 1e-6f);
		float over = lev - kThreshDb;
		// a knee of 4 dB (est.); ALL: the ratio past 20 and an extra bite on the loud parts
		float knee = all ? 8.f : 4.f, target = 0.f;
		if (over > knee * 0.5f)
			target = over * (1.f - 1.f / ratio);
		else if (over > -knee * 0.5f) {
			float t = over + knee * 0.5f;
			target = (1.f - 1.f / ratio) * t * t / (2.f * knee);
		}
		if (all)
			target *= 1.15f;
		float k = target > grDb ? 1.f - fastd::expF(-1.f / (atk * sr)) : 1.f - fastd::expF(-1.f / (rel * sr));
		grDb += k * (target - grDb);
		float gr = dbToGain(-grDb);
		// Back at the level that came in (the house's level, not the box's: est.):
		// what went in and what came out over the last 1.5 s, 90 % of the
		// difference given back, then OUTPUT. The peaks stay held.
		float ys[2] = {xl * gr, xr * gr};
		if (lev > -40.f) {
			msIn += avgK * (0.5f * (l * l + (mono ? l * l : r * r)) - msIn);
			msOut += avgK * (0.5f * (ys[0] * ys[0] + ys[1] * ys[1]) - msOut);
		}
		float make = dbToGain(outDbS) * clampf(fastd::powF((msIn + 1e-6f) / (msOut + 1e-6f), 0.45f), 0.06f, 16.f);
		float fet = (all ? 0.10f : 0.03f) * std::min(grDb / 18.f, 1.f);  // the FET's even harmonics as it works (est.)
		for (int c = 0; c < 2; c++) {
			float y = ys[c];
			y += fet * y * y * 0.2f;
			dc[c] += dcK * (y - dc[c]);
			y -= dc[c];
			ys[c] = stageCeiling(y * make, 8.f, 10.f);
		}
		l = ys[0];
		r = mono ? ys[0] : ys[1];
	}
};

// --- FAIRCHILD 670 ----------------------------------------------------------------------
constexpr const char* kLabels670Time[6] = {"1", "2", "3", "4", "5", "6"};
constexpr const char* kLabels670Mode[3] = {"LINK", "LAT/VERT", "DUAL"};
struct Fair670 {
	float sr = 48000.f;
	float env[2][2] = {{0.f, 0.f}, {0.f, 0.f}};  // [channel][fast, slow]
	float dc[2] = {0.f, 0.f}, dcK = 0.001f, inDbS = 0.f, outDbS = 0.f, thS = 0.f, smK = 0.01f, msIn = 0.f, msOut = 0.f, avgK = 0.0001f;
	bool first = true;
	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		dcK = lagCoef(1.f / (kTwoPi * 8.f), sr);
		smK = lagCoef(0.02f, sr);
		avgK = lagCoef(2.f, sr);
		reset();
	}
	void reset() {
		for (auto& e : env)
			e[0] = e[1] = 0.f;
		dc[0] = dc[1] = 0.f;
		first = true;
	}
	int latency() const { return 0; }
	/// The gain reduction (dB) of the vari-mu for `over` dB past the threshold:
	/// a knee of 10 dB, the ratio from 1.5 to about 8 as the grid is pushed (est.).
	static float mu(float over) {
		if (over <= -6.f)
			return 0.f;
		float t = over + 6.f;  // into the knee (12 dB wide)
		float ratio = std::min(1.5f + 0.15f * t, 6.f);
		return t * (1.f - 1.f / ratio) * (t < 12.f ? t / 12.f : 1.f);
	}
	/// q: INPUT, THRESHOLD, TIME, MODE, OUTPUT.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		float inDb = -6.f + 24.f * clampf(q[0], 0.f, 1.f);
		float th = -2.f - 28.f * clampf(q[1], 0.f, 1.f);  // re 5 V peak
		float outDb = 12.f * bipolar(clampf(q[4], 0.f, 1.f));
		if (first) {
			inDbS = inDb;
			outDbS = outDb;
			thS = th;
			msIn = msOut = 0.f;
			first = false;
		}
		inDbS += smK * (inDb - inDbS);
		outDbS += smK * (outDb - outDbS);
		thS += smK * (th - thS);
		int tc = pos(q[2], 6), mode = mono ? 0 : pos(q[3], 3);
		static const float kAtk[6] = {0.0002f, 0.0002f, 0.0004f, 0.0004f, 0.0004f, 0.0002f};
		static const float kRel[6] = {0.3f, 0.8f, 2.f, 5.f, 2.f, 0.3f};
		static const float kSlow[6] = {0.f, 0.f, 0.f, 0.f, 10.f, 25.f};  // the program-dependent part
		float g = dbToGain(inDbS);
		float a = l * g, b = (mono ? l : r) * g;
		if (mode == 1) {  // LAT/VERT: the sum and the difference (the lateral and vertical cut)
			float m = 0.5f * (a + b), s = 0.5f * (a - b);
			a = m;
			b = s;
		}
		float lev[2] = {std::fabs(a) / 5.f, std::fabs(b) / 5.f};
		if (mode == 0)
			lev[0] = lev[1] = std::max(lev[0], lev[1]);
		float ka = 1.f - fastd::expF(-1.f / (kAtk[tc] * sr));
		float kr = 1.f - fastd::expF(-1.f / (kRel[tc] * sr));
		float ks = kSlow[tc] > 0.f ? 1.f - fastd::expF(-1.f / (kSlow[tc] * sr)) : 0.f;
		float out[2] = {a, b}, grMax = 0.f, dryL = l, dryR = mono ? l : r;
		for (int c = 0; c < 2; c++) {
			float target = mu(gainToDb(lev[c] + 1e-6f) - thS);
			float& f = env[c][0];
			f += (target > f ? ka : kr) * (target - f);
			float& sl = env[c][1];
			if (ks > 0.f)  // many peaks charge the slow side: it holds the reduction longer
				sl += (target > sl ? ka * 0.02f : ks) * (target - sl);
			else
				sl = 0.f;
			float gr = std::max(f, 0.8f * sl);
			grMax = std::max(grMax, gr);
			out[c] *= dbToGain(-gr);
		}
		if (mode == 1) {
			float m = out[0], s = out[1];
			out[0] = m + s;
			out[1] = m - s;
		}
		// The valves: a touch of second harmonic, then the level that came in given
		// back (90 % of the difference over the last 2 s: the house's level, est.)
		// and OUTPUT.
		if (std::max(lev[0], lev[1]) > 0.01f) {
			msIn += avgK * (0.5f * (dryL * dryL + dryR * dryR) - msIn);
			msOut += avgK * (0.5f * (out[0] * out[0] + out[1] * out[1]) - msOut);
		}
		(void)grMax;
		float make = dbToGain(outDbS) * clampf(fastd::powF((msIn + 1e-6f) / (msOut + 1e-6f), 0.45f), 0.06f, 16.f);
		for (int c = 0; c < 2; c++) {
			float y = out[c];
			y += 0.012f * y * y;
			dc[c] += dcK * (y - dc[c]);
			y -= dc[c];
			out[c] = stageCeiling(y * make, 8.f, 10.f);
		}
		l = out[0];
		r = mono ? out[0] : out[1];
	}
};

}  // namespace ins12
