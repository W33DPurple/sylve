#pragma once
// (2026-11-19, FIX5, agent core) FUZZ: the fuzz pedals the inserts did not
// have (RAT was the only hard distortion). Four models:
//   MUFF    two clipping stages in a row and the Big Muff's tone (a low pass
//           and a high pass blended: TONE scoops the mids at noon), sustain
//           without end: stoner, shoegaze, the bass of dubstep;
//   FACE    one stage, biased (the germanium Fuzz Face): asymmetric, even
//           harmonics, it cleans up when less comes in; TONE a low pass;
//   OCTAVE  the octave up (the Octavia: a full-wave rectifier before the
//           fuzz), ring-like on single notes; TONE a low pass;
//   GATED   MUFF with a starved supply: under the BIAS threshold the sound
//           sputters and stops (the "dying battery" velcro fuzz).
// FUZZ: the gain (+6 .. +50 dB); BIAS: the starving of the supply (all models;
// GATED starts starved); LEVEL: -18 .. +6 dB. The clipping curves are
// antialiased by their antiderivative (ADAA, first order: no oversampling, no
// latency); a DC blocker at the end. Free of <rack.hpp>; nothing allocates in
// process().
// (corr console, A4, 14/12) The octave, the gate and the two curves run at twice
// the rate (the house's half-band, core/Halfband.hpp) on top of their ADAA: what
// folds back of a 2489 Hz sine at 5 V, -35 dB before (finale_effets alias).
#include "../sons4/Kit4.hpp"
#include "../house/Os4.hpp"  // (corr console, A4)
#include "../../../core/FastMath.hpp"

namespace fix5 {

using sons4::Biquad;
using sons4::clamp01;
using sons4::clampf;
using sons4::dbToGain;
using sons4::pos;

enum FuzzKnob { FZ_MODEL, FZ_FUZZ, FZ_TONE, FZ_BIAS, FZ_LEVEL, kFuzzKnobs };
enum FuzzModel { FZ_MUFF, FZ_FACE, FZ_OCTAVE, FZ_GATED, kFuzzModels };
constexpr const char* kLabelsFuzzModel[kFuzzModels] = {"MUFF", "FACE", "OCTAVE", "GATED"};

/// tanh(x + b) - tanh(b) through its antiderivative (ADAA 1): the mean of the
/// curve between two samples, so what folds back above Nyquist is much lower.
struct AdaaTanh {
	float x1 = 0.f, b = 0.f;
	static float F(float x, float b) {
		float u = x + b;
		float a = std::fabs(u);
		// log(cosh(u)) without overflow: |u| + log(1 + e^-2|u|) - log 2
		float lc = a + std::log1p(std::exp(-2.f * a)) - 0.69314718f;
		return lc - std::tanh(b) * x;
	}
	void reset() {
		x1 = 0.f;
		fresh = false;
	}
	float bFor = 0.f, tb = 0.f, f1 = 0.f;  // (corr console, A4) tanh(b) and F at x1 kept: one F, no tanh a sample
	bool fresh = false;
	float process(float x) {
		if (b != bFor || !fresh) {
			bFor = b;
			tb = std::tanh(b);
			f1 = F(x1, b);
			fresh = true;
		}
		float d = x - x1, y, fx = F(x, b);
		if (std::fabs(d) < 1e-4f)
			y = std::tanh(0.5f * (x + x1) + b) - tb;
		else
			y = (fx - f1) / d;
		x1 = x;
		f1 = fx;
		return y;
	}
};

struct Fuzz {
	static constexpr float kTanhFace = 0.33637554f, kTanhMuff = 0.04995837f;  // tanh(0.35), tanh(0.05)
	float sr = 48000.f;
	struct Side {
		Biquad inHp, octHp, mid, lo, hi, post;
		AdaaTanh s1, s2;
		housefx::Os4 os;  // (corr console, A4)
		float dcX = 0.f, dcY = 0.f, gate = 1.f;
		void reset() {
			os.reset();
			inHp.reset();
			octHp.reset();
			mid.reset();
			lo.reset();
			hi.reset();
			post.reset();
			s1.reset();
			s2.reset();
			dcX = dcY = 0.f;
			gate = 1.f;
		}
	} side[2];
	int modelFor = -1;
	float toneFor = -1.f, dcCoef = 0.999f, gateCoef = 0.01f;

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		dcCoef = 1.f - 2.f * sons4::kPi * 15.f / sr;
		gateCoef = sons4::lag(0.004f, 4.f * sr);  // (corr console, A4) at four times the rate
		modelFor = -1;
		reset();
	}
	void reset() {
		side[0].reset();
		side[1].reset();
	}
	void tone(int model, float t) {
		if (model == modelFor && t == toneFor)
			return;
		modelFor = model;
		toneFor = t;
		for (Side& s : side) {
			s.inHp.set(Biquad::HP, model == FZ_FACE ? 60.f : 110.f, 0.7f, sr);
			s.octHp.set(Biquad::HP, 90.f, 0.7f, 4.f * sr);  // the rectifier's DC out, before the gain (at 4x)
			s.mid.setGain(Biquad::PEAK, 900.f, 0.8f, model == FZ_FACE ? 3.f : 0.f, sr);
			s.lo.set(Biquad::LP, 700.f, 0.6f, sr);         // the Muff's tone: low side
			s.hi.set(Biquad::HP, 1100.f, 0.6f, sr);        // and high side
			bool muff = model == FZ_MUFF || model == FZ_GATED;  // its tone is the blend: a fixed top
			s.post.set(Biquad::LP, muff ? 6500.f : sons4::expMap(t, 1500.f, 9000.f), 0.7f, sr);
		}
	}
	float one(Side& s, float x, int model, float gain, float bias, float t) {
		x = s.inHp.process(x) * 0.2f;  // 5 V -> 1
		float u[4];
		s.os.up(x, u);
		for (float& v : u)
			v = curves(s, v, model, gain, bias);
		float y = s.os.down(u);
		if (model == FZ_FACE) {
			y = s.mid.process(y);
			y = s.post.process(y);
		}
		else if (model == FZ_OCTAVE)
			y = s.post.process(y);
		else {
			// the Big Muff tone: LP <-> HP, the mids scooped at noon
			float l = s.lo.process(y), h = s.hi.process(y);
			y = 2.6f * ((1.f - t) * l + t * h);  // (the scoop costs 5 dB: brought back to FACE's level)
			y = s.post.process(y);
		}
		// DC out
		float o = y - s.dcX + dcCoef * s.dcY;
		s.dcX = y;
		s.dcY = o;
		return o;
	}
	/// (corr console, A4) What bends, at twice the rate: the octave, the gate, the curves.
	float curves(Side& s, float x, int model, float gain, float bias) {
		if (model == FZ_OCTAVE)
			x = s.octHp.process(1.6f * std::fabs(x) - 0.5f * x);  // the octave up, some of the note kept
		// BIAS: the starved supply; under its threshold the stage gives nothing.
		float thr = (model == FZ_GATED ? 0.05f + 0.25f * bias : 0.15f * bias) * (1.f / std::max(gain, 1.f)) * 8.f;
		float a = std::fabs(x);
		float want = thr > 0.f ? clamp01((a - thr) / (thr + 1e-4f)) : 1.f;
		s.gate += gateCoef * (want - s.gate);
		x *= s.gate;
		// (at four times the rate: the last curve, the hard one, through its
		// antiderivative; the first one, softer, as it is)
		if (model == FZ_FACE) {
			s.s1.b = 0.35f;
			return s.s1.process(x * gain);
		}
		s.s2.b = 0.05f;
		float g = std::sqrt(gain);
		float y = core::fast::tanh(x * g * 1.5f);
		return s.s2.process(y * g);
	}
	void process(float& l, float& r, const float* q, bool mono) {
		int model = pos(q[FZ_MODEL], kFuzzModels);
		float t = clamp01(q[FZ_TONE]);
		tone(model, t);
		float gain = dbToGain(6.f + 44.f * clamp01(q[FZ_FUZZ]));
		float bias = clamp01(q[FZ_BIAS]);
		float out = 1.7f * dbToGain(-18.f + 24.f * clamp01(q[FZ_LEVEL]));  // 1 -> 1.7 V at 0 dB (a fuzz is dense: its loudness, not its peaks)
		float yl = one(side[0], l, model, gain, bias, t) * out;
		float yr = mono ? yl : one(side[1], r, model, gain, bias, t) * out;
		l = sons4::knee12(yl);
		r = sons4::knee12(yr);
	}
};

}  // namespace fix5
