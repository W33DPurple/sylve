#pragma once
// (lot 2512b, effets) RES EQ: an equalizer that sings, after the Serge Resonant
// Equalizer. EQ, API 550B and PULTEC correct; here a band pushed past three
// quarters rings as a wooden box does, and the bands stand a major seventh apart,
// so no key is favoured. FEED sends the whole round again: over the middle it
// sharpens what already rings, under it hollows.
//
// Two builders' pages (ref/moteurs/serge-reseq/SOURCES.md): 29, 61, 115, 218, 411,
// 777 Hz, 1.5, 2.8, 5.2, 11 kHz; flat with the knobs in the middle; +/-12 dB from
// 9 to 3 o'clock; resonant past it, more rejection under it; a feedback with a
// phase switch on a later version. (est.): the widths, how far it rings. Eight
// encoders: the two lowest bands share one, the three highest too.
#include "../x2412b/Parts.hpp"

namespace ins27 {

struct ResEqFx {
	static constexpr int kB = 10, kEvery = 16;
	static constexpr float kHz[kB] = {29.f, 61.f, 115.f, 218.f, 411.f, 777.f, 1500.f, 2800.f, 5200.f, 11000.f};
	static constexpr int kOf[kB] = {0, 0, 1, 2, 3, 4, 5, 6, 6, 6};
	sons4::Biquad f[2][kB];
	float at[7] = {}, sr = 48000.f, back[2] = {}, hp[2] = {}, feed = 0.f, most = 1.f, trim = 1.f, trimTo = 1.f, lag = 0.f;
	int count = 0;
	bool first = true;
	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		lag = 1.f - std::exp(-static_cast<float>(kEvery) / (0.012f * sr));
		reset();
	}
	void reset() {
		for (auto& side : f)
			for (sons4::Biquad& b : side)
				b.reset();
		back[0] = back[1] = hp[0] = hp[1] = feed = 0.f;
		count = 0;
		first = true;
	}
	static int latency() { return 0; }
	/// -1..1 -> dB: +/-12 at the half, then +24 ringing, or -36.
	static float db(float b) {
		const float a = std::fabs(b), x = a <= 0.5f ? 24.f * a : (b > 0.f ? 12.f + 24.f * (a - 0.5f) : 12.f + 48.f * (a - 0.5f));
		return b < 0.f ? -x : x;
	}
	static float width(float b) { return b <= 0.5f ? 1.1f : 1.1f * std::exp2(7.f * (b - 0.5f)); }  // to Q 12
	/// The size of band `b`'s response at `hz`, squared.
	float size2(int b, float hz) const {
		const float w = 6.2831853f * hz / sr, c = std::cos(w), s = std::sin(w), c2 = 2.f * c * c - 1.f, s2 = 2.f * s * c;
		const sons4::Biquad& x = f[0][b];
		const float nr = x.b0 + x.b1 * c + x.b2 * c2, ni = x.b1 * s + x.b2 * s2, dr = 1.f + x.a1 * c + x.a2 * c2, di = x.a1 * s + x.a2 * s2;
		return (nr * nr + ni * ni) / (dr * dr + di * di);
	}
	/// q: LOW, 115, 218, 411, 777, 1.5K, HIGH, FEED.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		if ((count++ & (kEvery - 1)) == 0) {
			bool moved = first;
			for (int k = 0; k < 7; k++) {
				const float to = sons4::bip(q[k]), d = to - at[k];
				if (first || std::fabs(d) > 1e-4f) {
					at[k] = first || std::fabs(d) < 1e-3f ? to : at[k] + lag * d;
					moved = true;
				}
			}
			if (moved) {
				for (int b = 0; b < kB; b++) {
					if (kHz[b] > 0.42f * sr)
						continue;
					const float v = at[kOf[b]];
					f[0][b].setGain(sons4::Biquad::PEAK, kHz[b], width(v), db(v), sr);
					const float z1 = f[1][b].z1, z2 = f[1][b].z2;
					f[1][b] = f[0][b];
					f[1][b].z1 = z1;
					f[1][b].z2 = z2;
				}
				// What the loudest place gives (the feedback's measure), and the mean
				// over the bands (the level's).
				float top = 0.f, sum = 0.f;
				for (int b = 0; b < kB; b++) {
					float s2 = 1.f;
					for (int j = 0; j < kB; j++)
						s2 *= size2(j, std::min(kHz[b], 0.42f * sr));
					top = std::max(top, s2);
					sum += std::min(s2, 16.f);
				}
				most = std::sqrt(std::max(top, 1.f));
				trimTo = 1.f / std::sqrt(std::max(0.25f, sum / static_cast<float>(kB)));
				if (first)
					trim = trimTo;
			}
			first = false;
		}
		trim += (trimTo - trim) * (30.f / sr);
		const float want = sons4::bip(q[7]);
		feed += ((want < 0.f ? 0.85f : 0.93f) * want - feed) * (50.f / sr);
		const float fb = feed / most;
		float* io[2] = {&l, &r};
		for (int c = 0; c < 2; c++) {
			if (c && mono) {
				r = l;
				break;
			}
			float x = *io[c] + 5.f * ins24::holdLoop(0.2f * fb * back[c]);
			for (int b = 0; b < kB; b++)
				x = f[c][b].process(x);
			hp[c] += (6.2831853f * 10.f / sr) * (x - hp[c]);
			back[c] = x - hp[c] + 1e-18f;
			*io[c] = trim * back[c];
		}
	}
};

}  // namespace ins27
