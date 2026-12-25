#pragma once
// (2026-12-25, moteurs 5) ENSEMBLE: the other string machines, those that are not the Solina
// (SOLINA has that one). Documented (ref/moteurs/ensemble/SOURCES.md): the notes divided from one
// top octave, so that the octaves of a note are locked together; fixed filters after the sum; then
// the ensemble, which is what tells them apart:
//   OMNI    ARP Omni: three delay lines, each its own LFO: it wanders, nothing repeats
//   LOGAN   String Melody: three lines, two LFOs in three phases, slow and fast: hollow, nasal
//   RS      Roland RS-505 / VP-330: four lines, wide and bright
// Est.: the rates (0.4 to 6.6 Hz), the depths, the lines' times, the bands of the fixed filters.
#include "Common.hpp"

namespace rare {

struct StringTone {
	enum { TYPE, CELLO, VIOLA, VIOLIN, TONE, DEPTH, SPEED };
	float ph = 0.f, inc = 0.0025f, g16 = 0.5f, g8 = 0.7f, g4 = 0.4f;
	core::mot::Edge edge;
	void reset() {
		ph = 0.f;
		edge.reset();
	}
	void slow(const In& in) {
		inc = clamp(0.5f * in.inc, 0.f, 0.1f);
		g16 = in.q[CELLO] * in.q[CELLO], g8 = in.q[VIOLA] * in.q[VIOLA], g4 = in.q[VIOLIN] * in.q[VIOLIN];
	}
	/// One ramp an octave under the note; the two above are its own multiples: locked, as divided.
	float next() {
		const float was = ph;
		ph += inc;
		const float inv = 1.f / (inc > 1e-6f ? inc : 1e-6f);
		for (int k = 1; k <= 4; k *= 2) {
			const float f = static_cast<float>(k), g = k == 1 ? g16 : (k == 2 ? g8 : g4);
			const float a = was * f, b = ph * f;
			const float n = std::floor(b);
			if (n > std::floor(a))
				edge.step(-2.f * g, (b - n) * inv / f);
		}
		if (ph >= 1.f)
			ph -= 1.f;
		float p8 = 2.f * ph, p4 = 4.f * ph;
		p8 -= std::floor(p8), p4 -= std::floor(p4);
		return 0.55f * edge.out(g16 * (2.f * ph - 1.f) + g8 * (2.f * p8 - 1.f) + g4 * (2.f * p4 - 1.f));
	}
};

/// The fixed filters and the lines, once for all the notes: one sound in, two out (they are mono; the
/// second side takes the lines in another order).
struct StringBox {
	static constexpr int kSize = 4096;  // 21 ms at 192 kHz
	float buf[kSize] = {};
	int at = 0, type = 0;
	core::mot::Svf form[3];
	Pole warm, thin, dark[4], in, smooth;
	float g[3] = {0.1f, 0.1f, 0.1f}, k[3] = {1.f, 1.f, 1.f}, m[3] = {}, straight = 0.5f, tilt = 0.5f, tiltTo = 0.5f, depth = 0.f, depthTo = 0.f, sr = 48000.f, base = 300.f, wide = 60.f;
	float slowPh[4] = {0.f, 0.31f, 0.62f, 0.83f}, fastPh[4] = {0.1f, 0.4f, 0.75f, 0.2f}, tap[4] = {}, tapTo[4] = {300.f, 300.f, 300.f, 300.f};
	void setSampleRate(float rate) {
		sr = rate;
		in.set(9000.f, sr);
		warm.set(700.f, sr);
		thin.set(180.f, sr);
		for (auto& d : dark)
			d.set(6500.f, sr);
		reset();
	}
	void reset() {
		for (float& x : buf)
			x = 0.f;
		for (auto& f : form)
			f.reset();
		for (auto& d : dark)
			d.y = 0.f;
		warm.y = thin.y = in.y = 0.f;
		for (int i = 0; i < 4; i++)
			tap[i] = tapTo[i];
	}
	static constexpr int lines(int type) { return type == 2 ? 4 : 3; }
	void set(const float* q, float move, float dt) {
		type = static_cast<int>(q[StringTone::TYPE] + 0.5f);
		type = type < 0 ? 0 : (type > 2 ? 2 : type);
		struct Shape {
			float hz[3], q[3], g[3], straight;
		};
		static constexpr Shape kShape[3] = {
		    {{520.f, 1900.f, 5200.f}, {0.9f, 0.9f, 0.8f}, {0.5f, 0.55f, 0.35f}, 0.45f},   // OMNI
		    {{430.f, 1250.f, 2650.f}, {2.6f, 3.2f, 3.0f}, {1.3f, 1.5f, 0.9f}, 0.10f},     // LOGAN
		    {{900.f, 3400.f, 7200.f}, {0.7f, 0.9f, 0.9f}, {0.25f, 0.8f, 0.9f}, 0.35f},    // RS
		};
		const Shape& s = kShape[type];
		for (int i = 0; i < 3; i++) {
			g[i] = core::mot::warp(s.hz[i], sr);
			k[i] = 1.f / s.q[i];
			m[i] = s.g[i];
		}
		straight = s.straight;
		tiltTo = clamp01(q[StringTone::TONE] + 0.35f * move);
		depthTo = clamp01(q[StringTone::DEPTH]);
		const float speed = core::mot::exp2(2.4f * (clamp01(q[StringTone::SPEED]) - 0.5f));
		static constexpr float kSlow[3][4] = {{0.47f, 0.63f, 0.81f, 0.f}, {0.62f, 0.62f, 0.62f, 0.f}, {0.55f, 0.55f, 0.55f, 0.55f}};
		static constexpr float kFast[3][4] = {{5.1f, 5.9f, 6.6f, 0.f}, {6.1f, 6.1f, 6.1f, 0.f}, {5.4f, 5.4f, 5.4f, 5.4f}};
		static constexpr float kFastDepth[3] = {0.10f, 0.17f, 0.12f};
		const int n = lines(type);
		for (int i = 0; i < n; i++) {
			// LOGAN, RS: the lines stand at equal phases of the same two LFOs; OMNI: each its own
			slowPh[i] += kSlow[type][i] * speed * dt, slowPh[i] -= std::floor(slowPh[i]);
			fastPh[i] += kFast[type][i] * speed * dt, fastPh[i] -= std::floor(fastPh[i]);
			const float turn = type == 0 ? 0.f : static_cast<float>(i) / static_cast<float>(n);
			const float a = type == 0 ? slowPh[i] : slowPh[0] + turn, b = type == 0 ? fastPh[i] : fastPh[0] + turn;
			const float ms = (type == 1 ? 7.5f : (type == 2 ? 5.5f : 9.f)) + (type == 2 ? 1.7f : 1.9f) * depth * (sine(a) + kFastDepth[type] * sine(b));
			tapTo[i] = clamp(ms * 0.001f * sr, 2.f, static_cast<float>(kSize - 4));
		}
	}
	float read(float back) const {
		const int i = static_cast<int>(back);
		const float f = back - static_cast<float>(i);
		const float a = buf[(at - i) & (kSize - 1)], b = buf[(at - i - 1) & (kSize - 1)];
		return a + f * (b - a);
	}
	void process(float x, float& l, float& r) {
		tilt += 0.002f * (tiltTo - tilt);
		depth += 0.002f * (depthTo - depth);
		float y = straight * x;
		for (int i = 0; i < 3; i++) {
			form[i].step(x, g[i], k[i]);
			y += m[i] * k[i] * form[i].bp;
		}
		const float low = warm.lp(y);
		y = (1.5f - 1.2f * tilt) * low + (0.25f + 1.5f * tilt) * (y - low);
		y -= thin.lp(y) * (type == 0 ? 0.4f : 0.75f);
		at = (at + 1) & (kSize - 1);
		buf[at] = in.lp(y);
		const int n = lines(type);
		float t[4] = {};
		for (int i = 0; i < n; i++) {
			tap[i] += 0.02f * (tapTo[i] - tap[i]);
			t[i] = dark[i].lp(read(tap[i]));
		}
		// DEPTH 0: the straight sound alone; a third of the way, the lines are all there
		const float wet = clamp01(3.f * depth), dry = 1.f - wet;
		if (n == 4) {
			l = dry * y + wet * 0.62f * (t[0] + t[2] + 0.35f * t[1]);
			r = dry * y + wet * 0.62f * (t[1] + t[3] + 0.35f * t[2]);
		}
		else {
			l = dry * y + wet * 0.7f * (t[0] + 0.75f * t[1]);
			r = dry * y + wet * 0.7f * (t[2] + 0.75f * t[1]);
		}
	}
};

}  // namespace rare
