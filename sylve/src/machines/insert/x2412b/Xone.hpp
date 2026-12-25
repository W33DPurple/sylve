#pragma once
// (lot 2412, moteurs) XONE: the filter of a DJ's table, after the voltage
// controlled filters of the Allen & Heath Xone:92. An insert, and a page of
// CLAIRIERE for the master (machines/clairiere/Console.hpp). Pure, nothing
// allocated.
//
// What the manual gives (ref/moteurs/xone/SOURCES.md):
//   * a state variable filter; HPF, BPF, LPF switches that add up: HPF + LPF is
//     a notch, the three together an all-pass (a phase shift);
//   * FREQ: the -3 dB point, swept low to high;
//   * RESONANCE from MILD (a gentle knee) through the flattest response at noon
//     to WILD;
//   * the low-pass at its lowest leaves the sub bass; the high-pass at its
//     lowest takes away only that: fully open, neither is heard;
//   * an LFO on the frequency, with its DEPTH, tapped to the tempo.
// (est.): 12 dB an octave (what a state variable filter gives), 20 Hz to 20 kHz,
// Q 0.5 .. 0.71 .. 14 (the resonance is trimmed inside the table), the way the
// resonance bends as it gets loud, the sine of the LFO.
//
// Fully open (LPF at the top, HPF at the bottom, no LFO) the sound goes through
// untouched to the bit and nothing is computed.
#include "../sons4/Kit4.hpp"

namespace ins25 {

enum XoneType { XT_LP, XT_BP, XT_HP, XT_NOTCH, XT_PHASE, XT_COUNT };
constexpr const char* kLabelsXone[XT_COUNT] = {"LPF", "BPF", "HPF", "NOTCH", "PHASE"};
constexpr int kXoneRates = 8;
constexpr const char* kLabelsXoneRate[kXoneRates] = {"1/16", "1/8", "1/4", "1/2", "1 BAR", "2 BARS", "4 BARS", "8 BARS"};
constexpr float kXoneBeats[kXoneRates] = {0.25f, 0.5f, 1.f, 2.f, 4.f, 8.f, 16.f, 32.f};

struct XoneSet {
	float freq = 1.f, reso = 0.5f, lfo = 0.f;  // 0..1
	int type = XT_LP, rate = 4;
};

struct Xone {
	static constexpr int kEvery = 16;
	float sr = 48000.f, ic1[2] = {}, ic2[2] = {}, g = 0.f, dg = 0.f, k = 1.414f, dk = 0.f, freq = -1.f, wet = 0.f, lfo = 0.f;
	float mix[3] = {}, dm[3] = {};  // LP, BP, HP
	int count = 0;
	bool busy = false;
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		reset();
	}
	void reset() {
		ic1[0] = ic1[1] = ic2[0] = ic2[1] = 0.f;
		freq = -1.f;
		wet = lfo = 0.f;
		count = 0;
		busy = false;
	}
	static float hz(float f) { return 20.f * std::exp2(9.9658f * sons4::clamp01(f)); }
	static float q(float r) {
		r = sons4::clamp01(r);
		return r < 0.5f ? 0.5f * std::exp2(r) : 0.70711f * std::exp2(8.6147f * (r - 0.5f));  // 14 at the top
	}
	/// How much of the filter is wanted: none where the table's own is not heard.
	static float wanted(const XoneSet& s) {
		if (s.lfo > 0.005f)
			return 1.f;
		if (s.type == XT_LP)
			return sons4::clamp01((1.f - s.freq) * 40.f - 0.2f);
		if (s.type == XT_HP)
			return sons4::clamp01(s.freq * 40.f - 0.2f);
		return 1.f;
	}
	bool open(const XoneSet& s) const { return !busy && wanted(s) <= 0.f; }

	void process(const XoneSet& s, float& l, float& r, double beats) {
		if (count == 0)
			control(s, beats);
		count = count + 1 >= kEvery ? 0 : count + 1;
		if (!busy)
			return;
		wet += (wetTo - wet) * wetC;
		g += dg;
		k += dk;
		for (int i = 0; i < 3; i++)
			mix[i] += dm[i];
		float* io[2] = {&l, &r};
		for (int c = 0; c < 2; c++) {
			const float x = *io[c];
			// The resonance gives way as it gets loud (volts), as a real one held by its own supply.
			const float kk = k + 0.0035f * std::min(ic1[c] * ic1[c], 400.f);
			const float a1 = 1.f / (1.f + g * (g + kk));
			const float hp = (x - (kk + g) * ic1[c] - ic2[c]) * a1;
			const float v1 = g * hp, bp = v1 + ic1[c];
			ic1[c] = bp + v1;
			const float v2 = g * bp, lp = v2 + ic2[c];
			ic2[c] = lp + v2;
			const float y = mix[0] * lp + mix[1] * k * bp + mix[2] * hp;
			*io[c] = x + wet * (y - x);
		}
	}

private:
	float wetTo = 0.f, wetC = 0.f;
	void control(const XoneSet& s, double beats) {
		wetTo = wanted(s);
		if (!busy) {
			if (wetTo <= 0.f)
				return;
			ic1[0] = ic1[1] = ic2[0] = ic2[1] = 0.f;
			freq = -1.f;
			wet = 0.f;
			busy = true;
		}
		else if (wetTo <= 0.f && wet < 1e-4f) {
			busy = false;
			return;
		}
		wetC = 1.f / (0.006f * sr);
		const float slow = std::min(1.f, kEvery / (0.012f * sr));
		const bool first = freq < 0.f;
		const float fTo = sons4::clamp01(s.freq);
		freq = first ? fTo : freq + (fTo - freq) * slow;
		lfo = first ? s.lfo : lfo + (s.lfo - lfo) * slow;
		const double beat = beats / static_cast<double>(kXoneBeats[s.rate < 0 ? 0 : (s.rate >= kXoneRates ? kXoneRates - 1 : s.rate)]);
		// The LFO goes round the place FREQ stands at, folded back inside the travel.
		const float turn = std::sin(sons4::kTwoPi * static_cast<float>(beat - std::floor(beat)));
		const float at = sons4::clamp01(freq + 0.45f * lfo * turn);
		const float gTo = std::tan(sons4::kPi * std::min(hz(at), 0.45f * sr) / sr), kTo = 1.f / q(s.reso);
		static const float kMix[XT_COUNT][3] = {{1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}, {1.f, 0.f, 1.f}, {1.f, -1.f, 1.f}};
		const float* m = kMix[s.type < 0 ? 0 : (s.type >= XT_COUNT ? XT_COUNT - 1 : s.type)];
		if (first) {
			g = gTo;
			k = kTo;
			for (int i = 0; i < 3; i++)
				mix[i] = m[i];
		}
		dg = (gTo - g) / kEvery;
		dk = (k + (kTo - k) * slow - k) / kEvery;
		for (int i = 0; i < 3; i++)
			dm[i] = (m[i] - mix[i]) * slow / kEvery;
	}
};

struct XoneFx {
	Xone e;
	XoneSet s;
	void setSampleRate(float rate) { e.setSampleRate(rate); }
	void reset() { e.reset(); }
	/// q: FREQ, RESO, TYPE, LFO, RATE.
	void process(float& l, float& r, const float* q, bool, const sons4::Ctx& c) {
		s.freq = q[0];
		s.reso = q[1];
		s.type = sons4::pos(q[2], XT_COUNT);
		s.lfo = q[3];
		s.rate = sons4::pos(q[4], kXoneRates);
		e.process(s, l, r, c.beats);
	}
};

}  // namespace ins25
