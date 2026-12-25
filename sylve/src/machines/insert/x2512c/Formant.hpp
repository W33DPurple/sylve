#pragma once
// (lot 2512c, effets) FORMANT: the size of the body that sings, its note left alone: a
// chord grows a giant's chest or a child's mouth, a drum changes skin. PITCH moves both
// together, VOWEL lays fixed resonances over; here the sound's own are read and moved.
//
// A place among Sylve's effects, not a replica: the envelope of each short spectrum is
// drawn (a mean of the power over WIDTH hertz), divided out and put back elsewhere
// (est., all of it: the frames of CODEC, 21 ms at 48 kHz; no source copied).
#include "../sons3/Fft.hpp"
#include "Common.hpp"

namespace ins28 {

struct FormantFx {
	int n = 1024, hop = 256, w = 0, since = 0;
	float sr = 48000.f, env = 0.f, makeup = 1.f;
	bool some = false;
	sons3::Fft fft;
	std::vector<sons3::Cpx> z;
	std::vector<float> win, in[2], out[2], sum, shape;
	Knobs<5> k;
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
		sum.assign(m / 2 + 2, 0.f);
		shape.assign(m / 2 + 1, 0.f);
		reset();
	}
	void reset() {
		for (int c = 0; c < 2; c++) {
			std::fill(in[c].begin(), in[c].end(), 0.f);
			std::fill(out[c].begin(), out[c].end(), 0.f);
		}
		w = since = 0;
		env = 0.f;
		makeup = 1.f;
		some = false;
		k.reset();
	}
	int latency() const { return n; }
	static float semis(float v) { return 24.f * sons4::bip(v); }
	void frame() {
		const int half = n / 2;
		float e = 0.f;
		for (int i = 0; i < n; i++) {
			const size_t j = static_cast<size_t>((w + i) & (n - 1)), p = static_cast<size_t>(i);
			z[p].re = win[p] * in[0][j];
			z[p].im = win[p] * in[1][j];
			e += z[p].re * z[p].re + z[p].im * z[p].im;
		}
		if (e < 1e-9f * static_cast<float>(n))
			return;
		fft.forward(z.data());
		z[0] = z[static_cast<size_t>(half)] = sons3::Cpx();
		const float shift = std::exp2((semis(k[0]) + 24.f * sons4::bip(k[3]) * std::min(1.f, 1.5f * env)) / 12.f), amount = k[4];
		// The power of both sides, its running sum, its mean over WIDTH.
		sum[0] = 0.f;
		for (int i = 0; i <= half; i++) {
			const sons3::Cpx &a = z[static_cast<size_t>(i)], &d = z[static_cast<size_t>((n - i) & (n - 1))];
			sum[static_cast<size_t>(i) + 1] = sum[static_cast<size_t>(i)] + a.re * a.re + a.im * a.im + d.re * d.re + d.im * d.im;
		}
		const float bin = sr / static_cast<float>(n), wide = expMap(k[1], 90.f, 700.f) / bin;
		const float floor = 1e-7f * sum[static_cast<size_t>(half) + 1] / static_cast<float>(half) + 1e-12f;
		for (int i = 0; i <= half; i++) {
			const float b = wide * (1.f + 0.02f * static_cast<float>(i));
			const float lo = std::max(0.f, static_cast<float>(i) + 0.5f - b), hi = std::min(static_cast<float>(half) + 0.999f, static_cast<float>(i) + 0.5f + b);
			auto at = [&](float x) {
				const size_t j = static_cast<size_t>(x);
				return sum[j] + (x - static_cast<float>(j)) * (sum[std::min(j + 1, static_cast<size_t>(half) + 1)] - sum[j]);
			};
			shape[static_cast<size_t>(i)] = std::sqrt((at(hi) - at(lo)) / (hi - lo) + floor);
		}
		float was = 0.f, is = 0.f;
		const float breath = 3.1415927f * k[2];
		for (int i = 1; i < half; i++) {
			const size_t p = static_cast<size_t>(i), m = static_cast<size_t>(n - i);
			const float from = static_cast<float>(i) / shift;
			float g = 0.f;
			if (from < static_cast<float>(half - 1)) {
				const size_t j = static_cast<size_t>(from);
				const float there = shape[j] + (from - static_cast<float>(j)) * (shape[j + 1] - shape[j]);
				g = std::min(there / shape[p], 24.f);
			}
			g = 1.f + amount * (g - 1.f);
			const float pw = z[p].re * z[p].re + z[p].im * z[p].im + z[m].re * z[m].re + z[m].im * z[m].im;
			was += pw;
			is += g * g * pw;
			float co = g, si = 0.f;
			if (breath > 0.01f) {
				const float a = breath * rng.bi();
				co = g * std::cos(a);
				si = g * std::sin(a);
			}
			// The same turn for both sides: +a for the bin, -a for its mirror.
			const sons3::Cpx a = z[p], d = z[m];
			z[p] = {a.re * co - a.im * si, a.re * si + a.im * co};
			z[m] = {d.re * co + d.im * si, d.im * co - d.re * si};
		}
		fft.inverse(z.data());
		const float want = std::min(4.f, std::sqrt((was + 1e-9f) / (is + 1e-9f)));
		makeup += (want < makeup ? 0.7f : 0.2f) * (want - makeup);
		// (turned at random the frames add as noises do: 6 dB less, given back)
		const float unit = makeup * (1.f + k[2] * k[2]) / (2.f * static_cast<float>(n));
		for (int i = 0; i < n; i++) {
			const size_t j = static_cast<size_t>((w + i) & (n - 1)), p = static_cast<size_t>(i);
			out[0][j] += unit * win[p] * z[p].re;
			out[1][j] += unit * win[p] * z[p].im;
		}
	}
	/// q: SHIFT, WIDTH, WHISPER, MOVE, AMOUNT.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		k.run(q, sr);
		const float x = 0.2f * std::max(std::fabs(l), std::fabs(r));
		env += (x > env ? 0.01f : 8.f / sr) * (x - env);
		const size_t j = static_cast<size_t>(w);
		in[0][j] = l;
		in[1][j] = r;
		l = sons4::knee12(out[0][j]);
		r = sons4::knee12(out[1][j]);
		out[0][j] = out[1][j] = 0.f;
		w = (w + 1) & (n - 1);
		if (++since >= hop) {
			since = 0;
			frame();
		}
		if (mono)
			r = l = 0.5f * (l + r);
	}
};
}  // namespace ins28
