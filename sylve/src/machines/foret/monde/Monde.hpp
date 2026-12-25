#pragma once
// FORÊT — the percussion of the world (lot 2512, 2026-12-25), by physical model. Pure C++17, no Rack,
// nothing allocated or locked: tests/moteurs/monde.cpp includes this file alone. The list is in Liste.hpp.
//
// One model for all: up to twenty partials (phasor resonators, as Acoustic.hpp and Perc.hpp), struck by
// half-sine contacts written ahead of time (a flam, a roll, two drums at once), and beside them a crack of
// noise, particles, a scraped row of teeth, a gourd that opens. A voice struck again adds to what rings.
// The partials move every 16 samples of the voice's own clock, never by the block of the host.
//
// A hit is never the last one: the level, the length of the contact, the place struck, the pitch (a few
// cents) and the times of a roll each move a little, by a dice that goes on from hit to hit. The velocity
// is a contact (short = bright), a tension (the skins start sharp), an amount of crack, not a level alone.
//
// Sources (addresses and what each proves: ref/moteurs/percussions-monde/SOURCES.md); a figure with no
// source is marked (est.):
//   [Raman]   the loaded head of the dayan: partials 1 2 3 4 5.
//   [UBC]     a GHE measured at 100, 290, 450 Hz: the bayan's 1 : 2.9 : 4.5; the dayan near 300 Hz.
//   [Chordia] GHE is the stroke whose pitch the palm moves; [Raga] by about an octave.
//   [Fletcher] the opera gongs: the large fall by up to three semitones, the small rise by up to two.
//   [Jossic]  the small one (xiaoluo): a 1:2 internal resonance.
//   [Monteil] the steel pan: partials 1:2:2:4:4 and the quadratic coupling that feeds the octave.
//   [Hansen]  the steel pan: partials tuned to octaves and twelfths, the neighbours answer.
//   [STK]     P. Cook, G. Scavone, Shakers.cpp: the resonances of the guiro (2500, 4000 Hz), of a ratchet
//             of steel (3200, 8000), of the maraca (3200), of the sleigh bells (2500 5300 6500 8300 9800).
//             Figures only, no code.
//   [Vilao]   the berimbau's gourd is a Helmholtz resonator; its string is a little inharmonic.
//   [Gourd]   the balafon: a gourd under each bar, a hole closed by a membrane that buzzes.
//   [Bessel]  the ideal round skin: the zeros of J_m and their shape at the place struck.
#include "../boites/Commun.hpp"
#include "Liste.hpp"

namespace foret {
namespace monde {

using boites::expo;
using boites::Filt;
using boites::fexp2;
using boites::kTick;
using boites::mix;
using boites::Rand;
using boites::sat01;
using boites::sine;
using boites::tanhF;

constexpr int kModes = 20;
constexpr float kKnee = 1.5f, kTop = 2.4f;  // the output bends from the first, stops at the second
inline float smooth(float x) {
	x = sat01(x);
	return x * x * (3.f - 2.f * x);
}
/// J_m(x) by its series (x under 12: the ten first partials of a skin).
inline float besselJ(int m, double x) {
	double t = 1.;
	for (int i = 1; i <= m; i++)
		t *= 0.5 * x / i;
	double s = t;
	const double q = -0.25 * x * x;
	for (int k = 1; k <= 22; k++) {
		t *= q / (k * (k + m));
		s += t;
	}
	return static_cast<float>(s);
}

struct Voice {
	int kind = TABLA;
	bool active = false;
	float vel = 1.f, sr = 48000.f, dt = 1.f / 48000.f;
	float p[10] = {};
	float pitch = 0.f, press = 0.f;
	Rand rnd;

	// The partials: what each is worth of a hit of its group (A, B, or FIXED hertz struck with A).
	enum Group { A, B, FIXED };
	int n = 0;
	float re[kModes] = {}, im[kModes] = {}, co[kModes] = {}, si[kModes] = {};
	float amp[kModes] = {}, ratio[kModes] = {}, t60[kModes] = {}, in[kModes] = {};
	int8_t grp[kModes] = {};
	float baseHz = 100.f, offset = 0.f, bHz = 100.f;  // offset: semitones of this hit (its few cents, the block chosen)
	bool keyed = false;
	float glideA = 0.f, glideB = 0.f, tauA = 0.03f, tauB = 0.03f;  // semitones, falling to nothing
	float riseB = 0.f, riseTo = 0.f, bend = 0.f, bendTo = 0.f;
	float lastA = -1.f, lastB = -1.f, lastT = -1.f;

	// The contacts, written ahead.
	struct Hit {
		int at = -1;  // samples to go, -1 = none
		float force = 0.f, len = 0.001f;
		int8_t group = A;
		bool crack = true;
	};
	static constexpr int kHits = 8;
	Hit hit[kHits];
	struct Pulse {
		int len = 0, pos = 0;
		float force = 0.f;
	} pulse[2];
	int pending = 0;

	// The crack; the noise of the particles, the teeth, the brush.
	float crackAmp = 0.f, nEnv = 0.f, nK = 0.f;
	Filt f[4];
	float grain = 0.f, grainK = 0.f, level = 0.f, levelTo = 0.f, levelK = 0.f;
	float whiteK = 1.f;
	float clock = 0.f, length = 0.f, phase = 0.f, rate = 0.f, energy = 0.f, follow = 0.f, open = 1.f, lfo = 0.f;
	float mixA = 1.f, mixB = 1.f, chance = 0.f, hand = 0.f;
	int step3 = 0, dir = 1, gone = 0;
	float couple = 0.f, buzz = 0.f, rough = 0.f;

	int tick = 0;
	float quiet = 0.f;

	/// A hit. `c`: the ten controls; `noteHz`: the note of Core's key for the voices of law 2.
	void strike(int which, float velocity, const float* c, float octaves, float noteHz, float rate_) {
		which = which < 0 || which >= kKinds ? 0 : which;
		if (which != kind || !active || rate_ != sr) {
			kind = which;
			for (int i = 0; i < kModes; i++)
				re[i] = im[i] = 0.f;
			for (Filt& x : f)
				x.clear();
			for (Pulse& x : pulse)
				x.len = 0;
			n = 0;
			grain = level = nEnv = energy = follow = clock = 0.f;
			bend = riseB = glideA = glideB = lfo = 0.f;
			open = 1.f;
		}
		sr = rate_;
		dt = 1.f / sr;
		whiteK = std::sqrt(sr / 48000.f);
		vel = sat01(velocity);
		set(c, octaves, 0.f);
		hitPitch = octaves;
		const Pitch& q = kPitch[kind];
		keyed = q.law == 2;
		baseHz = keyed ? noteHz : q.law == 1 ? q.hz : 1000.f;
		offset = 0.05f * dice();  // five cents either way at most
		for (Hit& h : hit)
			h.at = -1;
		pending = 0;
		n = 0;
		crackAmp = buzz = couple = rough = chance = levelTo = 0.f;
		riseTo = 0.f;
		mixA = mixB = 1.f;
		step3 = stepsOf(kind, 3) ? stepAt(3) : 0;
		hand = 1.f;
		clock = 0.f;
		phase = 0.f;
		gone = 0;
		tick = 0;
		quiet = 1.f;
		lastA = -1.f;
		active = true;
		start();
		for (int i = n; i < kModes; i++)
			re[i] = im[i] = 0.f;
	}
	void set(const float* c, float octaves, float pressure) {
		for (int i = 0; i < 10; i++)
			p[i] = sat01(c[i]);
		pitch = octaves;
		press = pressure;
	}
	float step() {
		if (!active)
			return 0.f;
		if (--tick <= 0) {
			tick = kTick;
			control();
			if (!active)
				return 0.f;
		}
		if (pending > 0)
			for (Hit& h : hit)
				if (h.at >= 0 && --h.at < 0)
					land(h);
		// The contacts: a half sine of unit area, whatever its length.
		float x[2] = {0.f, 0.f};
		for (int g = 0; g < 2; g++)
			if (pulse[g].pos < pulse[g].len) {
				Pulse& u = pulse[g];
				x[g] = u.force * sine(0.5f * (u.pos + 0.5f) / u.len) * (1.5707963f / u.len);
				u.pos++;
			}
		if (x[0] != 0.f || x[1] != 0.f)
			for (int i = 0; i < n; i++)
				in[i] = amp[i] * x[grp[i] == B ? 1 : 0];
		else
			for (int i = 0; i < n; i++)
				in[i] = 0.f;
		particles();
		if (couple > 0.f)
			feed();
		float y = 0.f;
		for (int i = 0; i < n; i++) {
			float r = re[i] * co[i] - im[i] * si[i] + in[i];
			float m = re[i] * si[i] + im[i] * co[i];
			re[i] = r;
			im[i] = m;
			y += m;
		}
		y = after(y);
		if (nEnv > 1e-6f) {
			f[0].run(white() * nEnv);
			y += f[0].k * f[0].bp;
			nEnv *= nK;
		}
		clock += dt;
		y *= kLevel[kind];
		const float a = std::fabs(y);
		if (a > kKnee)  // a roll that piles up, a coupling pushed to its end: never over kTop
			y = (y > 0.f ? 1.f : -1.f) * (kKnee + (kTop - kKnee) * tanhF((a - kKnee) / (kTop - kKnee)));
		quiet = a > quiet ? a : quiet * (1.f - 60.f * dt);
		return y;
	}

private:
	float white() { return whiteK * rnd.next(); }
	/// -1 .. 1, near 0 more often: a hand is never far from where it aimed.
	float dice() { return 0.5f * (rnd.next() + rnd.next()); }
	float any() { return 0.5f * (rnd.next() + 1.f); }
	int stepAt(int i) const {
		const int places = stepsOf(kind, i), s = static_cast<int>(p[i] * static_cast<float>(places));
		return s >= places ? places - 1 : s;
	}
	float tuneMul() const { return fexp2((p[0] - 0.5f) * 2.f + pitch); }  // the voices with no pitch: +-12 semitones

	int mode(int g, float r, float share, float seconds) {
		if (n >= kModes)
			return n;
		grp[n] = static_cast<int8_t>(g);
		ratio[n] = r;
		amp[n] = share;
		t60[n] = seconds;
		return n++;
	}
	/// The partials of a round skin struck at `r` (0 the middle .. 1 the rim), `share` in all; the high
	/// ones fall sooner (`tilt`). `air`: how much the air behind loads the low ones.
	void skin(int g, int count, float r, float share, float seconds, float tilt, float scale = 1.f, float air = 0.f) {
		static const int8_t order[10] = {0, 1, 2, 0, 3, 1, 4, 2, 0, 5};
		static const float zero[10] = {2.4048f, 3.8317f, 5.1356f, 5.5201f, 6.3802f, 7.0156f, 7.5883f, 8.4172f, 8.6537f, 8.7715f};
		static const float norm[10] = {0.5191f, 0.4028f, 0.3397f, 0.3403f, 0.2983f, 0.3001f, 0.2684f, 0.2713f, 0.2715f, 0.2459f};  // |J_m+1| at the zero
		r = sat01(r) * 0.94f;
		const int from = n;
		float sum = 0.f;
		for (int i = 0; i < count && n < kModes; i++) {
			const float q = zero[i] / zero[0];
			const float s = besselJ(order[i], zero[i] * r) / norm[i] / std::sqrt(q);
			mode(g, scale * q * (1.f - air * 0.16f / (q * q)) / (1.f - air * 0.16f), s, seconds * std::pow(q, -tilt));
			sum += s * s;
		}
		sum = share / std::sqrt(sum + 1e-9f);
		for (int i = from; i < n; i++)
			amp[i] *= sum;
	}
	void bars(int g, const float* r, const float* s, int count, float share, float seconds, float tilt) {
		for (int i = 0; i < count; i++)
			mode(g, r[i], share * s[i], seconds * std::pow(r[i] / r[0], -tilt));
	}
	float force() const { return 0.25f + 0.75f * vel; }
	/// A contact in `at` seconds: `strength` of this hit, `len` seconds long at a middling velocity.
	void contact(float at, float strength, float len, int g = A, bool crack = true) {
		for (Hit& h : hit)
			if (h.at < 0) {
				h.at = static_cast<int>(at * sr);
				h.force = strength * force() * (1.f + 0.07f * dice());
				h.len = len * (1.5f - 0.9f * vel) * (1.f + 0.12f * dice());
				h.group = static_cast<int8_t>(g);
				h.crack = crack;
				pending++;
				return;
			}
	}
	void crack(float amount, float hz, float q, float seconds) {
		crackAmp = amount * (0.3f + 0.7f * vel) * (1.f + 0.15f * dice());
		f[0].set(hz, q, sr);
		nK = std::exp(-dt / seconds);
	}
	void land(Hit& h) {
		h.at = -1;
		pending--;
		Pulse& u = pulse[h.group == B ? 1 : 0];
		u.len = static_cast<int>(h.len * sr);
		u.len = u.len < 1 ? 1 : u.len;
		u.pos = 0;
		u.force = h.force;
		if (h.crack)
			nEnv = nEnv > crackAmp * h.force ? nEnv : crackAmp * h.force;
	}
	/// One partial, or a hit's worth of all, thrown by a grain.
	void knock(int i, float e) { re[i] += e * amp[i]; }

#define MONDE_CORPS
#include "Frappes.hpp"
#undef MONDE_CORPS
};

}  // namespace monde
}  // namespace foret
