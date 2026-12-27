#pragma once
// (lot 6, effets) BITSEQ: a crusher whose clock plays a line. The sound is held at the notes
// of Core's scale, a step after another on the tempo: a kick answers in notes, a pad breaks
// into a melody of its own. CRUSH and BISCUIT hold at a rate that stands still, MURF steps
// through bands (tests/moteurs/x2612_voisins.cpp).
//
// The thought is the Ottobit's of Meris (ref/moteurs/bitseq/SOURCES.md): six steps that move
// a sample rate, a pitch or a filter. (est.): the notes on the scale, the drawn lines, the
// ringing at the clock's own note, the corners of the held steps rounded (PolyBLEP).
#include "Common.hpp"

namespace ins29 {
constexpr int kSeqLines = 16, kSeqSteps = 7, kSeqLens = 6;
constexpr const char* kLabelsSeqLine[kSeqLines] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16"};
constexpr const char* kLabelsSeqStep[kSeqSteps] = {"1/32", "1/16", "1/8T", "1/8", "1/8D", "1/4", "1/2"};
constexpr const char* kLabelsSeqLen[kSeqLens] = {"3", "4", "5", "6", "8", "16"};

struct BitSeqFx {
	Knobs<8> k;
	Svf sing[2];
	float sr = 48000.f, ph = 0.f, held[2] = {}, last[2] = {}, was[2] = {}, corner[2] = {}, hz = 2000.f, want = 2000.f, levels = 1.f;
	int64_t what = -1;
	int count = 0;
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		reset();
	}
	void reset() {
		k.reset();
		ph = 0.f;
		for (int e = 0; e < 2; e++) {
			sing[e].reset();
			held[e] = last[e] = was[e] = corner[e] = 0.f;
		}
		hz = 2000.f;
		what = -1;
		count = 0;
	}
	static uint32_t draw(uint32_t a, uint32_t b) {
		uint32_t h = a * 2654435761u ^ (b * 2246822519u + 0x9E3779B9u);
		h ^= h >> 15;
		h *= 3266489917u;
		return h ^ (h >> 14);
	}
	/// The degree of a step of a line: the root often, a leap now and then, the same line always.
	static int degree(int line, int step, float range) {
		const uint32_t h = draw(static_cast<uint32_t>(line) + 11u, static_cast<uint32_t>(step));
		constexpr int8_t pick[8] = {0, 0, 2, 4, 4, 1, 3, 6};
		const int oct = static_cast<int>((h >> 8) % 3u);
		return pick[h & 7u] + 7 * static_cast<int>(static_cast<float>(oct) * range + 0.5f);
	}
	/// The octave under the line, in semitones from C4.
	static int under(float v) { return 12 * static_cast<int>(std::lround(5.f * clamp01(v))) - 12; }
	/// q: LINE, STEP, LENGTH, CLOCK, RANGE, BITS, GLIDE, SING.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		k.run(q, sr);
		constexpr float steps[kSeqSteps] = {0.125f, 0.25f, 1.f / 3.f, 0.5f, 0.75f, 1.f, 2.f};
		constexpr int lens[kSeqLens] = {3, 4, 5, 6, 8, 16};
		const int64_t i = static_cast<int64_t>(std::floor(c.beats / steps[pos(q[1], kSeqSteps)] + 1e-9));
		const int n = lens[pos(q[2], kSeqLens)], step = static_cast<int>(((i % n) + n) % n);
		const int deg = degree(pos(q[0], kSeqLines), step, clamp01(q[4])), low = under(q[3]);
		const int64_t now = ((static_cast<int64_t>(c.mood) * 12 + c.root) * 256 + deg) * 256 + low;
		if (now != what) {  // another note
			what = now;
			want = std::min(0.45f * sr, 261.6256f * std::exp2(static_cast<float>(theory::degreePitch(theory::mood(c.mood), c.root, deg) + low) / 12.f));
		}
		hz += (want - hz) * std::min(1.f, 1.f / ((0.0006f + 0.12f * k[6] * k[6]) * sr));
		// The hold: its corners fall between two samples and are rounded there.
		const float in[2] = {l, r};
		ph += hz / sr;
		float out[2];
		const bool tick = ph >= 1.f;
		float t = 0.f;
		if (tick) {
			ph -= std::floor(ph);
			t = std::min(1.f, ph * sr / hz);  // how long ago, in samples
		}
		if ((count++ & 15) == 0) {
			levels = std::exp2(1.f + 11.f * k[5]) * 0.1f;
			for (int e = 0; e < 2; e++)
				sing[e].set(hz, 0.7f + 11.f * k[7], sr);
		}
		for (int e = 0; e < 2; e++) {
			out[e] = held[e] + corner[e];
			corner[e] = 0.f;
			if (tick) {
				float x = in[e] + t * (last[e] - in[e]);
				x = std::round(x * levels) / levels;
				const float jump = x - held[e];
				held[e] = x;
				// PolyBLEP: half of the corner on each side of it, one sample late.
				out[e] += jump * 0.5f * t * t;
				corner[e] = -jump * 0.5f * (1.f - t) * (1.f - t);
			}
			last[e] = in[e];
			// SING: the clock's own note rings over what it holds.
			sing[e].run(out[e]);
			const float g = k[7];
			out[e] = (1.f - 0.35f * g) * out[e] + 2.2f * g * sing[e].k * sing[e].bp;
		}
		// 1.5 dB back: as it opens, 1.0 and 0.8 dB were missing on a bass and on drums, 4.4 on a pad.
		l = sons4::knee12(1.19f * out[0]);
		r = sons4::knee12(1.19f * (mono ? out[0] : out[1]));
	}
};
}  // namespace ins29
