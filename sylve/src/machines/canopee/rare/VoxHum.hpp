#pragma once
// (2026-12-25, moteurs 5) VOX HUM: the Moog Polymoog (1975) and its best known preset, the Vox
// Humana of the 280a keyboard. Documented (ref/moteurs/polymoog/SOURCES.md): every note sounds
// at once from divided oscillators (a saw, a pulse), each with its articulator; after the sum of
// the notes a RESONATOR of three bands (60 to 300, 300 to 1500, 1500 to 7500 Hz), each with its
// frequency and its emphasis; Vox Humana = two layers that shake apart from each other. Est.: the
// two vibratos (5.1 and 6.3 Hz), the pulse's slow width, the three places of the resonators for
// the voice (230, 820, 2700 Hz), what is left of the straight sound.
#include "Common.hpp"

namespace rare {

struct VoxHum {
	enum { LAYERS, WIDTH, WAVER, LOW, MID, HIGH, SHIFT };
	float ph[2] = {}, inc[2] = {0.005f, 0.005f}, w = 0.5f, gSaw = 0.7f, gPul = 0.7f;
	bool hi = true;
	core::mot::Edge edge;
	void reset() {
		ph[0] = 0.f, ph[1] = 0.29f;
		hi = true;
		edge.reset();
	}
	void slow(const In& in) {
		// the shakes belong to the keyboard, not to the note: every note leans together
		const float d = 0.42f * in.q[WAVER] * in.q[WAVER];
		const float a = d * sine(5.125f * in.t), b = -1.15f * d * sine(6.3125f * in.t + 0.2f);
		inc[0] = clamp(in.inc * core::mot::exp2((a + 0.012f) / 12.f), 0.f, 0.4f);
		inc[1] = clamp(in.inc * core::mot::exp2((b - 0.012f) / 12.f), 0.f, 0.4f);
		w = clamp(0.5f + 0.42f * in.q[WIDTH] * (0.55f + 0.45f * sine(0.40625f * in.t)) + 0.2f * in.lfo, 0.05f, 0.95f);
		gSaw = std::sqrt(1.f - clamp01(in.q[LAYERS]));
		gPul = std::sqrt(clamp01(in.q[LAYERS]));
	}
	float next() {
		for (int i = 0; i < 2; i++)
			ph[i] += inc[i];
		if (ph[0] >= 1.f) {
			ph[0] -= 1.f;
			edge.step(-2.f * gSaw, ph[0] / inc[0]);
		}
		if (hi && ph[1] >= w) {
			hi = false;
			edge.step(-2.f * gPul, (ph[1] - w) / inc[1]);
		}
		if (ph[1] >= 1.f) {
			ph[1] -= 1.f;
			if (!hi)
				edge.step(2.f * gPul, ph[1] / inc[1]);
			hi = true;
		}
		// the pulse without its DC, whatever its width
		return 0.6f * edge.out(gSaw * (2.f * ph[0] - 1.f) + gPul * ((hi ? 1.f : -1.f) - (2.f * w - 1.f)));
	}
};

/// The resonator, a side of it, after the sum of the notes: LOW, MID, HIGH 0..1, SHIFT moves the three.
struct VoxBox {
	core::mot::Svf res[3];
	float g[3] = {0.02f, 0.06f, 0.2f}, m[3] = {}, to[3] = {}, gTo[3] = {0.02f, 0.06f, 0.2f};
	void reset() {
		for (auto& r : res)
			r.reset();
	}
	void set(const float* q, float move, float sr) {
		static constexpr float hz[3] = {230.f, 820.f, 2700.f}, lo[3] = {60.f, 300.f, 1500.f}, top[3] = {300.f, 1500.f, 7500.f};
		const float k = core::mot::exp2(2.4f * (clamp01(q[VoxHum::SHIFT]) - 0.5f) + 0.7f * move);
		for (int i = 0; i < 3; i++) {
			gTo[i] = core::mot::warp(clamp(hz[i] * k, lo[i], top[i]), sr);
			const float x = clamp01(q[VoxHum::LOW + i]);
			to[i] = x * x;
		}
	}
	float process(float x) {
		static constexpr float gain[3] = {1.3f, 2.0f, 3.2f};
		float y = 0.22f * x;
		for (int i = 0; i < 3; i++) {
			g[i] += 0.004f * (gTo[i] - g[i]);
			m[i] += 0.002f * (to[i] - m[i]);
			res[i].step(x, g[i], 0.24f);
			y += gain[i] * m[i] * 0.24f * 1.6f * res[i].bp;
		}
		return y;
	}
};

}  // namespace rare
