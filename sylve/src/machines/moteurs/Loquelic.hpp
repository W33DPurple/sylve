#pragma once
// (lot 2412, moteurs) LOQUEL: two oscillators, three ways of joining them, after
// the Loquelic Iteritas (Noise Engineering). Written from the manual, whose text
// and equations describe each algorithm (ref/moteurs/loquelic/SOURCES.md); the
// manual prints the synthesis code "for reference" without a licence: its order of
// operations is what is documented here, none of it is copied.
//
// Documented:
//   VO  a carrier (oscillator A) under an exponential that oscillator B throws
//       again each period; DAMP its decay against that period; MOD the phase of A
//       by the exponential; folder before the multiplication, soft clip after;
//   SS  (sin(A) - a sin(A - B)) / (1 + a^2 - 2a cos(B)), DAMP = a, a small number
//       added to the divisor, soft clip, then the folder; MOD the phase of A by B;
//   PM  each oscillator bends the other's phase (MOD), DAMP leads from A to B
//       through their product, then the folder;
//   MORPH sine, triangle, saw, for all oscillators; SYNC none, B by A, A by B.
// (est.): every range and curve, the exponential's attack (2 % of a period), the
// folder's shape (a triangle), the levels. Not kept: the module's irregular sample
// rate (it turns the aliasing into harmonics); here four times the rate and a filter.
// Which is the note: B is played, PITCH A is A's distance to it: the exponential of
// VO and the spacing of SS's partials stay on the note whatever A does.
#include "Outils.hpp"

namespace moteurs {
namespace loquelic {

enum Algo { VO, SS, PM, kAlgos };
constexpr const char* kAlgoSteps = "VO|SS|PM";
constexpr const char* kSyncSteps = "FREE|A|B";

/// sine (0), triangle (0.5), saw (1), all rising through nought at phase 0.
inline float wave(float p, float morph) {
	p = wrap01(p);
	const float tri = 4.f * std::fabs(wrap01(p + 0.75f) - 0.5f) - 1.f;
	return morph < 0.5f ? mixf(sin1(p), tri, 2.f * morph) : mixf(tri, 2.f * wrap01(p + 0.5f) - 1.f, 2.f * morph - 1.f);
}
/// A triangle folder: straight up to 1, then back and forth.
inline float fold(float x) { return 4.f * std::fabs(wrap01(x * 0.25f + 0.75f) - 0.5f) - 1.f; }

constexpr float kOutGain[kAlgos] = {1.9f, 1.45f, 1.15f};

struct Source {
	float isr = 1.f / 48000.f;
	Duck duck;
	DcBlock dc;
	Down4 dn;
	float a = 0.f, b = 0.f, oa = 0.f, ob = 0.f;
	float sm[5] = {};
	bool fresh = true;
	float k = 0.01f;
	int left = 0;
	float decay = 1.f, decay2 = -1.44269504f, foldG = 1.f, ratio = 1.f, tail = 1.f, lift = 1.f;
	void setSampleRate(float s) {
		isr = 1.f / s;
		k = 1.f - std::exp(-1.f / (0.002f * s));
		duck.setSampleRate(s);
		dc.setSampleRate(s);
		reset();
	}
	void reset() {
		a = b = oa = ob = 0.f;
		dn.reset();
		dc.reset();
		fresh = true;
		left = 0;
	}
	void start(bool sync) {
		if (sync)
			a = b = 0.f;
	}
	/// One sample, about +-4 V. `pitchA` in semitones from the note, `sync` 0..2.
	float process(float hz, int algo, float damp, float morph, float mod, float foldAmt, float pitchA, int sync) {
		if (duck.tick(algo))
			oa = ob = 0.f;
		const float want[5] = {clampf(damp, 0.f, 1.f), clampf(morph, 0.f, 1.f), clampf(mod, 0.f, 1.f), clampf(foldAmt, 0.f, 1.f), pitchA};
		for (int i = 0; i < 5; i++)
			sm[i] = fresh ? want[i] : sm[i] + k * (want[i] - sm[i]);
		fresh = false;
		if (left-- <= 0) {
			left = 7;
			decay = 1.f / (0.03f * pow2(sm[0] * 6.f));  // the exponential's rate, in periods of B
			decay2 = -1.44269504f * decay;
			foldG = pow2(3.f * sm[3]);
			lift = clampf(pow2(2.5f * (0.6f - sm[0])), 0.7f, 3.f);  // (est.) VO's short burst is lifted
			ratio = pow2(sm[4] / 12.f);
		}
		const float fb = std::min(hz * isr, 0.25f) * 0.25f, fa = std::min(hz * ratio * isr, 0.45f) * 0.25f;
		const float m = sm[1], md = sm[2] * sm[2] * 1.5f;
		// VO's exponential, by a factor a step; taken afresh with every output sample
		const float fall = duck.now == VO ? pow2(fb * decay2) : 1.f;
		if (duck.now == VO)
			tail = pow2(b * decay2);
		for (int i = 0; i < 4; i++) {
			tail *= fall;
			a += fa;
			b += fb;
			const bool wa = a >= 1.f, wb = b >= 1.f;
			if (wa)
				a -= 1.f;
			if (wb)
				b -= 1.f;
			if (wb)
				tail = std::max(0.f, 1.f - b * decay);
			if (sync == 1 && wa) {
				b = a * fb / fa;
				tail = std::max(0.f, 1.f - b * decay);
			}
			else if (sync == 2 && wb)
				a = b * fa / fb;
			float y;
			switch (duck.now) {
				case VO: {
					const float e = std::min(1.f, b * 50.f) * tail;
					y = softClip(1.5f * e * fold(wave(a + md * (e - 0.5f), m) * foldG));
					break;
				}
				case SS: {
					const float aa = 0.96f * sm[0], c = wave(b + 0.25f, m);
					const float n = wave(a + 0.5f * md * c, m) - aa * wave(a - b, m);
					y = fold(softClip(n / (1.0078125f + aa * aa - 2.f * aa * c) * 0.5f * (1.f - 0.25f * m)) * foldG);
					break;
				}
				default: {
					const float x = wave(a + md * ob, m), z = wave(b + md * oa, m);
					oa = 0.5f * (oa + x);  // half a sample of rest: the module's own squeal is left out
					ob = 0.5f * (ob + z);
					const float p = x * z, d = sm[0];
					y = fold((d < 0.5f ? mixf(x, p, 2.f * d) : mixf(p, z, 2.f * d - 1.f)) * foldG);
					break;
				}
			}
			dn.push(y);
		}
		return dc.process(dn.out() * kOutGain[duck.now] * (duck.now == VO ? lift : 1.f)) * 4.f * duck.g;
	}
};

}  // namespace loquelic
}  // namespace moteurs
