#pragma once
// RACINE and SPORE (2026-12-24, lot 2412 moteurs): OSCAR, the OSCar of the Oxford
// Synthesiser Company (1983): two digital oscillators whose wave is DRAWN BY ITS
// HARMONICS (1 to 24), two two-pole analogue filters one after the other whose
// cutoffs part, an overdrive that bends them. A whole voice: its filter is its own.
// Pure C++17; the waves are worked out once (warm(), on the UI thread).
//
// Source [S] (ref/moteurs/oscar/SOURCES.md): Sound On Sound, "OSC OSCar", the
// review. What it gives and is kept here:
//   - triangle, sawtooth, square, variable pulse; harmonics 1 to 24 added by hand;
//   - a PWM of its own, no LFO spent, each oscillator's speed a little different;
//   - two two-pole filters in series, low-pass, high-pass, or band-pass (one high-,
//     one low-pass); Separation parts their two cutoffs;
//   - the last third of the volume overdrives the filter, no louder;
//   - duophonic: the oscillators split over two notes, one filter, one envelope.
// The machines that play it hold one note at a time: the second note is an
// interval (Duo), held with the first; the one filter and the one envelope over
// both are the OSCar's.
// (est.): the eight drawn waves (ours: no factory wave is copied), the PWM's two
// speeds, the resonance and the octaves of the separation.
#include "../../core/MoteurParts.hpp"

namespace racine {

namespace oscar {
constexpr int kWaves = 12, kHarmonics = 24, kSize = 1024, kLevels = 9;
constexpr int kTop[kLevels] = {24, 18, 13, 9, 6, 4, 3, 2, 1};  // the harmonics each copy keeps: none folds
struct Tables {
	float w[kWaves][kLevels][kSize + 1];
	Tables() {
		static constexpr double kPi = 3.14159265358979323846;
		double amp[kWaves][kHarmonics + 1] = {};
		for (int h = 1; h <= kHarmonics; h++) {
			const double sgn = (h / 2) % 2 ? -1.0 : 1.0;
			if (h & 1)
				amp[0][h] = sgn / (h * h);                       // TRI
			if (h & 1)
				amp[1][h] = 1.0 / h;                             // SQUARE
			amp[2][h] = 1.0 / h;                                 // SAW
			amp[3][h] = std::sin(kPi * h * 0.2) / h;             // PULSE 20 %
		}
		// eight drawings (est.), a few keys pressed a few times each
		static constexpr struct {
			int h;
			float a;
		} kDraw[8][8] = {
		    {{1, 1.f}, {2, 0.8f}, {4, 0.6f}, {8, 0.5f}, {16, 0.35f}, {0, 0.f}},                          // octaves
		    {{1, 1.f}, {3, 0.7f}, {6, 0.6f}, {9, 0.4f}, {12, 0.3f}, {0, 0.f}},                           // twelfths, an organ
		    {{1, 0.8f}, {5, 0.7f}, {6, 0.9f}, {7, 0.7f}, {8, 0.3f}, {0, 0.f}},                           // a vowel low
		    {{1, 0.8f}, {2, 0.4f}, {10, 0.5f}, {11, 0.7f}, {12, 0.7f}, {13, 0.5f}, {0, 0.f}},            // a vowel high
		    {{1, 1.f}, {4, 0.5f}, {7, 0.6f}, {11, 0.5f}, {16, 0.4f}, {22, 0.3f}, {0, 0.f}},              // a bell
		    {{1, 0.7f}, {2, 0.7f}, {3, 0.7f}, {5, 0.7f}, {7, 0.6f}, {11, 0.6f}, {13, 0.5f}, {17, 0.5f}}, // the primes, rough
		    {{1, 1.f}, {2, 0.9f}, {3, 0.3f}, {18, 0.35f}, {20, 0.4f}, {22, 0.35f}, {24, 0.3f}, {0, 0.f}},// a bass and its hiss
		    {{1, 0.5f}, {9, 0.6f}, {10, 0.5f}, {15, 0.6f}, {16, 0.6f}, {21, 0.5f}, {23, 0.5f}, {24, 0.5f}}, // glass
		};
		for (int d = 0; d < 8; d++)
			for (int k = 0; k < 8 && kDraw[d][k].h; k++)
				amp[4 + d][kDraw[d][k].h] = kDraw[d][k].a;
		static double sine[kSize];
		for (int i = 0; i < kSize; i++)
			sine[i] = std::sin(2.0 * kPi * i / kSize);
		for (int n = 0; n < kWaves; n++) {
			double e = 0.0;
			for (int h = 1; h <= kHarmonics; h++)
				e += 0.5 * amp[n][h] * amp[n][h];
			const double g = 0.55 / std::sqrt(e);  // the same RMS for all
			for (int l = 0; l < kLevels; l++) {
				for (int i = 0; i < kSize; i++) {
					double v = 0.0;
					for (int h = 1; h <= kTop[l]; h++)
						if (amp[n][h] != 0.0)
							v += amp[n][h] * sine[(static_cast<int64_t>(i) * h) % kSize];
					w[n][l][i] = static_cast<float>(g * v);
				}
				w[n][l][kSize] = w[n][l][0];
			}
		}
	}
	static const Tables& get() {
		static const Tables t;
		return t;
	}
};
/// The tables, built now (the UI thread).
inline void warm() { Tables::get(); }
}  // namespace oscar

struct OscarSource {
	float t1 = 0.f, t2 = 0.f, m1 = 0.f, m2 = 0.f, sr = 48000.f;
	core::mot::Dc dc;
	void setSampleRate(float rate) {
		sr = rate;
		dc.setSampleRate(rate);
	}
	void reset() {
		t1 = t2 = m1 = m2 = 0.f;
		dc.reset();
	}
	void start(bool fixed) {
		if (fixed)
			t1 = t2 = m1 = m2 = 0.f;
	}
	static float read(const float* a, float t) {
		t -= std::floor(t);
		const float x = t * oscar::kSize;
		int i = static_cast<int>(x);
		i = i >= oscar::kSize ? oscar::kSize - 1 : i;
		return a[i] + (x - static_cast<float>(i)) * (a[i + 1] - a[i]);
	}
	static float triangle(float t) { return t < 0.5f ? 4.f * t - 1.f : 3.f - 4.f * t; }
	float osc(const oscar::Tables& T, float& t, float inc, float wave, float pwm, float lfo) const {
		inc = core::mot::clamp(inc, 0.f, 0.45f);
		t += inc;
		t -= std::floor(t);
		int l = 0;
		while (l < oscar::kLevels - 1 && inc * oscar::kTop[l] > 0.46f)
			l++;
		const float p = core::mot::clamp(wave, 0.f, 1.f) * (oscar::kWaves - 1);
		int a = static_cast<int>(p);
		a = a > oscar::kWaves - 2 ? oscar::kWaves - 2 : a;
		const float f = p - static_cast<float>(a);
		const float *A = T.w[a][l], *B = T.w[a + 1][l];
		auto at = [&](float u) {
			const float x = read(A, u);
			return f > 0.001f ? x + f * (read(B, u) - x) : x;
		};
		float y = at(t);
		if (pwm > 0.001f)  // a wave less itself, slid: on the saw, the pulse whose width moves
			y = (y - pwm * at(t + 0.5f + 0.42f * lfo)) / (1.f + 0.35f * pwm);
		return y;
	}
	/// Volts. `wave` 0..1 over the twelve, `osc2` its level, `duo` semitones, `detune` 0..1 = 0 to 30 cents.
	float process(float hz, float wave, float osc2, float duo, float detune, float pwm) {
		const oscar::Tables& T = oscar::Tables::get();
		m1 += 0.61f / sr;  // (est.) two speeds a little apart
		m1 -= std::floor(m1);
		m2 += 0.74f / sr;
		m2 -= std::floor(m2);
		const float a = osc(T, t1, hz / sr, wave, pwm, triangle(m1));
		if (osc2 <= 0.001f)
			return dc.process(5.5f * a);
		const float b = osc(T, t2, hz * core::mot::exp2((duo + 0.3f * detune) / 12.f) / sr, wave, pwm, triangle(m2));
		return dc.process(5.5f * (a + osc2 * b) / (1.f + 0.35f * osc2));
	}
};

struct OscarFilter {
	core::mot::Svf a, b;
	float sr = 48000.f, hpA = 0.f, hpB = 0.f, glide = 0.005f;
	bool primed = false;
	void setSampleRate(float rate) {
		sr = rate;
		glide = 1.f - std::exp(-1.f / (0.004f * rate));
	}
	void reset() {
		a.reset();
		b.reset();
		primed = false;
	}
	/// `mode` LP BP HP, `sep` 0..1 = 0 to 4 octaves between the two cutoffs (est.), `over` 0..1.
	float process(float x, float hz, float reso, int mode, float sep, float over) {
		const float gl = primed ? glide : 1.f;
		primed = true;
		hpA += gl * ((mode >= 1 ? 1.f : 0.f) - hpA);  // the first a high-pass in BP and HP
		hpB += gl * ((mode >= 2 ? 1.f : 0.f) - hpB);
		const float half = core::mot::exp2(2.f * sep);
		const float k = 1.42f - 1.32f * core::mot::clamp(reso, 0.f, 1.f);
		const float pre = 1.f + 7.f * over * over, head = 10.f - 4.f * over;
		const float in = over > 0.001f ? head * core::mot::sat(pre * x / head) : x;
		a.step(in, core::mot::warp(hz / half, sr), k);
		a.bound(12.f);
		const float m = a.lp + hpA * (a.hp - a.lp);
		b.step(over > 0.001f ? head * core::mot::sat(m / head) : m, core::mot::warp(hz * half, sr), k);
		b.bound(12.f);
		const float y = b.lp + hpB * (b.hp - b.lp);
		if (!std::isfinite(y)) {
			reset();
			return 0.f;
		}
		return y / (1.f + 0.7f * over);
	}
};

}  // namespace racine
