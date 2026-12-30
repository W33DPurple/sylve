#pragma once
// (lot 2512c, effets) SPECDLY: an echo that takes the sound apart: each band of the ear has
// its own delay, on the tempo. Every other delay here repeats the whole; SPECTRAL holds
// a moment; here a chord comes back as a line that climbs, falls or scatters.
//
// A place among Sylve's effects, not a replica. D. Kim-Boyle, "Spectral delays with
// frequency domain processing" (DAFx-04; ref/moteurs/specdelay/SOURCES.md): a ring of
// spectra, a delay and a feedback for each bin. (est.), its own: forty bands instead of
// bins (a partial stays whole), the shapes, the lengths on the tempo.
#include "../sons3/Fft.hpp"
#include "Common.hpp"

namespace ins28 {
// Shorter than its transform it cannot be: the first three places are the same 24 ms.
constexpr const char* kLabelsSpecTime[kDivs] = {"24 MS", "24 MS", "24 MS", "40 MS", "1/32", "1/16T", "1/16", "1/8T", "1/8", "1/8D", "1/4", "1/4D", "1/2", "1 BAR"};
constexpr const char* kLabelsSpecShape[] = {"CLIMB", "FALL", "ARCH", "SCATTER", "STAIRS"};

struct SpecDelayFx {
	static constexpr int kBands = 40;
	int n = 1024, hop = 256, w = 0, since = 0, frames = 0, at = 0;
	int64_t written = 0;
	float sr = 48000.f, level = -1.f;
	sons3::Fft fft;
	std::vector<sons3::Cpx> z;
	std::vector<float> win, in[2], out[2];
	std::vector<float> ring;  // frames x bins x (two sides, two parts)
	int edge[kBands + 1] = {}, late[kBands] = {};
	float heard[kBands] = {};
	ins25::Rng rng;
	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		n = sr < 70000.f ? 1024 : (sr < 140000.f ? 2048 : 4096);
		hop = n / 4;
		const size_t m = static_cast<size_t>(n);
		fft.init(n);
		z.assign(m, sons3::Cpx());
		win.resize(m);
		for (int i = 0; i < n; i++)
			win[static_cast<size_t>(i)] = std::sqrt(0.5f - 0.5f * std::cos(6.2831853f * static_cast<float>(i) / static_cast<float>(n)));
		for (int c = 0; c < 2; c++) {
			in[c].assign(m, 0.f);
			out[c].assign(m, 0.f);
		}
		frames = static_cast<int>(2.1f * sr / static_cast<float>(hop)) + 2;
		// One immutable silent frame for reads before the last reset.
		ring.assign(static_cast<size_t>(frames + 1) * (m / 2 + 1) * 4u, 0.f);
		// Edges even to the ear, from 60 Hz to 14 kHz; two bins at least each.
		int last = 1;
		for (int b = 0; b < kBands; b++) {
			edge[b] = last;
			const float hz = 60.f * std::pow(14000.f / 60.f, static_cast<float>(b + 1) / static_cast<float>(kBands));
			last = std::min(n / 2 - (kBands - b), std::max(last + 2, static_cast<int>(hz * static_cast<float>(n) / sr)));
		}
		edge[kBands] = n / 2;
		reset();
	}
	void reset() {
		for (int c = 0; c < 2; c++) {
			std::fill(in[c].begin(), in[c].end(), 0.f);
			std::fill(out[c].begin(), out[c].end(), 0.f);
		}
		w = since = at = 0;
		written = 0;
		level = -1.f;
	}
	/// Where band `b` stands in the time, 0 .. 1.
	static float place(int shape, int b) {
		const float x = static_cast<float>(b) / static_cast<float>(kBands - 1);
		switch (shape) {
			case 0: return x;
			case 1: return 1.f - x;
			case 2: return std::fabs(2.f * x - 1.f);
			case 3: {
				uint32_t h = static_cast<uint32_t>(b + 1) * 2654435761u;
				h ^= h >> 15;
				h *= 2246822519u;
				return static_cast<float>((h >> 13) & 1023u) / 1023.f;
			}
			default: return static_cast<float>((b * 4 / kBands * 3) % 4) / 3.f;  // four steps, out of order
		}
	}
	void frame(const float* q, float bpm) {
		const int half = n / 2, shape = pos(q[1], 5);
		const float spread = clamp01(q[2]), fb = 0.97f * clamp01(q[3]), tone = sons4::bip(q[4]);
		float len = divSeconds(pos(q[0], kDivs), bpm);
		while (len > 2.f)
			len *= 0.5f;
		for (int i = 0; i < n; i++) {
			const size_t j = static_cast<size_t>((w + i) & (n - 1)), p = static_cast<size_t>(i);
			z[p].re = win[p] * in[0][j];
			z[p].im = win[p] * in[1][j];
		}
		fft.forward(z.data());
		z[0] = z[static_cast<size_t>(half)] = sons3::Cpx();
		at = at + 1 >= frames ? 0 : at + 1;
		const size_t wide = 4u * static_cast<size_t>(half + 1);
		float* now = &ring[static_cast<size_t>(at) * wide];
		auto past = [&](int delay) {
			int from = at - delay;
			if (from < 0)
				from += frames;
			return &ring[static_cast<size_t>(delay <= written ? from : frames) * wide];
		};
		for (int b = 0; b < kBands; b++) {
			// The transform itself is late by a frame: taken off.
			const float t = len * (1.f - spread + spread * place(shape, b));
			const float asked = (t * sr - static_cast<float>(n)) / static_cast<float>(hop);
			const int d = std::min(frames - 1, std::max(1, static_cast<int>(std::lround(asked))));
			// What is left, less than half a hop, is turned into the phase: the echo falls on the tempo.
			const float turn = -6.2831853f * static_cast<float>(hop) / static_cast<float>(n) * clampf(asked - static_cast<float>(d), -0.5f, 0.5f);
			float tc = std::cos(turn * static_cast<float>(edge[b])), ts = std::sin(turn * static_cast<float>(edge[b]));
			const float dc = std::cos(turn), ds = std::sin(turn);
			const float g = std::exp2(2.2f * tone * (static_cast<float>(b) / static_cast<float>(kBands - 1) - 0.5f)), round = static_cast<float>(d * hop + n) / sr, keep = std::min(fb * std::min(1.f, g), sons4::feedbackCap(round, 0.97f));
			const float* old = past(d);
			// What goes round again is not late by the transform: taken a frame's length further
			// back, so that every echo falls on the time, not the first one alone.
			const float* again = past(std::min(frames - 1, d + n / hop));
			for (int i = edge[b]; i < edge[b + 1]; i++) {
				const size_t p = static_cast<size_t>(i), m = static_cast<size_t>(n - i);
				const sons3::Cpx a = z[p], e = z[m];
				const float lr = 0.5f * (a.re + e.re), li = 0.5f * (a.im - e.im), rr = 0.5f * (a.im + e.im), ri = 0.5f * (e.re - a.re);
				const float* o = old + 4 * p;
				const float y[4] = {o[0], o[1], o[2], o[3]};
				const float* t4 = again + 4 * p;
				float* v = now + 4 * p;
				v[0] = lr + keep * (t4[0] * tc - t4[1] * ts);
				v[1] = li + keep * (t4[0] * ts + t4[1] * tc);
				v[2] = rr + keep * (t4[2] * tc - t4[3] * ts);
				v[3] = ri + keep * (t4[2] * ts + t4[3] * tc);
				for (int c = 0; c < 4; c++)
					v[c] = std::fabs(v[c]) < 1e-9f ? 0.f : v[c];
				const float u[4] = {y[0] * tc - y[1] * ts, y[0] * ts + y[1] * tc, y[2] * tc - y[3] * ts, y[2] * ts + y[3] * tc};
				const float next = tc * dc - ts * ds;
				ts = tc * ds + ts * dc;
				tc = next;
				z[p] = {g * (u[0] - u[3]), g * (u[1] + u[2])};
				z[m] = {g * (u[0] + u[3]), g * (u[2] - u[1])};
			}
		}
		if (written < frames)
			written++;
		fft.inverse(z.data());
		const float unit = 1.f / (2.f * static_cast<float>(n));
		for (int i = 0; i < n; i++) {
			const size_t j = static_cast<size_t>((w + i) & (n - 1)), p = static_cast<size_t>(i);
			out[0][j] += unit * win[p] * z[p].re;
			out[1][j] += unit * win[p] * z[p].im;
		}
	}
	/// q: TIME, SHAPE, SPREAD, REPEATS, TONE, LEVEL.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		const float g = 1.3f * clamp01(q[5]);
		level = level < 0.f ? g : level + (g - level) * (90.f / sr);
		const size_t j = static_cast<size_t>(w);
		in[0][j] = l;
		in[1][j] = r;
		l += level * sons4::softLimit(out[0][j], 10.f);
		r += level * sons4::softLimit(out[1][j], 10.f);
		out[0][j] = out[1][j] = 0.f;
		w = (w + 1) & (n - 1);
		if (++since >= hop) {
			since = 0;
			frame(q, c.bpm);
		}
		if (mono)
			r = l = 0.5f * (l + r);
	}
};
}  // namespace ins28
